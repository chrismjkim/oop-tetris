#include "AugmentGenerator.h"

#include <algorithm>
#include <array>

#include "TrgOnAcquire.h"
#include "TrgOnBlockAction.h"
#include "TrgOnBoardFull.h"
#include "TrgOnMultiLineClear.h"
#include "TrgOnStageGimmick.h"

#include "EffectCompressGiantBlock.h"
#include "EffectCoolant.h"
#include "EffectDowngradeAdjacentReinforced.h"
#include "EffectDowngradeRandomReinforced.h"
#include "EffectEncoreBlock.h"
#include "EffectFillVoid.h"
#include "EffectIncreaseFillerCount.h"
#include "EffectModifyRate.h"
#include "EffectSlowFallSpeed.h"
#include "EffectSlowNextPieceOnce.h"
#include "EffectSoftener.h"

using std::any_of;
using std::array;
using std::make_unique;
using std::move;
using std::random_device;
using std::uniform_int_distribution;

static constexpr array<BlockType, 7> ALL_SHAPES = {
	BlockType::I, BlockType::O, BlockType::T, BlockType::J,
	BlockType::L, BlockType::S, BlockType::Z
};

static constexpr array<BlockTriggerCondition, 3> ALL_BLOCK_CONDITIONS = {
	BlockTriggerCondition::PLACE,
	BlockTriggerCondition::COMPLETE_DESTROY,
	BlockTriggerCondition::HOLD
};

AugmentGenerator::AugmentGenerator()
	: rng(random_device{}()) {
	registerDefaultPools();
}

AugmentGenerator::AugmentGenerator(uint32_t seed)
	: rng(seed) {
	registerDefaultPools();
}

void AugmentGenerator::setSeed(uint32_t seed) {
	rng.seed(seed);
}

void AugmentGenerator::clearPools() {
	triggerPool.clear();
	effectPool.clear();
}

void AugmentGenerator::registerTriggerFactory(TriggerFactory factory) {
	triggerPool.push_back(move(factory));
}

void AugmentGenerator::registerEffectFactory(EffectFactory factory) {
	effectPool.push_back(move(factory));
}

Augment AugmentGenerator::compose(
	string id,
	string name,
	unique_ptr<ITrigger> trigger,
	unique_ptr<IEffect> effect,
	StageGimmick gimmick,
	bool uniquePerRun) {
	return Augment(move(id), move(name), move(trigger), move(effect), gimmick, uniquePerRun);
}

string AugmentGenerator::blockTypeName(BlockType type) {
	switch (type) {
	case BlockType::I: return "I";
	case BlockType::O: return "O";
	case BlockType::T: return "T";
	case BlockType::J: return "J";
	case BlockType::L: return "L";
	case BlockType::S: return "S";
	case BlockType::Z: return "Z";
	default: return "?";
	}
}

BlockType AugmentGenerator::pickRandomShape(mt19937& rng) {
	uniform_int_distribution<size_t> dist(0, ALL_SHAPES.size() - 1);
	return ALL_SHAPES[dist(rng)];
}

BlockTriggerCondition AugmentGenerator::pickRandomBlockCondition(mt19937& rng) {
	uniform_int_distribution<size_t> dist(0, ALL_BLOCK_CONDITIONS.size() - 1);
	return ALL_BLOCK_CONDITIONS[dist(rng)];
}

void AugmentGenerator::registerDefaultPools() {
	registerDefaultTriggerPool();
	registerDefaultEffectPool();
}

bool AugmentGenerator::hasOwnedId(const vector<Augment>& list, const string& id) {
	if (id.empty()) return false;
	return any_of(list.begin(), list.end(), [&](const Augment& aug) {
		return aug.getBlueprintId() == id;
	});
}

bool AugmentGenerator::hasOwnedComboKey(const vector<Augment>& list, const string& comboKey) {
	return any_of(list.begin(), list.end(), [&](const Augment& aug) {
		return aug.getComboKey() == comboKey;
	});
}

bool AugmentGenerator::hasOwnedFiller(const vector<Augment>& list) {
	return any_of(list.begin(), list.end(), [](const Augment& aug) {
		return aug.isFillerAugment();
	});
}

