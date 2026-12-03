#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "IEffect.h"
#include "GameContext.h"

// 이후 새로 조작하는 N개 조각의 자동 낙하 속도에 배율을 적용하는 범용 효과
class EffectSlowFallSpeed : public IEffect
{
private:
	int pieceCount;
	float speedMultiplier;
	FallSpeedSource source;

public:
	explicit EffectSlowFallSpeed(int pieceCount = 2, float speedMultiplier = 0.8f,
		FallSpeedSource source = FallSpeedSource::SLOW_FALL)
		: pieceCount(std::max(1, pieceCount)), speedMultiplier(speedMultiplier), source(source) {}

	bool execute(GameContext& ctx) override {
		ctx.setTemporaryFallSpeed(source, pieceCount, speedMultiplier);
		return true;
	}

	int getPieceCount() const { return pieceCount; }
	float getSpeedMultiplier() const { return speedMultiplier; }

	string getEffectKey() const override {
		const int percent = static_cast<int>(std::lround(speedMultiplier * 100.0f));
		return "slow_fall_speed:" + std::to_string(pieceCount) + ":" + std::to_string(percent);
	}
};
