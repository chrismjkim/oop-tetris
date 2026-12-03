#pragma once
#include "ITrigger.h"
#include "GameContext.h"
#include "BlockType.h"

enum class BlockTriggerCondition
{
	PLACE,			  // 블럭 설치 시
	COMPLETE_DESTROY, // 블럭 파괴 시
	HOLD,			  // 블럭 홀드 시
};

// 블럭의 조건과 관련해서 발동하는 트리거
class TrgOnBlockAction : public ITrigger
{
private:
	BlockType targetShape;
	BlockTriggerCondition condition;

	static const char* shapeName(BlockType type) {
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

	static const char* conditionKey(BlockTriggerCondition cond) {
		switch (cond) {
		case BlockTriggerCondition::PLACE: return "place";
		case BlockTriggerCondition::COMPLETE_DESTROY: return "destroy";
		case BlockTriggerCondition::HOLD: return "hold";
		default: return "unknown";
		}
	}

public:
	TrgOnBlockAction(BlockType targetShape, BlockTriggerCondition condition)
		: targetShape(targetShape), condition(condition) {}

	Events getEventType() const override {
		switch (condition) {
		case BlockTriggerCondition::PLACE: return Events::ON_PLACE;
		case BlockTriggerCondition::COMPLETE_DESTROY: return Events::ON_BLOCK_DESTROYED;
		case BlockTriggerCondition::HOLD: return Events::ON_HOLD;
		default: return Events::NONE;
		}
	}

	bool isTriggered(Events e, const GameContext& ctx) override {
		return e == getEventType() && ctx.event.blockType == targetShape &&
			(condition != BlockTriggerCondition::COMPLETE_DESTROY || ctx.event.destroyedByLineClear);
	}

	BlockType getTargetShape() const { return targetShape; }
	BlockTriggerCondition getCondition() const { return condition; }

	string getTriggerKey() const override {
		return string("block_action:") + shapeName(targetShape) + ":" + conditionKey(condition);
	}
};