Augment AugmentGenerator::generateOneInternal(
	const AugmentOfferContext& offerCtx,
	const vector<Augment>& ownedAugments,
	const vector<Augment>& batchAugments,
	StageGimmick requireGimmick) {
	const bool fillerUnlocked = offerCtx.hasFillerAugment || hasOwnedFiller(ownedAugments);

	vector<const TriggerFactory*> eligibleTriggers;
	for (const auto& tf : triggerPool) {
		if (tf.weight <= 0 || !tf.create) continue;
		if (!offerCtx.activeGimmicks.has(tf.gimmick)) continue;
		if (requireGimmick != StageGimmick::NONE) {
			const bool triggerMatchesGimmick = (tf.gimmick == requireGimmick);
			bool hasMatchingEffect = false;
			if (!triggerMatchesGimmick) {
				for (const auto& ef : effectPool) {
					if (ef.requiredGimmick == requireGimmick && ef.weight > 0) {
						hasMatchingEffect = true;
						break;
					}
				}
			}
			if (!triggerMatchesGimmick && !hasMatchingEffect) {
				continue;
			}
		}
		eligibleTriggers.push_back(&tf);
	}

	if (eligibleTriggers.empty()) {
		return Augment{};
	}

	constexpr int MAX_ATTEMPTS = 64;
	for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt) {
		int totalTrgWeight = 0;
		for (const auto* tf : eligibleTriggers) totalTrgWeight += tf->weight;
		if (totalTrgWeight <= 0) return Augment{};

		uniform_int_distribution<int> trgDist(0, totalTrgWeight - 1);
		int roll = trgDist(rng);
		const TriggerFactory* chosenTrg = eligibleTriggers[0];
		for (const auto* tf : eligibleTriggers) {
			if (roll < tf->weight) {
				chosenTrg = tf;
				break;
			}
			roll -= tf->weight;
		}

		auto trigger = chosenTrg->create(rng);
		if (!trigger) continue;

		vector<const EffectFactory*> eligibleEffects;
		for (const auto& ef : effectPool) {
			if (ef.weight <= 0 || !ef.create) continue;
			if (!offerCtx.activeGimmicks.has(ef.requiredGimmick)) continue;
			if (ef.requireFillerAugment && !fillerUnlocked) continue;
			if (ef.isCompatible && !ef.isCompatible(*chosenTrg, *trigger)) continue;

			if (requireGimmick != StageGimmick::NONE) {
				const bool matches = (chosenTrg->gimmick == requireGimmick) || (ef.requiredGimmick == requireGimmick);
				if (!matches) continue;
			}

			if (ef.uniquePerRun && (hasOwnedId(ownedAugments, ef.id) || hasOwnedId(batchAugments, ef.id))) {
				continue;
			}
			eligibleEffects.push_back(&ef);
		}

		if (eligibleEffects.empty()) {
			continue;
		}

		int totalEffWeight = 0;
		for (const auto* ef : eligibleEffects) totalEffWeight += ef->weight;
		if (totalEffWeight <= 0) continue;

		uniform_int_distribution<int> effDist(0, totalEffWeight - 1);
		int effRoll = effDist(rng);
		const EffectFactory* chosenEff = eligibleEffects[0];
		for (const auto* ef : eligibleEffects) {
			if (effRoll < ef->weight) {
				chosenEff = ef;
				break;
			}
			effRoll -= ef->weight;
		}

		auto effect = chosenEff->create(rng, *trigger);
		if (!effect) continue;

		const StageGimmick gimmick =
			(chosenTrg->gimmick != StageGimmick::NONE) ? chosenTrg->gimmick : chosenEff->requiredGimmick;
		const string id = chosenEff->uniquePerRun ? chosenEff->id : (chosenTrg->id + "+" + chosenEff->id);
		const string tName = chosenTrg->formatShortName ? chosenTrg->formatShortName(*trigger) : chosenTrg->id;
		const string eName = chosenEff->formatShortName ? chosenEff->formatShortName(*effect) : chosenEff->id;
		const string name = tName + " · " + eName;

		Augment candidate = compose(id, name, move(trigger), move(effect), gimmick, chosenEff->uniquePerRun);
		const string comboKey = candidate.getComboKey();

		if (hasOwnedComboKey(batchAugments, comboKey)) {
			continue;
		}
		if (!chosenEff->allowStacking && hasOwnedComboKey(ownedAugments, comboKey)) {
			continue;
		}

		return candidate;
	}

	return Augment{};
}

Augment AugmentGenerator::generateRandom(
	const AugmentOfferContext& offerCtx,
	const vector<Augment>& ownedAugments) {
	const vector<Augment> emptyBatch;
	return generateOneInternal(offerCtx, ownedAugments, emptyBatch, offerCtx.guaranteedGimmick);
}

Augment AugmentGenerator::generateRandomForGimmick(
	StageGimmick gimmick,
	const AugmentOfferContext& offerCtx,
	const vector<Augment>& ownedAugments) {
	AugmentOfferContext effective = offerCtx;
	if (gimmick != StageGimmick::NONE) {
		effective.activeGimmicks.enable(gimmick);
	}
	const vector<Augment> emptyBatch;
	return generateOneInternal(effective, ownedAugments, emptyBatch, gimmick);
}

vector<Augment> AugmentGenerator::generateCandidates(
	int count,
	const AugmentOfferContext& offerCtx,
	const vector<Augment>& ownedAugments) {
	vector<Augment> result;
	if (count <= 0) {
		return result;
	}
	result.reserve(static_cast<size_t>(count));

	if (offerCtx.guaranteedGimmick != StageGimmick::NONE &&
		offerCtx.activeGimmicks.has(offerCtx.guaranteedGimmick)) {
		Augment guaranteed = generateOneInternal(offerCtx, ownedAugments, result, offerCtx.guaranteedGimmick);
		if (guaranteed.isValid()) {
			result.push_back(move(guaranteed));
		}
	}

	while (static_cast<int>(result.size()) < count) {
		Augment next = generateOneInternal(offerCtx, ownedAugments, result, StageGimmick::NONE);
		if (!next.isValid()) {
			break;
		}
		result.push_back(move(next));
	}

	return result;
}
