#include "AugmentGenerator.h"

#include <algorithm>
#include <array>
#include <cstdlib>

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
using std::find;
using std::make_unique;
using std::move;
using std::rand;

static constexpr array<BlockType, 7> ALL_SHAPES = {
	BlockType::I, BlockType::O, BlockType::T, BlockType::J,
	BlockType::L, BlockType::S, BlockType::Z
};

static constexpr array<BlockTriggerCondition, 3> ALL_BLOCK_CONDITIONS = {
	BlockTriggerCondition::PLACE,
	BlockTriggerCondition::COMPLETE_DESTROY,
	BlockTriggerCondition::HOLD
};

AugmentGenerator::AugmentGenerator() {
	registerDefaultPools();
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

BlockType AugmentGenerator::pickRandomShape() {
	return ALL_SHAPES[rand() % ALL_SHAPES.size()];
}

BlockTriggerCondition AugmentGenerator::pickRandomBlockCondition() {
	return ALL_BLOCK_CONDITIONS[rand() % ALL_BLOCK_CONDITIONS.size()];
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

bool AugmentGenerator::hasOwnedFiller(const vector<Augment>& list) {
	return any_of(list.begin(), list.end(), [](const Augment& aug) {
		return aug.isFillerAugment();
	});
}

// 증강 후보 1개 생성
Augment AugmentGenerator::generateAugment(
	const AugmentOfferContext& offerCtx,
	const vector<Augment>& ownedAugments,
	const vector<Augment>& batchAugments,
	StageGimmick requireGimmick) {
	const bool fillerUnlocked = offerCtx.hasFillerAugment || hasOwnedFiller(ownedAugments);

	// 이펙트를 하나 뽑고
	vector<const EffectFactory*> ableEffects;
	for (const auto& ef : effectPool) {
		if (!ef.create) continue;
		if (!offerCtx.activeGimmicks.has(ef.requiredGimmick)) continue;
		if (ef.requireFillerAugment && !fillerUnlocked) continue;
		if (ef.uniquePerRun && (hasOwnedId(ownedAugments, ef.id) || hasOwnedId(batchAugments, ef.id))) {
			continue;
		}
		ableEffects.push_back(&ef);
	}

	if (ableEffects.empty()) {
		return Augment{};
	}

	struct TriggerCandidate {
		const TriggerFactory* factory;
		unique_ptr<ITrigger> trigger;
	};

	constexpr int MAX_ATTEMPTS = 64;
	for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt) {
		// 
		const EffectFactory* chosenEff = ableEffects[rand() % ableEffects.size()];

		vector<TriggerCandidate> ableTriggers;
		for (const auto& tf : triggerPool) {
			if (!tf.create) continue;
			if (!offerCtx.activeGimmicks.has(tf.gimmick)) continue;
			if (requireGimmick != StageGimmick::NONE &&
				chosenEff->requiredGimmick != requireGimmick && tf.gimmick != requireGimmick) {
				continue;
			}

			auto trigger = tf.create();
			if (!trigger) continue;
			if (chosenEff->isCompatible && !chosenEff->isCompatible(tf, *trigger)) continue;

			ableTriggers.push_back({ &tf, move(trigger) });
		}

		if (ableTriggers.empty()) {
			continue;
		}

		auto& chosenTrigger = ableTriggers[rand() % ableTriggers.size()];
		const TriggerFactory* chosenTrg = chosenTrigger.factory;
		auto trigger = move(chosenTrigger.trigger);

		auto effect = chosenEff->create(*trigger);
		if (!effect) continue;

		const StageGimmick gimmick =
			(chosenTrg->gimmick != StageGimmick::NONE) ? chosenTrg->gimmick : chosenEff->requiredGimmick;
		const string id = chosenEff->uniquePerRun ? chosenEff->id : (chosenTrg->id + "+" + chosenEff->id);
		const string tName = chosenTrg->formatShortName ? chosenTrg->formatShortName(*trigger) : chosenTrg->id;
		const string eName = chosenEff->formatShortName ? chosenEff->formatShortName(*effect) : chosenEff->id;
		const string name = tName + " · " + eName;

		Augment candidate = compose(id, name, move(trigger), move(effect), gimmick, chosenEff->uniquePerRun);

		if (find(batchAugments.begin(), batchAugments.end(), candidate) != batchAugments.end()) {
			continue;
		}
		if (!chosenEff->allowStacking && find(ownedAugments.begin(), ownedAugments.end(), candidate) != ownedAugments.end()) {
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
	return generateAugment(offerCtx, ownedAugments, emptyBatch, offerCtx.guaranteedGimmick);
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
	return generateAugment(effective, ownedAugments, emptyBatch, gimmick);
}

vector<Augment> AugmentGenerator::generateOffers(
	const AugmentOfferContext& offerCtx,
	const vector<Augment>& ownedAugments)
	{
	vector<Augment> result;
	result.reserve(3);

	if (offerCtx.guaranteedGimmick != StageGimmick::NONE &&
		offerCtx.activeGimmicks.has(offerCtx.guaranteedGimmick)) {
		Augment aug = generateAugment(offerCtx, ownedAugments, result, offerCtx.guaranteedGimmick);
		if (aug.isValid()) {
			result.push_back(move(aug));
		}
	}

	while (result.size() < 3) {
		Augment next = generateAugment(offerCtx, ownedAugments, result, StageGimmick::NONE);
		if (!next.isValid()) {
			break;
		}
		result.push_back(move(next));
	}

	return result;
}
