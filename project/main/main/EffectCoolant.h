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
		constexpr int permanentPieces = 999999;
		if (ctx.cooledPiecesRemaining > 0 && ctx.cooledSpeedMultiplier > 0.0f) {
			ctx.cooledSpeedMultiplier = (std::max)(0.1f, ctx.cooledSpeedMultiplier * speedMultiplier);
		}
		else {
			ctx.cooledSpeedMultiplier = speedMultiplier;
		}
		ctx.cooledPiecesRemaining = (std::max)(ctx.cooledPiecesRemaining, permanentPieces);
		return true;
	}

	float getSpeedMultiplier() const { return speedMultiplier; }

	string getEffectDesc() const override {
		const int reductionPercent = static_cast<int>(std::lround((1.0f - speedMultiplier) * 100.0f));
		return "블록의 자동 낙하 속도가 " + std::to_string(reductionPercent) + "% 감소한다.";
	}

	string getEffectKey() const override {
		const int percent = static_cast<int>(std::lround(speedMultiplier * 100.0f));
		return "coolant:" + std::to_string(percent);
	}
};
