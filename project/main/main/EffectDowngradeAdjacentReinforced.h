#pragma once
#include <algorithm>
#include <string>
#include <utility>
#include <vector>
#include "IEffect.h"
#include "GameContext.h"
#include "CellType.h"
#include "Util.h"

// 고정한 블록의 외곽 변에 닿은 기존 강화 칸을 최대 N개 일반 칸으로 약화시키는 범용 효과
class EffectDowngradeAdjacentReinforced : public IEffect
{
private:
	int maxCount;

public:
	explicit EffectDowngradeAdjacentReinforced(int maxCount = 2)
		: maxCount(std::max(1, maxCount)) {}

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

		std::vector<std::pair<int, int>> candidates;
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
						neighbor->getType() == CellState::REINFORCED) {
						candidates.emplace_back(nr, nc);
					}
				}
			}
		}

		if (candidates.empty()) {
			return false;
		}

		// 아래 줄 우선(row 내림차순), 같은 줄에서는 왼쪽 우선(col 오름차순)
		std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
			if (a.first != b.first) {
				return a.first > b.first;
			}
			return a.second < b.second;
		});
		candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());

		const int limit = std::min<int>(maxCount, static_cast<int>(candidates.size()));
		for (int i = 0; i < limit; ++i) {
			const auto [r, c] = candidates[i];
			cells[r][c]->setType(CellState::NORMAL);
		}
		return true;
	}

	int getMaxCount() const { return maxCount; }

	string getEffectDesc() const override {
		return "인접한 강화 칸을 최대 " + std::to_string(maxCount) + "개 일반 칸으로 바꾼다 (아래·왼쪽 우선).";
	}

	string getEffectKey() const override {
		return "downgrade_adj_reinforced:" + std::to_string(maxCount);
	}
};
