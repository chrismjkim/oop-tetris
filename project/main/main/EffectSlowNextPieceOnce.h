#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "IEffect.h"
#include "GameContext.h"

// 같은 줄 제거에서 여러 개가 완전 파괴돼도 한 번만 다음 블록 낙하 속도를 감속시키는 효과 (천천히 꾸준히)
class EffectSlowNextPieceOnce : public IEffect
{
private:
	float speedMultiplier;
	int lastTurnId = -1;
	bool lastIsFromFiller = false;

public:
	explicit EffectSlowNextPieceOnce(float speedMultiplier = 0.5f)
		: speedMultiplier((std::clamp)(speedMultiplier, 0.1f, 1.0f)) {}

	bool execute(GameContext& ctx) override {
		if (ctx.event.turnId == lastTurnId && ctx.event.isFromFiller == lastIsFromFiller) {
			return false;
		}
		lastTurnId = ctx.event.turnId;
		lastIsFromFiller = ctx.event.isFromFiller;

		ctx.cooledPiecesRemaining = 1;
		ctx.cooledSpeedMultiplier = speedMultiplier;
		return true;
	}

	float getSpeedMultiplier() const { return speedMultiplier; }

	string getEffectDesc() const override {
		const int reductionPercent = static_cast<int>(std::lround((1.0f - speedMultiplier) * 100.0f));
		return "다음 블록의 자동 낙하 속도가 " + std::to_string(reductionPercent) + "% 감소한다 (줄 제거당 1회).";
	}

	string getEffectKey() const override {
		const int percent = static_cast<int>(std::lround(speedMultiplier * 100.0f));
		return "slow_next_piece_once:" + std::to_string(percent);
	}
};
