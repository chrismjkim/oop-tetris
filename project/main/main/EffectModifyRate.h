#pragma once
#include <cmath>
#include <string>
#include "IEffect.h"
#include "GameContext.h"

enum class RateTarget
{
	THIEF_SPAWN,
	REINFORCE,
};

// 도둑 출현·강화 블록 확률에 배율을 곱하는 효과
class EffectModifyRate : public IEffect
{
private:
	RateTarget target;
	float multiplier;

	static const char* targetName(RateTarget t) {
		switch (t) {
		case RateTarget::THIEF_SPAWN: return "도둑 출현 확률";
		case RateTarget::REINFORCE: return "기본 강화 확률";
		default: return "확률";
		}
	}

	static const char* targetKey(RateTarget t) {
		switch (t) {
		case RateTarget::THIEF_SPAWN: return "thief";
		case RateTarget::REINFORCE: return "reinforce";
		default: return "unknown";
		}
	}

	static float& selectField(GameContext& ctx, RateTarget t) {
		return t == RateTarget::THIEF_SPAWN ? ctx.thiefRateMultiplier : ctx.reinforceRateMultiplier;
	}

public:
	EffectModifyRate(RateTarget target, float multiplier)
		: target(target), multiplier(multiplier) {}

	bool execute(GameContext& ctx) override {
		selectField(ctx, target) *= multiplier;
		return true;
	}

	RateTarget getTarget() const { return target; }
	float getValue() const { return multiplier; }

	string getEffectDesc() const override {
		const int percent = static_cast<int>(std::lround(multiplier * 100.0f));
		return string(targetName(target)) + "에 " + std::to_string(percent) + "% 배율을 적용한다.";
	}

	string getEffectKey() const override {
		const int scaled = static_cast<int>(std::lround(multiplier * 1000.0f));
		return string("modify_rate:") + targetKey(target) + ":mul:" + std::to_string(scaled);
	}
};
