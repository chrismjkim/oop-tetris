#pragma once
#include <algorithm>
#include <random>
#include <string>
#include <vector>
#include "IEffect.h"
#include "GameContext.h"
#include "CellType.h"
#include "Util.h"

// 보드의 강화 칸 중 무작위로 최대 N개를 일반 칸으로 바꾸는 효과 (갈 때도 예술로)
class EffectDowngradeRandomReinforced : public IEffect
{
private:
	int maxCount;
	std::mt19937 rng;

public:
	explicit EffectDowngradeRandomReinforced(int maxCount = 3)
		: maxCount((std::max)(1, maxCount)), rng(std::random_device{}()) {}

	bool execute(GameContext& ctx) override {
		const auto& cells = ctx.bm.getCellList();
		std::vector<CellPtr> reinforced;

		for (int r = 0; r < Util::MAXBOARDROW; ++r) {
			for (int c = 0; c < Util::MAXBOARDCOL; ++c) {
				const auto& cell = cells[r][c];
				if (cell != nullptr && (cell->getIsReinforced() || cell->getType() == CellState::REINFORCED)) {
					reinforced.push_back(cell);
				}
			}
		}

		if (reinforced.empty()) {
			return false;
		}

		std::shuffle(reinforced.begin(), reinforced.end(), rng);
		const int limit = (std::min)(maxCount, static_cast<int>(reinforced.size()));
		for (int i = 0; i < limit; ++i) {
			reinforced[i]->setType(CellState::NORMAL);
		}
		return true;
	}

	int getMaxCount() const { return maxCount; }

	string getEffectDesc() const override {
		return "무작위로 고른 강화 칸 " + std::to_string(maxCount) + "개를 일반 칸으로 바꾼다.";
	}

	string getEffectKey() const override {
		return "downgrade_random_reinforced:" + std::to_string(maxCount);
	}
};
