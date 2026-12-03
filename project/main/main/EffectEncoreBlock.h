#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>
#include "IEffect.h"
#include "GameContext.h"
#include "CellType.h"

// 일정 확률로 방금 설치한 블록과 같은 형태의 블록을 바로 다음 순서로 예약하는 효과 (앵콜)
class EffectEncoreBlock : public IEffect
{
private:
	float chance;

	static int nextEncoreBlockId() {
		static int id = -1;
		return id--;
	}

public:
	explicit EffectEncoreBlock(float chance = 0.10f)
		: chance((std::clamp)(chance, 0.0f, 1.0f)) {}

	bool execute(GameContext& ctx) override {
		using std::rand;

		if (ctx.bm.getPendingSpawn().getBlockid() != 0) {
			return false;
		}

		if (rand() / (RAND_MAX + 1.0) >= chance) {
			return false;
		}

		Block encore(ctx.event.blockType, nextEncoreBlockId(), false);

		const float reinforceRate = ctx.sm.getCurrentStageData().getReinforceRate() * ctx.reinforceRateMultiplier;
		if (reinforceRate > 0.0f && rand() / (RAND_MAX + 1.0) < reinforceRate) {
			std::array<Cell*, 16> occupied{};
			int occupiedCount = 0;
			for (const auto& row : encore.getCells()) {
				for (const auto& cell : row) {
					if (cell != nullptr) {
						occupied[occupiedCount++] = cell.get();
					}
				}
			}
			if (occupiedCount > 0) {
				occupied[rand() % occupiedCount]->setType(CellState::REINFORCED);
			}
		}

		ctx.bm.getPendingSpawn() = std::move(encore);
		return true;
	}

	float getChance() const { return chance; }

	string getEffectKey() const override {
		const int percent = static_cast<int>(std::lround(chance * 100.0f));
		return "encore_block:" + std::to_string(percent);
	}
};
