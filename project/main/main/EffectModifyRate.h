#pragma once
#include <cmath>
#include <string>
#include "IEffect.h"
#include "GameContext.h"

enum class RateTarget
{
	THIEF_SPAWN,
	REINFORCE,
	GIANT_BAG,
};

enum class RateModifyOp
{
	MULTIPLY,
	SET,
};

// 도둑 출현·강화 칸·거대 블록 포함 확률 등을 배율 적용 또는 고정값으로 조정하는 범용 효과
class EffectModifyRate : public IEffect
{
private:
	RateTarget target;
	RateModifyOp op;
	float value;

	static const char* targetName(RateTarget t) {
		switch (t) {
		case RateTarget::THIEF_SPAWN: return "도둑 출현 확률";
		case RateTarget::REINFORCE: return "기본 강화 확률";
		case RateTarget::GIANT_BAG: return "새 7-bag 거대 블록 포함 확률";
		default: return "확률";
		}
	}

	static const char* targetKey(RateTarget t) {
		switch (t) {
		case RateTarget::THIEF_SPAWN: return "thief";
		case RateTarget::REINFORCE: return "reinforce";
		case RateTarget::GIANT_BAG: return "giant_bag";
		default: return "unknown";
		}
	}

	static float& selectField(GameContext& ctx, RateTarget t) {
		switch (t) {
		case RateTarget::THIEF_SPAWN: return ctx.thiefRateMultiplier;
		case RateTarget::REINFORCE: return ctx.reinforceRateMultiplier;
		case RateTarget::GIANT_BAG:
		default:
			return ctx.giantBagRate;
		}
	}

public:
	EffectModifyRate(RateTarget target, RateModifyOp op, float value)
		: target(target), op(op), value(value) {}

	bool execute(GameContext& ctx) override {
		float& field = selectField(ctx, target);
		if (op == RateModifyOp::MULTIPLY) {
			field *= value;
		}
		else {
			field = value;
		}
		return true;
	}

	RateTarget getTarget() const { return target; }
	RateModifyOp getOp() const { return op; }
	float getValue() const { return value; }

	string getEffectDesc() const override {
		const int percent = static_cast<int>(std::lround(value * 100.0f));
		if (op == RateModifyOp::MULTIPLY) {
			return string(targetName(target)) + "에 " + std::to_string(percent) + "% 배율을 적용한다.";
		}
		return string(targetName(target)) + "을 " + std::to_string(percent) + "%로 조정한다.";
	}

	string getEffectKey() const override {
		const int scaled = static_cast<int>(std::lround(value * 1000.0f));
		const char* opKey = (op == RateModifyOp::MULTIPLY) ? "mul" : "set";
		return string("modify_rate:") + targetKey(target) + ":" + opKey + ":" + std::to_string(scaled);
	}
};
