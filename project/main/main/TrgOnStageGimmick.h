#pragma once

#include <string>
#include "ITrigger.h"
#include "GameContext.h"
#include "StageGimmick.h"

// 스테이지/모드 기믹 관련 발동 조건을 하나로 묶어 처리하는 트리거
enum class GimmickTriggerType
{
	THIEF_CANCELLED,       // 도둑: 줄 제거로 예고된 조각의 칸을 지워 절도 취소 (예고당 1회)
	REINFORCED_DOWNGRADED, // 강화 칸: 줄 제거로 강화 칸이 일반 칸으로 약화 (고정 턴당 1회)
	GIANT_PLACED,          // 거대 블록: 거대 블록을 보드에 고정
	GIANT_SPAWN_FAILED,    // 거대 블록: 생성 위치가 겹쳐 생성 실패 (판당 1회)
	LINES_IMPORTED,        // 2인 협동: 상대 줄이 반입되고 플레이 계속 가능 (턴당 1회)
};

class TrgOnStageGimmick : public ITrigger
{
private:
	GimmickTriggerType type;
	int lastGuardId = -1;
	bool usedOnce = false;

public:
	explicit TrgOnStageGimmick(GimmickTriggerType type)
		: type(type) {}

	static StageGimmick gimmickOf(GimmickTriggerType t) {
		switch (t) {
		case GimmickTriggerType::THIEF_CANCELLED:
			return StageGimmick::THIEF;
		case GimmickTriggerType::REINFORCED_DOWNGRADED:
			return StageGimmick::REINFORCED;
		case GimmickTriggerType::GIANT_PLACED:
		case GimmickTriggerType::GIANT_SPAWN_FAILED:
			return StageGimmick::GIANT_BLOCK;
		case GimmickTriggerType::LINES_IMPORTED:
			return StageGimmick::LINE_IMPORT;
		default:
			return StageGimmick::NONE;
		}
	}

	GimmickTriggerType getType() const { return type; }
	StageGimmick getGimmick() const { return gimmickOf(type); }

	Events getEventType() const override {
		switch (type) {
		case GimmickTriggerType::THIEF_CANCELLED: return Events::ON_THIEF_CANCELLED;
		case GimmickTriggerType::REINFORCED_DOWNGRADED: return Events::ON_CLEAR_LINE;
		case GimmickTriggerType::GIANT_PLACED: return Events::ON_PLACE;
		case GimmickTriggerType::GIANT_SPAWN_FAILED: return Events::ON_SPAWN_FAILED;
		case GimmickTriggerType::LINES_IMPORTED: return Events::ON_LINES_IMPORTED;
		default: return Events::NONE;
		}
	}

	bool isTriggered(Events e, const GameContext& ctx) override {
		if (e != getEventType()) return false;
		switch (type) {
		case GimmickTriggerType::THIEF_CANCELLED:
			if (!ctx.event.cancelledByLineClear) {
				return false;
			}
			if (ctx.event.thiefWarningId == lastGuardId) {
				return false;
			}
			lastGuardId = ctx.event.thiefWarningId;
			return true;

		case GimmickTriggerType::REINFORCED_DOWNGRADED:
			if (ctx.event.downgradedReinforcedCount <= 0) {
				return false;
			}
			if (ctx.event.turnId == lastGuardId) {
				return false;
			}
			lastGuardId = ctx.event.turnId;
			return true;

		case GimmickTriggerType::GIANT_PLACED:
			return ctx.event.isGiant;

		case GimmickTriggerType::GIANT_SPAWN_FAILED:
			if (!ctx.event.isGiant) {
				return false;
			}
			if (usedOnce || ctx.emergencyCompressionUsed) {
				return false;
			}
			usedOnce = true;
			return true;

		case GimmickTriggerType::LINES_IMPORTED:
			if (ctx.event.importedRowCount <= 0 || !ctx.event.canContinuePlay) {
				return false;
			}
			if (ctx.event.turnId == lastGuardId) {
				return false;
			}
			lastGuardId = ctx.event.turnId;
			return true;

		default:
			return false;
		}
	}

	string getTriggerKey() const override {
		switch (type) {
		case GimmickTriggerType::THIEF_CANCELLED: return "gimmick:thief_cancelled";
		case GimmickTriggerType::REINFORCED_DOWNGRADED: return "gimmick:reinforced_downgraded";
		case GimmickTriggerType::GIANT_PLACED: return "gimmick:giant_placed";
		case GimmickTriggerType::GIANT_SPAWN_FAILED: return "gimmick:giant_spawn_failed";
		case GimmickTriggerType::LINES_IMPORTED: return "gimmick:lines_imported";
		default: return "gimmick:unknown";
		}
	}
};
