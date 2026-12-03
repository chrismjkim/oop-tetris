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

	bool isTriggered(Events e, const GameContext& ctx) override {
		switch (type) {
		case GimmickTriggerType::THIEF_CANCELLED:
			if (e != Events::ON_THIEF_CANCELLED || !ctx.event.cancelledByLineClear) {
				return false;
			}
			if (ctx.event.thiefWarningId == lastGuardId) {
				return false;
			}
			lastGuardId = ctx.event.thiefWarningId;
			return true;

		case GimmickTriggerType::REINFORCED_DOWNGRADED:
			if (e != Events::ON_CLEAR_LINE || ctx.event.downgradedReinforcedCount <= 0) {
				return false;
			}
			if (ctx.event.turnId == lastGuardId) {
				return false;
			}
			lastGuardId = ctx.event.turnId;
			return true;

		case GimmickTriggerType::GIANT_PLACED:
			return e == Events::ON_PLACE && ctx.event.isGiant;

		case GimmickTriggerType::GIANT_SPAWN_FAILED:
			if (e != Events::ON_SPAWN_FAILED || !ctx.event.isGiant) {
				return false;
			}
			if (usedOnce || ctx.emergencyCompressionUsed) {
				return false;
			}
			usedOnce = true;
			return true;

		case GimmickTriggerType::LINES_IMPORTED:
			if (e != Events::ON_LINES_IMPORTED || ctx.event.importedRowCount <= 0 || !ctx.event.canContinuePlay) {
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

	string getTriggerDesc() const override {
		switch (type) {
		case GimmickTriggerType::THIEF_CANCELLED:
			return "줄 제거로 절도가 취소될 때 (예고당 1회)";
		case GimmickTriggerType::REINFORCED_DOWNGRADED:
			return "줄 제거로 강화 칸이 일반 칸으로 바뀔 때 (턴당 1회)";
		case GimmickTriggerType::GIANT_PLACED:
			return "거대 블록을 보드에 고정할 때";
		case GimmickTriggerType::GIANT_SPAWN_FAILED:
			return "거대 블록 생성에 실패할 때 (판당 1회)";
		case GimmickTriggerType::LINES_IMPORTED:
			return "상대 줄이 반입되었을 때 (턴당 1회)";
		default:
			return "";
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
