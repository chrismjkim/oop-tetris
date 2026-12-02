#pragma once
#include <string>
#include "IEffect.h"
#include "GameContext.h"
#include "CellType.h"

// 생성에 실패한 거대 블록을 같은 모양 4칸 일반 블록으로 압축해 생성 재검사를 시도하는 범용 효과
class EffectCompressGiantBlock : public IEffect
{
private:
	static void applyReinforcementToNormalBlock(Block& normalBlock, int giantLocalRow, int giantLocalCol) {
		auto& cells = normalBlock.getCells();
		const int nr = giantLocalRow / 2;
		const int nc = giantLocalCol / 2;
		if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && cells[nr][nc] != nullptr) {
			cells[nr][nc]->setType(CellState::REINFORCED);
			return;
		}
		for (int i = 0; i < 4; ++i) {
			for (int j = 0; j < 4; ++j) {
				if (cells[i][j] != nullptr) {
					cells[i][j]->setType(CellState::REINFORCED);
					return;
				}
			}
		}
	}

	static void releaseBlockCells(Block& block) {
		for (auto& row : block.getCells()) {
			for (Cell*& cell : row) {
				delete cell;
				cell = nullptr;
			}
		}
		block = Block{};
	}

public:
	bool execute(GameContext& ctx) override {
		if (ctx.emergencyCompressionUsed) {
			ctx.event.spawnRecovered = false;
			return false;
		}
		ctx.emergencyCompressionUsed = true;

		Block compressed(ctx.event.blockType, ctx.event.blockId);
		if (ctx.event.hasGiantReinforcedCell) {
			applyReinforcementToNormalBlock(
				compressed,
				ctx.event.giantReinforcedLocalRow,
				ctx.event.giantReinforcedLocalCol
			);
		}

		const bool canSpawn = ctx.bm.canPlace(compressed);
		ctx.event.spawnRecovered = canSpawn;
		if (canSpawn) {
			ctx.compressedSpawnBlock = compressed;
			return true;
		}

		releaseBlockCells(compressed);
		return false;
	}

	string getEffectDesc() const override {
		return "거대 블록을 같은 모양의 4칸 일반 블록으로 압축해 다시 생성한다 (강화 칸 유지).";
	}

	string getEffectKey() const override {
		return "compress_giant_block";
	}
};
