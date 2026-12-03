#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "IEffect.h"
#include "GameContext.h"

// 블록의 자동 낙하 속도를 지속적으로 감속시키는 효과 (냉각제)
class EffectCoolant : public IEffect
{
private:
	float speedMultiplier;

public:
	explicit EffectCoolant(float speedMultiplier = 0.5f)
		: speedMultiplier((std::clamp)(speedMultiplier, 0.1f, 1.0f)) {}

	bool execute(GameContext& ctx) override {
		ctx.coolantMultiplier = (std::max)(0.1f, ctx.coolantMultiplier * speedMultiplier);
		return true;
	}

	float getSpeedMultiplier() const { return speedMultiplier; }

	string getEffectKey() const override {
		const int percent = static_cast<int>(std::lround(speedMultiplier * 100.0f));
		return "coolant:" + std::to_string(percent);
	}
};
