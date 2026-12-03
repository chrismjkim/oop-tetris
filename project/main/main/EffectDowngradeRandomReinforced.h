#pragma once
#include <algorithm>
#include <cstdlib>
#include <string>
#include <utility>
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

public:
	explicit EffectDowngradeRandomReinforced(int maxCount = 3)
		: maxCount((std::max)(1, maxCount)) {}

	bool execute(GameContext& ctx) override {
		using std::rand;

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

		const int reinforcedCount = static_cast<int>(reinforced.size());
		const int limit = (std::min)(maxCount, reinforcedCount);
		for (int i = 0; i < limit; ++i) {
			const int selected = i + rand() % (reinforcedCount - i);
			std::swap(reinforced[i], reinforced[selected]);
			reinforced[i]->setType(CellState::NORMAL);
		}
		return true;
	}

	int getMaxCount() const { return maxCount; }

	string getEffectKey() const override {
		return "downgrade_random_reinforced:" + std::to_string(maxCount);
	}
};
