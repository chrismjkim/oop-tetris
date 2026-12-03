#pragma once

#include "SevenBag.h"
#include "Block.h"
#include "BlockType.h"
#include "Cell.h"
#include <array>
#include <functional>
#include <utility>
#include <vector>
#include "Util.h"

using std::vector;

struct LineClearResult {
	int lines = 0;
	int downgradedReinforcedCount = 0;
	bool removedThiefTargetCell = false;
};

struct SlamCrush {
	int blockId = 0;
	int column = -1;
};

// 블록 생성 및 블록 개체 관리
class BlockManager
{
private:
	static inline constexpr int ROW = Util::MAXBOARDROW;
	static inline constexpr int COL = Util::MAXBOARDCOL;
	int blocks = 0;
	array<array<CellPtr, COL>, ROW> cellList{};
	bool paused = false;
	bool slamEnabled = false;
	SevenBag sevenBag = SevenBag();
	Block currentBlock;
	Block emptyBlock = Block();
	Block heldBlock;
	Block ghostBlock;
	Block pendingSpawn; // 첫 홀드가 막히면 다음에 등장할 블록을 보관
	
	int holdLockedBlockId = 0;
	Block takeNextBlock();
	bool moveBlock(int dr, int dc);
	bool canOccupyCell(int row, int col, int ignoredBlockId = 0) const;
	bool canSlam() const;
	bool canDescendTo(int nextRow, vector<std::pair<int, int>>* obstacles = nullptr) const;
	
public:
	BlockManager() = default;
	BlockManager(const BlockManager&) = delete;
	BlockManager& operator=(const BlockManager&) = delete;
	void Pause();
	void Resume();
	bool isPaused() const;
	void resetBlocks();
	void resetOffBoardBlocks();
	bool canPlace(Block& block) const;
	void makeNewBlock();
	void appendBlock(Block& block);
	void removeBlock(Block& block);
	void calculateGhostBlock();

	const array<array<CellPtr, COL>, ROW>& getCellList() const;
	void setCell(int r, int c, const CellPtr& cell);
	bool isInside(const int row, const int col, const int i, const int j) const;
	bool moveDown(vector<SlamCrush>* crushes = nullptr);
	bool moveLeft();
	bool moveRight();
	bool rotateBlock();
	bool holdBlock(bool allowGiantHold = false);
	bool dropBlock(vector<SlamCrush>* crushes = nullptr);
	void enableSlam() { slamEnabled = true; }
	bool isSlamEnabled() const { return slamEnabled; }
	bool isGameOver();
	bool isCurrentBlockAboveBoard() const;
	Block& getCurrentBlock() { return currentBlock; }
	const Block& getCurrentBlock() const { return currentBlock; }
	const Block& getHeldBlock() const;
	const Block& getNextBlock();
	const Block& getGhostBlock();
	int clearFullLines(bool* downgradedReinforced = nullptr);
	LineClearResult clearFullLinesWithResult(const std::function<void(int)>& beforeRemoval = {});
	SevenBag& getSevenBag() { return sevenBag; }
	Block& getPendingSpawn() { return pendingSpawn; }
};

