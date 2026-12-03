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

public:
	explicit EffectSlowFallSpeed(int pieceCount = 2, float speedMultiplier = 0.8f)
		: pieceCount(std::max(1, pieceCount)), speedMultiplier(speedMultiplier) {}

	bool execute(GameContext& ctx) override {
		ctx.cooledPiecesRemaining = pieceCount;
		ctx.cooledSpeedMultiplier = speedMultiplier;
		return true;
	}

	int getPieceCount() const { return pieceCount; }
	float getSpeedMultiplier() const { return speedMultiplier; }

	string getEffectDesc() const override {
		const int percent = static_cast<int>(std::lround(speedMultiplier * 100.0f));
		return "이후 새로 조작을 시작하는 조각 " + std::to_string(pieceCount)
			+ "개의 자동 낙하 속도를 기본값의 " + std::to_string(percent) + "%로 적용한다.";
	}

	string getEffectKey() const override {
		const int percent = static_cast<int>(std::lround(speedMultiplier * 100.0f));
		return "slow_fall_speed:" + std::to_string(pieceCount) + ":" + std::to_string(percent);
	}
};
