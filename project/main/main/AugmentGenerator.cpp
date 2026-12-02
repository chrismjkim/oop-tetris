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

static bool isActiveCategory(TriggerCategory cat) {
	return cat == TriggerCategory::ACTIVE_PLACE || cat == TriggerCategory::ACTIVE_GENERAL;
}

static bool isPlaceTrigger(const TriggerFactory& tf, const ITrigger& trigger) {
	if (tf.category == TriggerCategory::ACTIVE_PLACE) {
		return true;
	}
	if (const auto* blockTrg = dynamic_cast<const TrgOnBlockAction*>(&trigger)) {
		return blockTrg->getCondition() == BlockTriggerCondition::PLACE;
	}
	return false;
}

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

void AugmentGenerator::registerDefaultTriggerPool() {
	triggerPool.clear();

	// 1. 패시브(획득 시 즉시/지속) 트리거
	registerTriggerFactory({
		"trg_acquire",
		StageGimmick::NONE,
		TriggerCategory::PASSIVE_ACQUIRE,
		12,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnAcquire>("획득 시");
		},
		[](const ITrigger&) -> string {
			return "획득";
		}
	});

	// 2. 전역 블록 동작 트리거 (7종 형태 × 설치/완전 파괴/홀드 랜덤 추첨)
	registerTriggerFactory({
		"trg_block_action",
		StageGimmick::NONE,
		TriggerCategory::ACTIVE_GENERAL,
		30,
		[](mt19937& r) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnBlockAction>(
				pickRandomShape(r),
				pickRandomBlockCondition(r));
		},
		[](const ITrigger& trg) -> string {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				const char* cond = "";
				switch (bt->getCondition()) {
				case BlockTriggerCondition::PLACE: cond = "설치"; break;
				case BlockTriggerCondition::COMPLETE_DESTROY: cond = "완전 파괴"; break;
				case BlockTriggerCondition::HOLD: cond = "홀드"; break;
				}
				return blockTypeName(bt->getTargetShape()) + " " + cond;
			}
			return "블록 동작";
		}
	});

	// 3. 스테이지 기믹 트리거 묶음 (TrgOnStageGimmick)
	registerTriggerFactory({
		"trg_thief_cancelled",
		StageGimmick::THIEF,
		TriggerCategory::ACTIVE_GENERAL,
		10,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnStageGimmick>(GimmickTriggerType::THIEF_CANCELLED);
		},
		[](const ITrigger&) -> string {
			return "절도 취소";
		}
	});

	registerTriggerFactory({
		"trg_reinforced_downgraded",
		StageGimmick::REINFORCED,
		TriggerCategory::ACTIVE_GENERAL,
		10,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnStageGimmick>(GimmickTriggerType::REINFORCED_DOWNGRADED);
		},
		[](const ITrigger&) -> string {
			return "강화 약화";
		}
	});

	registerTriggerFactory({
		"trg_giant_placed",
		StageGimmick::GIANT_BLOCK,
		TriggerCategory::ACTIVE_PLACE,
		10,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnStageGimmick>(GimmickTriggerType::GIANT_PLACED);
		},
		[](const ITrigger&) -> string {
			return "거대 고정";
		}
	});

	registerTriggerFactory({
		"trg_giant_spawn_failed",
		StageGimmick::GIANT_BLOCK,
		TriggerCategory::GIANT_SPAWN_FAIL,
		8,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnStageGimmick>(GimmickTriggerType::GIANT_SPAWN_FAILED);
		},
		[](const ITrigger&) -> string {
			return "거대 생성 실패";
		}
	});

	registerTriggerFactory({
		"trg_lines_imported",
		StageGimmick::LINE_IMPORT,
		TriggerCategory::ACTIVE_GENERAL,
		10,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnStageGimmick>(GimmickTriggerType::LINES_IMPORTED);
		},
		[](const ITrigger&) -> string {
			return "줄 반입";
		}
	});

	// 4. 기획서 추가 트리거 (2줄 이상 동시 제거, 보드 70% 이상 점유)
	registerTriggerFactory({
		"trg_multi_line_clear",
		StageGimmick::NONE,
		TriggerCategory::ACTIVE_GENERAL,
		10,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnMultiLineClear>(2);
		},
		[](const ITrigger&) -> string {
			return "2줄 이상 제거";
		}
	});

	registerTriggerFactory({
		"trg_board_high",
		StageGimmick::NONE,
		TriggerCategory::ACTIVE_GENERAL,
		8,
		[](mt19937&) -> unique_ptr<ITrigger> {
			return make_unique<TrgOnBoardFull>(70);
		},
		[](const ITrigger&) -> string {
			return "보드 70% 이상";
		}
	});
}

