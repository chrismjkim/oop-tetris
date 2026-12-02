#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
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
	std::mt19937 rng;

	static int nextEncoreBlockId() {
		static int id = -1;
		return id--;
	}

public:
	explicit EffectEncoreBlock(float chance = 0.10f)
		: chance((std::clamp)(chance, 0.0f, 1.0f)), rng(std::random_device{}()) {}

	bool execute(GameContext& ctx) override {
		if (ctx.bm.getPendingSpawn().getBlockid() != 0) {
			return false;
		}

		std::uniform_real_distribution<float> dist(0.0f, 1.0f);
		if (dist(rng) >= chance) {
			return false;
		}

		Block encore(ctx.event.blockType, nextEncoreBlockId(), false);

		const float reinforceRate = ctx.sm.getCurrentStageData().getReinforceRate() * ctx.reinforceRateMultiplier;
		if (reinforceRate > 0.0f && dist(rng) < reinforceRate) {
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
				std::uniform_int_distribution<int> cellDist(0, occupiedCount - 1);
				occupied[cellDist(rng)]->setType(CellState::REINFORCED);
			}
		}

		ctx.bm.getPendingSpawn() = std::move(encore);
		return true;
	}

	float getChance() const { return chance; }

	string getEffectDesc() const override {
		const int percent = static_cast<int>(std::lround(chance * 100.0f));
		return std::to_string(percent) + "% 확률로 같은 형태의 블록이 바로 다음에 한 번 더 등장한다.";
	}

	string getEffectKey() const override {
		const int percent = static_cast<int>(std::lround(chance * 100.0f));
		return "encore_block:" + std::to_string(percent);
	}
};
