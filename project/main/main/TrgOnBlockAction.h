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

	static const char* conditionName(BlockTriggerCondition cond) {
		switch (cond) {
		case BlockTriggerCondition::PLACE: return "설치";
		case BlockTriggerCondition::COMPLETE_DESTROY: return "완전 파괴";
		case BlockTriggerCondition::HOLD: return "홀드";
		default: return "";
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

	bool isTriggered(Events e, const GameContext& ctx) override {
		if (ctx.event.blockType != targetShape) {
			return false;
		}
		switch (condition) {
		case BlockTriggerCondition::PLACE:
			return e == Events::ON_PLACE;
		case BlockTriggerCondition::COMPLETE_DESTROY:
			return e == Events::ON_BLOCK_DESTROYED && ctx.event.destroyedByLineClear;
		case BlockTriggerCondition::HOLD:
			return e == Events::ON_HOLD;
		default:
			return false;
		}
	}

	BlockType getTargetShape() const { return targetShape; }
	BlockTriggerCondition getCondition() const { return condition; }

	string getTriggerDesc() const override {
		return string(shapeName(targetShape)) + " 조각 " + conditionName(condition) + " 시";
	}

	string getTriggerKey() const override {
		return string("block_action:") + shapeName(targetShape) + ":" + conditionKey(condition);
	}
};