void AugmentGenerator::registerDefaultEffectPool() {
	effectPool.clear();

	// 1. 공극 충전재 채우기 (모든 액티브 트리거와 호환, 줄 반입 트리거일 때는 반입 줄 범위 적용)
	registerEffectFactory({
		"eff_fill_void",
		StageGimmick::NONE,
		false,
		false,
		false,
		14,
		[](const TriggerFactory& tf, const ITrigger&) {
			return isActiveCategory(tf.category);
		},
		[](mt19937&, const ITrigger& trg) -> unique_ptr<IEffect> {
			VoidFillScope scope = VoidFillScope::ALL_BOARD;
			if (const auto* gimmickTrg = dynamic_cast<const TrgOnStageGimmick*>(&trg)) {
				if (gimmickTrg->getType() == GimmickTriggerType::LINES_IMPORTED) {
					scope = VoidFillScope::IMPORTED_ROWS;
				}
			}
			return make_unique<EffectFillVoid>(scope, 1);
		},
		[](const IEffect& eff) -> string {
			if (const auto* fv = dynamic_cast<const EffectFillVoid*>(&eff)) {
				return fv->getScope() == VoidFillScope::IMPORTED_ROWS ? "반입 공극 충전" : "공극 충전";
			}
			return "공극 충전";
		}
	});

	// 2. 충전재 충전량 증가 (충전재 보유 후 해금, 패시브 트리거 호환, 중첩 가능)
	registerEffectFactory({
		"eff_increase_filler",
		StageGimmick::NONE,
		false,
		true,
		true,
		12,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectIncreaseFillerCount>(1);
		},
		[](const IEffect&) -> string {
			return "충전재 증량";
		}
	});

	// 3. 자동 낙하 감속 (모든 액티브 트리거와 호환)
	registerEffectFactory({
		"eff_slow_fall",
		StageGimmick::NONE,
		false,
		false,
		false,
		12,
		[](const TriggerFactory& tf, const ITrigger&) {
			return isActiveCategory(tf.category);
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectSlowFallSpeed>(2, 0.8f);
		},
		[](const IEffect&) -> string {
			return "낙하 감속";
		}
	});

	// 4. 인접 강화 칸 일반화 (강화 기믹 활성 시, 블록 고정 트리거와 호환)
	registerEffectFactory({
		"eff_downgrade_adj_reinforced",
		StageGimmick::REINFORCED,
		false,
		false,
		false,
		12,
		[](const TriggerFactory& tf, const ITrigger& trg) {
			return isPlaceTrigger(tf, trg);
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectDowngradeAdjacentReinforced>(2);
		},
		[](const IEffect&) -> string {
			return "인접 강화 약화";
		}
	});

	// 5. 거대 블록 압축 복구 (거대 블록 생성 실패 트리거 전용, 판당 1회)
	registerEffectFactory({
		"eff_compress_giant",
		StageGimmick::GIANT_BLOCK,
		true,
		false,
		false,
		12,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::GIANT_SPAWN_FAIL;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectCompressGiantBlock>();
		},
		[](const IEffect&) -> string {
			return "비상 압축";
		}
	});

	// 6. 도둑 확률 배율 감소 (도둑 기믹 활성 시, 획득 트리거, 판당 1회)
	registerEffectFactory({
		"eff_rate_thief",
		StageGimmick::THIEF,
		true,
		false,
		false,
		10,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectModifyRate>(RateTarget::THIEF_SPAWN, 0.6f);
		},
		[](const IEffect&) -> string {
			return "도둑 확률 감소";
		}
	});

	// 7. 강화 확률 배율 감소 (강화 기믹 활성 시, 획득 트리거, 판당 1회)
	registerEffectFactory({
		"eff_rate_reinforce",
		StageGimmick::REINFORCED,
		true,
		false,
		false,
		10,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectModifyRate>(RateTarget::REINFORCE, 0.7f);
		},
		[](const IEffect&) -> string {
			return "강화 확률 감소";
		}
	});

	// --- 기획서(game_design.html) 추가 증강 ---

	// 8. 보너스 지급: 한 번에 2줄 이상 제거할 때마다 충전재 발동
	registerEffectFactory({
		"eff_bonus_fill",
		StageGimmick::NONE,
		false,
		false,
		false,
		14,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.id == "trg_multi_line_clear";
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectFillVoid>(VoidFillScope::ALL_BOARD, 1);
		},
		[](const IEffect&) -> string {
			return "보너스 지급";
		}
	});

	// 9. 냉각제: 블록의 자동 낙하 속도 30% 감소
	registerEffectFactory({
		"eff_coolant",
		StageGimmick::NONE,
		true,
		false,
		false,
		12,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectCoolant>(0.7f);
		},
		[](const IEffect&) -> string {
			return "냉각제";
		}
	});

	// 10. CCTV 설치: 도둑 출현 확률 30% 감소 (곱연산)
	registerEffectFactory({
		"eff_cctv",
		StageGimmick::THIEF,
		false,
		true,
		false,
		12,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectModifyRate>(RateTarget::THIEF_SPAWN, 0.7f);
		},
		[](const IEffect&) -> string {
			return "CCTV 설치";
		}
	});

	// 11. 패닉하지 않기: 보드의 70% 이상이 차 있으면 자동 낙하 속도 50% 감소
	registerEffectFactory({
		"eff_panic_slow",
		StageGimmick::NONE,
		true,
		false,
		false,
		14,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.id == "trg_board_high";
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectSlowFallSpeed>(1, 0.5f);
		},
		[](const IEffect&) -> string {
			return "패닉하지 않기";
		}
	});

	// 12. 유연한 공정: 지정 블록 홀드 시 일반 충전재 1회 발동
	registerEffectFactory({
		"eff_flexible_process",
		StageGimmick::NONE,
		false,
		false,
		false,
		14,
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::HOLD;
			}
			return false;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectFillVoid>(VoidFillScope::ALL_BOARD, 1);
		},
		[](const IEffect&) -> string {
			return "유연한 공정";
		}
	});

	// 13. 천천히 꾸준히: 지정 블록 완전 파괴 시 다음 블록 낙하 속도 50% 감소 (줄 제거당 1회)
	registerEffectFactory({
		"eff_slow_steady",
		StageGimmick::NONE,
		false,
		false,
		false,
		14,
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::COMPLETE_DESTROY;
			}
			return false;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectSlowNextPieceOnce>(0.5f);
		},
		[](const IEffect&) -> string {
			return "천천히 꾸준히";
		}
	});

	// 14. 연화제: 지정 블록 설치 시 줄 제거 전에 인접한 블록의 강화 칸을 일반 칸으로 변경
	registerEffectFactory({
		"eff_softener",
		StageGimmick::REINFORCED,
		false,
		false,
		false,
		14,
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::PLACE;
			}
			return false;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectSoftener>();
		},
		[](const IEffect&) -> string {
			return "연화제";
		}
	});

	// 15. 앵콜: 지정 블록 설치 시 10% 확률로 같은 형태 블록이 바로 다음에 한 번 더 등장
	registerEffectFactory({
		"eff_encore",
		StageGimmick::NONE,
		false,
		false,
		false,
		14,
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::PLACE;
			}
			return false;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectEncoreBlock>(0.10f);
		},
		[](const IEffect&) -> string {
			return "앵콜";
		}
	});

	// 16. 갈 때도 예술로: 지정 블록 완전 파괴 시 무작위 강화 칸 3개를 일반 칸으로 변경
	registerEffectFactory({
		"eff_artful_exit",
		StageGimmick::REINFORCED,
		false,
		false,
		false,
		14,
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::COMPLETE_DESTROY;
			}
			return false;
		},
		[](mt19937&, const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectDowngradeRandomReinforced>(3);
		},
		[](const IEffect&) -> string {
			return "갈 때도 예술로";
		}
	});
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
