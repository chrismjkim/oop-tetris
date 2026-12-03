#include "AugmentGenerator.h"

#include "TrgOnAcquire.h"
#include "TrgOnBlockAction.h"
#include "TrgOnEvent.h"
#include "TrgOnBoardFull.h"
#include "TrgOnMultiLineClear.h"
#include "TrgOnStageGimmick.h"

using std::make_unique;

void AugmentGenerator::registerDefaultTriggerPool() {
	triggerPool.clear();

	// 1. 패시브(획득 시 즉시/지속) 트리거
	registerTriggerFactory({
		"trg_acquire",
		StageGimmick::NONE,
		TriggerCategory::PASSIVE_ACQUIRE,
		[]() -> unique_ptr<ITrigger> {
			return make_unique<TrgOnAcquire>();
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
		[]() -> unique_ptr<ITrigger> {
			return make_unique<TrgOnBlockAction>(
				pickRandomShape(),
				pickRandomBlockCondition());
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
		[]() -> unique_ptr<ITrigger> {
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
		[]() -> unique_ptr<ITrigger> {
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
		[]() -> unique_ptr<ITrigger> {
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
		[]() -> unique_ptr<ITrigger> {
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
		[]() -> unique_ptr<ITrigger> {
			return make_unique<TrgOnStageGimmick>(GimmickTriggerType::LINES_IMPORTED);
		},
		[](const ITrigger&) -> string {
			return "줄 반입";
		}
	});

	registerTriggerFactory({
		"trg_block_stolen",
		StageGimmick::THIEF,
		TriggerCategory::THIEF_STOLEN,
		[]() -> unique_ptr<ITrigger> {
			return make_unique<TrgOnEvent>(Events::ON_BLOCK_STOLEN);
		},
		[](const ITrigger&) -> string { return "절도 성공"; }
	});

	// 4. 기획서 추가 트리거 (2줄 이상 동시 제거, 보드 70% 이상 점유)
	registerTriggerFactory({
		"trg_multi_line_clear",
		StageGimmick::NONE,
		TriggerCategory::ACTIVE_GENERAL,
		[]() -> unique_ptr<ITrigger> {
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
		[]() -> unique_ptr<ITrigger> {
			return make_unique<TrgOnBoardFull>(70);
		},
		[](const ITrigger&) -> string {
			return "보드 70% 이상";
		}
	});
}
