#pragma once
#include <string>
#include "IEffect.h"
#include "GameContext.h"
#include "CellType.h"
#include "Util.h"

// 고정한 블록에 인접한 다른 블록의 모든 강화 칸을 일반 칸으로 바꾸는 효과 (연화제)
class EffectSoftener : public IEffect
{
public:
	bool execute(GameContext& ctx) override {
		const int placedBlockId = ctx.event.blockId;
		if (placedBlockId == 0) {
			return false;
		}

		const auto& cells = ctx.bm.getCellList();
		constexpr int H = Util::MAXBOARDROW;
		constexpr int W = Util::MAXBOARDCOL;
		constexpr int dr[4] = { -1, 1, 0, 0 };
		constexpr int dc[4] = { 0, 0, -1, 1 };

		bool downgradedAny = false;
		for (int r = 0; r < H; ++r) {
			for (int c = 0; c < W; ++c) {
				const auto& cur = cells[r][c];
				if (cur == nullptr || cur->getBlockId() != placedBlockId) {
					continue;
				}
				for (int d = 0; d < 4; ++d) {
					const int nr = r + dr[d];
					const int nc = c + dc[d];
					if (nr < 0 || nr >= H || nc < 0 || nc >= W) {
						continue;
					}
					const auto& neighbor = cells[nr][nc];
					if (neighbor != nullptr &&
						neighbor->getBlockId() != placedBlockId &&
						(neighbor->getIsReinforced() || neighbor->getType() == CellState::REINFORCED)) {
						neighbor->setType(CellState::NORMAL);
						downgradedAny = true;
					}
				}
			}
		}

		return downgradedAny;
	}

	string getEffectDesc() const override {
		return "줄 제거 전에 인접한 블록의 강화 칸을 일반 칸으로 바꾼다.";
	}

	string getEffectKey() const override {
		return "softener_all_adjacent";
	}
};
