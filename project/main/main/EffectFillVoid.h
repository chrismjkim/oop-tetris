#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>
#include "IEffect.h"
#include "GameContext.h"
#include "CellType.h"
#include "Util.h"

enum class VoidFillScope
{
	ALL_BOARD,
	IMPORTED_ROWS,
};

// 공극을 충전재로 채우는 범용 효과 (기본 충전량 + 증량 보너스, 전체 보드 / 반입 줄 한정 지원)
class EffectFillVoid : public IEffect
{
private:
	VoidFillScope scope;
	int baseFillCount;

	static bool isRowAllowed(const GameContext& ctx, int r, VoidFillScope scope) {
		if (scope == VoidFillScope::ALL_BOARD) {
			return true;
		}
		if (!ctx.event.importedRowIndices.empty()) {
			return std::find(ctx.event.importedRowIndices.begin(), ctx.event.importedRowIndices.end(), r)
				!= ctx.event.importedRowIndices.end();
		}
		return ctx.event.importedRowCount > 0 && r >= (Util::MAXBOARDROW - ctx.event.importedRowCount);
	}

public:
	explicit EffectFillVoid(VoidFillScope scope = VoidFillScope::ALL_BOARD, int baseFillCount = 1)
		: scope(scope), baseFillCount(std::max(1, baseFillCount)) {}

	bool isFillerEffect() const override { return true; }

	// 열별 DP로 공극 플래그 갱신 (기술_문서.txt §3)
	static void updateVoidFlagColumn(GameContext& ctx, int x) {
		constexpr int H = Util::MAXBOARDROW;
		if (x < 0 || x >= Util::MAXBOARDCOL || H < 2) {
			return;
		}

		const auto& cells = ctx.bm.getCellList();
		std::array<bool, H> above{};
		above[0] = false;
		for (int y = 1; y < H; ++y) {
			above[y] = above[y - 1] || (cells[y - 1][x] != nullptr);
		}

		bool below = false;
		ctx.isVoid[H - 1][x] = (cells[H - 1][x] == nullptr) && (cells[H - 2][x] != nullptr);
		for (int y = H - 2; y >= 0; --y) {
			below = below || (cells[y + 1][x] != nullptr);
			ctx.isVoid[y][x] = (cells[y][x] == nullptr) && above[y] && below;
		}
		ctx.dirtyVoidColumns[x] = false;
	}

	static void flushVoidFlags(GameContext& ctx) {
		for (int x = 0; x < Util::MAXBOARDCOL; ++x) {
			if (ctx.dirtyVoidColumns[x]) {
				updateVoidFlagColumn(ctx, x);
			}
		}
	}

	bool execute(GameContext& ctx) override {
		flushVoidFlags(ctx);

		const int targetCount = baseFillCount + std::max(0, ctx.fillerAmount);
		std::vector<std::pair<int, int>> selected;
		selected.reserve(targetCount);

		// 아래 줄부터, 같은 줄에서는 왼쪽부터 공극 탐색
		for (int r = Util::MAXBOARDROW - 1; r >= 0 && static_cast<int>(selected.size()) < targetCount; --r) {
			if (!isRowAllowed(ctx, r, scope)) {
				continue;
			}
			for (int c = 0; c < Util::MAXBOARDCOL && static_cast<int>(selected.size()) < targetCount; ++c) {
				if (ctx.isVoid[r][c]) {
					selected.emplace_back(r, c);
				}
			}
		}

		if (selected.empty()) {
			return false;
		}

		for (const auto& [r, c] : selected) {
			auto cell = std::make_shared<Cell>(0, ctx.event.fillerColor);
			ctx.bm.setCell(r, c, cell);
			ctx.dirtyVoidColumns[c] = true;
			if (ctx.onFillerCellPlaced) {
				ctx.onFillerCellPlaced(r, c, cell);
			}
		}

		flushVoidFlags(ctx);

		const auto& cells = ctx.bm.getCellList();
		bool hasFullLine = false;
		for (int r = 0; r < Util::MAXBOARDROW; ++r) {
			bool full = true;
			for (int c = 0; c < Util::MAXBOARDCOL; ++c) {
				if (cells[r][c] == nullptr) {
					full = false;
					break;
				}
			}
			if (full) {
				hasFullLine = true;
				break;
			}
		}

		if (hasFullLine) {
			if (ctx.onFillerLineClearDelay) {
				ctx.onFillerLineClearDelay();
			}
			if (ctx.onFillerLineClear) {
				ctx.onFillerLineClear();
			}
			else {
				const int cleared = ctx.bm.clearFullLines();
				if (cleared > 0) {
					ctx.lines += cleared;
					ctx.score += cleared * (100 + (ctx.currentStage * 10));
					ctx.dirtyVoidColumns.fill(true);
					flushVoidFlags(ctx);
					if (ctx.onDispatchChainedEvent) {
						const AugmentEventData savedEvent = ctx.event;
						ctx.event.clearedLines = cleared;
						ctx.event.downgradedReinforcedCount = 0;
						ctx.event.isFromFiller = true;
						ctx.onDispatchChainedEvent(Events::ON_CLEAR_LINE);
						ctx.event = savedEvent;
					}
				}
			}
		}

		return true;
	}

	VoidFillScope getScope() const { return scope; }
	int getBaseFillCount() const { return baseFillCount; }

	string getEffectDesc() const override {
		if (scope == VoidFillScope::IMPORTED_ROWS) {
			return "반입된 줄의 공극을 아래·왼쪽 순으로 충전재로 채운다 (기본 " + std::to_string(baseFillCount) + "칸).";
		}
		return "보드의 공극을 아래·왼쪽 순으로 충전재로 채운다 (기본 " + std::to_string(baseFillCount) + "칸).";
	}

	string getEffectKey() const override {
		const string scopeKey = (scope == VoidFillScope::IMPORTED_ROWS) ? "imported" : "all";
		return "fill_void:" + scopeKey + ":" + std::to_string(baseFillCount);
	}
};
