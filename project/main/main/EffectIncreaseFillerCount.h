#pragma once
#include <algorithm>
#include <string>
#include "IEffect.h"
#include "GameContext.h"

// 충전재 발동당 채우는 칸 수를 늘리는 범용 효과
class EffectIncreaseFillerCount : public IEffect
{
private:
	int delta;

public:
	explicit EffectIncreaseFillerCount(int delta = 1)
		: delta(std::max(1, delta)) {}

	bool execute(GameContext& ctx) override {
		ctx.fillerAmount += delta;
		return true;
	}

	int getDelta() const { return delta; }

	string getEffectDesc() const override {
		return "충전재 발동 시 채우는 공극 칸 수를 " + std::to_string(delta) + "칸 늘린다.";
	}

	string getEffectKey() const override {
		return "increase_filler_count:" + std::to_string(delta);
	}
};
