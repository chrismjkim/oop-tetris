#pragma once
#include <algorithm>
#include <string>
#include "ITrigger.h"
#include "GameContext.h"
#include "CellType.h"
#include "Util.h"

// 보드가 일정 비율 이상 차 있을 때 블록 고정 시 발동하는 트리거 (예: 패닉하지 않기)
class TrgOnBoardFull : public ITrigger
{
private:
	int thresholdPercent;

public:
	explicit TrgOnBoardFull(int thresholdPercent = 70)
		: thresholdPercent((std::clamp)(thresholdPercent, 1, 100)) {}

	bool isTriggered(Events e, const GameContext& ctx) override {
		if (e != Events::ON_PLACE) {
			return false;
		}

		const auto& cells = ctx.bm.getCellList();
		constexpr int H = Util::MAXBOARDROW;
		constexpr int W = Util::MAXBOARDCOL;
		constexpr int totalCells = H * W;
		int remainingOccupied = 0;

		for (int r = 0; r < H; ++r) {
			int rowOccupied = 0;
			int rowReinforced = 0;
			for (int c = 0; c < W; ++c) {
				const auto& cell = cells[r][c];
				if (cell != nullptr) {
					++rowOccupied;
					if (cell->getIsReinforced() || cell->getType() == CellState::REINFORCED) {
						++rowReinforced;
					}
				}
			}
			// 완성된 줄은 일반 칸이 제거되고 강화 칸만 남는다.
			remainingOccupied += (rowOccupied == W) ? rowReinforced : rowOccupied;
		}

		return remainingOccupied * 100 >= totalCells * thresholdPercent;
	}

	int getThresholdPercent() const { return thresholdPercent; }

	string getTriggerDesc() const override {
		return "보드의 " + std::to_string(thresholdPercent) + "% 이상이 차 있을 때";
	}

	string getTriggerKey() const override {
		return "board_full:" + std::to_string(thresholdPercent);
	}
};
