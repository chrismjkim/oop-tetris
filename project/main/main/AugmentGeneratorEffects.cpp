#include "AugmentGenerator.h"

#include "TrgOnBlockAction.h"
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

using std::make_unique;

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

namespace {

class EffectSlam : public IEffect {
public:
	bool execute(GameContext& ctx) override {
		ctx.bm.enableSlam();
		return true;
	}

	string getEffectKey() const override { return "slam"; }
};

class EffectStrongThief : public IEffect {
public:
	bool execute(GameContext& ctx) override {
		ctx.canStealGiantBlocks = true;
		return true;
	}

	string getEffectKey() const override { return "strong_thief"; }
};

}

void AugmentGenerator::registerDefaultEffectPool() {
	effectPool.clear();

	registerEffectFactory({
		"eff_slam", StageGimmick::GIANT_BLOCK, true, false, false,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> { return make_unique<EffectSlam>(); },
		[](const IEffect&) -> string { return "내리꽂기"; }
	});

	registerEffectFactory({
		"eff_insurance", StageGimmick::THIEF, false, false, false,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::THIEF_STOLEN;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectFillVoid>(VoidFillScope::ALL_BOARD, 1);
		},
		[](const IEffect&) -> string { return "손해보험"; }
	});

	registerEffectFactory({
		"eff_strong_thief", StageGimmick::GIANT_BLOCK, true, false, false,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> { return make_unique<EffectStrongThief>(); },
		[](const IEffect&) -> string { return "힘 센 도둑"; }
	});

	// 1. 공극 충전재 채우기 (모든 액티브 트리거와 호환, 줄 반입 트리거일 때는 반입 줄 범위 적용)
	registerEffectFactory({
		"eff_fill_void",
		StageGimmick::NONE,
		false,
		false,
		false,
		[](const TriggerFactory& tf, const ITrigger&) {
			return isActiveCategory(tf.category);
		},
		[](const ITrigger& trg) -> unique_ptr<IEffect> {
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
				return fv->getScope() == VoidFillScope::IMPORTED_ROWS ? "반입 공극 충전" : "용접 작업";
			}
			return "용접 작업";
		}
	});

	// 2. 충전재 충전량 증가 (충전재 보유 후 해금, 패시브 트리거 호환, 중첩 가능)
	registerEffectFactory({
		"eff_increase_filler",
		StageGimmick::NONE,
		false,
		true,
		true,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory& tf, const ITrigger&) {
			return isActiveCategory(tf.category);
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory& tf, const ITrigger& trg) {
			return isPlaceTrigger(tf, trg);
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::GIANT_SPAWN_FAIL;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.id == "trg_multi_line_clear";
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectFillVoid>(VoidFillScope::ALL_BOARD, 1);
		},
		[](const IEffect&) -> string {
			return "보너스 지급";
		}
	});

	// 9. 냉각제: 블록의 자동 낙하 속도 50% 감소
	registerEffectFactory({
		"eff_coolant",
		StageGimmick::NONE,
		true,
		false,
		false,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectCoolant>();
		},
		[](const IEffect&) -> string {
			return "냉각제";
		}
	});

	// 10. CCTV 설치: 도둑 출현 확률 50% 감소 (곱연산)
	registerEffectFactory({
		"eff_cctv",
		StageGimmick::THIEF,
		false,
		true,
		false,
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.category == TriggerCategory::PASSIVE_ACQUIRE;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectModifyRate>(RateTarget::THIEF_SPAWN, 0.5f);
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
		[](const TriggerFactory& tf, const ITrigger&) {
			return tf.id == "trg_board_high";
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectSlowFallSpeed>(1, 0.5f, FallSpeedSource::PANIC);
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
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::HOLD;
			}
			return false;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::COMPLETE_DESTROY;
			}
			return false;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::PLACE;
			}
			return false;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::PLACE;
			}
			return false;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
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
		[](const TriggerFactory&, const ITrigger& trg) {
			if (const auto* bt = dynamic_cast<const TrgOnBlockAction*>(&trg)) {
				return bt->getCondition() == BlockTriggerCondition::COMPLETE_DESTROY;
			}
			return false;
		},
		[](const ITrigger&) -> unique_ptr<IEffect> {
			return make_unique<EffectDowngradeRandomReinforced>(3);
		},
		[](const IEffect&) -> string {
			return "갈 때도 예술로";
		}
	});
}
