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
};

class TrgOnStageGimmick : public ITrigger
{
private:
	GimmickTriggerType type;
	int lastGuardId = -1;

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
			return StageGimmick::GIANT_BLOCK;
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
		default:
			return false;
		}
	}

	string getTriggerKey() const override {
		switch (type) {
		case GimmickTriggerType::THIEF_CANCELLED: return "gimmick:thief_cancelled";
		case GimmickTriggerType::REINFORCED_DOWNGRADED: return "gimmick:reinforced_downgraded";
		case GimmickTriggerType::GIANT_PLACED: return "gimmick:giant_placed";
		default: return "gimmick:unknown";
		}
	}
};
