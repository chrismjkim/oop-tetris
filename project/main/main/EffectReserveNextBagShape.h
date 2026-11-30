#pragma once
#include <string>
#include "IEffect.h"
#include "GameContext.h"
#include "BlockType.h"

// 다음 새로 구성할 7-bag의 첫 자리에 목표 블록 형태를 예약하는 범용 효과
class EffectReserveNextBagShape : public IEffect
{
private:
	BlockType targetShape;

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

public:
	explicit EffectReserveNextBagShape(BlockType targetShape)
		: targetShape(targetShape) {}

	bool execute(GameContext& ctx) override {
		// 바구니당 예약 1건: 이미 예약이 차 있으면 먼저 들어온 예약을 유지한다.
		SevenBag& bag = ctx.bm.getSevenBag();
		if (!bag.reserveNextFirst(targetShape)) {
			ctx.hasNextBagReservation = true;
			ctx.reservedNextBagFirst = bag.getNextFirstReservation();
			return false;
		}
		ctx.hasNextBagReservation = true;
		ctx.reservedNextBagFirst = targetShape;
		return true;
	}

	BlockType getTargetShape() const { return targetShape; }

	string getEffectDesc() const override {
		return string("다음 새 7-bag의 첫 자리에 ") + shapeName(targetShape) + " 조각을 예약한다.";
	}

	string getEffectKey() const override {
		return string("reserve_next_bag:") + shapeName(targetShape);
	}
};
