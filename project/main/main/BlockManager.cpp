#include "BlockManager.h"
#include <stdlib.h>

#include "Util.h"
#include <Windows.h>
#include <string>
#include <utility>

void BlockManager::Pause() {
	paused = true;
}

void BlockManager::Resume() {
	paused = false;
}

bool BlockManager::isPaused() const {
	return paused;
}

void BlockManager::resetOffBoardBlocks() {
	heldBlock = Block{};
	ghostBlock = Block{};
	pendingSpawn = Block{};
	holdLockedBlockId = 0;
}

bool BlockManager::isInside(const int row, const int col, const int i, const int j) const {
	// 좌표가 보드 범위 내에 있으면 true 리턴, OOB이면 false 리턴
	return row + i >= 0 && row + i < ROW && col + j >= 0 && col + j < COL;
}

void BlockManager::resetBlocks() {
	cellList = {};
	slamEnabled = false;
	currentBlock = Block{};
	sevenBag.clearBag();
	resetOffBoardBlocks();
}

int BlockManager::clearFullLines(bool* downgradedReinforced) {
	const auto result = clearFullLinesWithResult();
	if (downgradedReinforced) *downgradedReinforced = result.downgradedReinforcedCount > 0;
	return result.lines;
}

LineClearResult BlockManager::clearFullLinesWithResult(const std::function<void(int)>& beforeRemoval) {
	// 가득찬 줄을 한 번에 지우고 한 번에 내리기
	array<bool, ROW> fullRows{};
	LineClearResult result;

	// 아래쪽 줄부터 확인
	for (int r = ROW - 1; r >= 0; r--) {
		bool isFull = true;

		for (int c = 0; c < COL; c++) {
			if (cellList[r][c] == nullptr) {
				isFull = false;
				break;
			}
		}

		if (isFull) {
			fullRows[r] = true;
			++result.lines;
		}
	}

	if (result.lines == 0) return result;
	if (beforeRemoval) beforeRemoval(result.lines);

	// 각 칸에 대해 낙하 거리를 검사
	for (int c = 0; c < COL; c++) {
		int fallDistance = 0;
		for (int r = ROW - 1; r >= 0; r--) {
			// 현재 칸의 낙하 거리는 같은 열에서 이미 제거한 아래쪽 칸의 수다.
			CellPtr& cell = cellList[r][c];
			if (fullRows[r]) {
				// 강화칸이면 일반 칸으로 변경
				if (cell->getIsReinforced()) {
					cell->setType(CellState::NORMAL);
					++result.downgradedReinforcedCount;
				}
				// 일반칸이면 
				else {
					result.removedThiefTargetCell |= cell->getIsThiefTargeted();
					cell.reset();
					fallDistance++;
					continue;
				}
			}

			if (fallDistance > 0) {
				cellList[r + fallDistance][c] = std::move(cell);
			}
		}
	}

	return result;
}

const array<array<CellPtr, BlockManager::COL>, BlockManager::ROW>& BlockManager::getCellList() const {
	return cellList;
}

void BlockManager::setCell(int r, int c, const CellPtr& cell) {
	if (isInside(r, c, 0, 0)) cellList[r][c] = cell;
}

void BlockManager::makeNewBlock() {
	currentBlock = takeNextBlock();
}

Block BlockManager::takeNextBlock() {
	if (pendingSpawn.getBlockid() != 0) {
		return std::exchange(pendingSpawn, emptyBlock);
	}
	return sevenBag.pop();
}

void BlockManager::appendBlock(Block& block) {
	const int row = block.getRow();
	const int col = block.getCol();
	const auto& arr = block.getCells();
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (isInside(row, col, i, j) && arr[i][j] != nullptr)
				cellList[row + i][col + j] = arr[i][j];
		}
	}
}



void BlockManager::removeBlock(Block& block) {
	const int row = block.getRow();
	const int col = block.getCol();
	const auto& arr = block.getCells();
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (arr[i][j] != nullptr) {
				if (isInside(row, col, i, j)) {
					cellList[row + i][col + j] = nullptr;
				}
			}
		}
	}
}



bool BlockManager::canOccupyCell(int row, int col, int ignoredBlockId) const {
	if (row >= ROW || col < 0 || col >= COL) {
		return false;
	}
	if (row < 0) {
		return true;
	}
	const auto& cell = cellList[row][col];
	return cell == nullptr || (ignoredBlockId != 0 && cell->getBlockId() == ignoredBlockId);
}

bool BlockManager::canPlace(Block& block) const {
	const auto& cells = block.getCells();
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			if (cells[i][j] == nullptr) {
				continue;
			}

			const int row = block.getRow() + i;
			const int col = block.getCol() + j;
			if (!canOccupyCell(row, col)) {
				return false;
			}
		}
	}
	return true;
}


bool BlockManager::moveBlock(int dr, int dc) {
	const int r = currentBlock.getRow();
	const int c = currentBlock.getCol();

	removeBlock(currentBlock);
	const auto& arr = currentBlock.getCells();

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (arr[i][j] != nullptr) {
				int nextR = r + i + dr;
				int nextC = c + j + dc;

				if (!canOccupyCell(nextR, nextC)) {
					appendBlock(currentBlock);
					return false;
				}
			}
		}
	}

	currentBlock.setPos(r + dr, c + dc);
	appendBlock(currentBlock);
	return true;
}

bool BlockManager::holdBlock(bool allowGiantHold) {
	if (currentBlock.isGiant() && !allowGiantHold) {
		return false;
	}

	if (currentBlock.getBlockid() == holdLockedBlockId) {
		return false;
	}

	const bool firstHold = heldBlock.getBlockid() == 0;
	if (firstHold && pendingSpawn.getBlockid() == 0) {
		pendingSpawn = takeNextBlock();
	}
	Block incoming = firstHold ? pendingSpawn : heldBlock;
	removeBlock(currentBlock);
	if (!canPlace(incoming)) {
		appendBlock(currentBlock);
		return false;
	}

	heldBlock = currentBlock;
	heldBlock.resetForSpawn();
	currentBlock = incoming;
	if (firstHold) {
		pendingSpawn = emptyBlock;
	}
	appendBlock(currentBlock);
	holdLockedBlockId = currentBlock.getBlockid();
	return true;
}

bool BlockManager::dropBlock(vector<SlamCrush>* crushes) {
	if (crushes) crushes->clear();
	if (currentBlock.hasSlammed()) return true;
	if (!canSlam()) {
		return moveBlock(ghostBlock.getRow() - currentBlock.getRow(), 0);
	}
	while (moveDown(crushes) && !currentBlock.hasSlammed()) {
	}
	return true;
}

// 다음 블럭을 설치할 수 없으면 게임오버
bool BlockManager::isGameOver() {
	Block nextBlock = getNextBlock();
	return !canPlace(nextBlock);
}

bool BlockManager::isCurrentBlockAboveBoard() const {
	const auto& cells = currentBlock.getCells();
	for (int i = 0; i < 4 && currentBlock.getRow() + i < 0; ++i) {
		for (const auto& cell : cells[i]) {
			if (cell != nullptr) {
				return true;
			}
		}
	}
	return false;
}

bool BlockManager::canSlam() const {
	return slamEnabled && currentBlock.isGiant() && !currentBlock.hasSlammed();
}

bool BlockManager::canDescendTo(int nextRow, vector<std::pair<int, int>>* obstacles) const {
	const auto& cells = currentBlock.getCells();
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			if (cells[i][j] == nullptr) continue;
			const int row = nextRow + i;
			const int col = currentBlock.getCol() + j;
			if (canOccupyCell(row, col, currentBlock.getBlockid())) continue;
			if (!obstacles || !isInside(row, col, 0, 0)) return false;
			obstacles->emplace_back(row, col);
		}
	}
	return true;
}

void BlockManager::calculateGhostBlock() {
	ghostBlock = currentBlock;
	if (currentBlock.getBlockid() == 0 || currentBlock.hasSlammed()) return;

	vector<std::pair<int, int>> obstacles;
	auto* crushableObstacles = canSlam() ? &obstacles : nullptr;
	for (int nextRow = currentBlock.getRow() + 1; nextRow < ROW; ++nextRow) {
		if (!canDescendTo(nextRow, crushableObstacles)) return;
		ghostBlock.setPos(nextRow, currentBlock.getCol());
		if (!obstacles.empty()) return;
	}
}

const Block& BlockManager::getGhostBlock() {
	return ghostBlock;
}

const Block& BlockManager::getHeldBlock() const {
	return heldBlock;
}

const Block& BlockManager::getNextBlock() {
	return pendingSpawn.getBlockid() != 0 ? pendingSpawn : sevenBag.top();
}

bool BlockManager::moveDown(vector<SlamCrush>* crushes) {
	if (crushes) crushes->clear();
	if (currentBlock.hasSlammed()) return false;
	if (!canSlam()) return moveBlock(1, 0);

	vector<std::pair<int, int>> obstacles;
	if (!canDescendTo(currentBlock.getRow() + 1, &obstacles)) return false;

	if (crushes) crushes->reserve(obstacles.size());
	for (const auto& [row, col] : obstacles) {
		if (crushes) crushes->push_back({cellList[row][col]->getBlockId(), col});
		setCell(row, col, nullptr);
	}
	if (!obstacles.empty()) currentBlock.markSlammed();
	return moveBlock(1, 0);
}
bool BlockManager::moveLeft() { return moveBlock(0, -1); }
bool BlockManager::moveRight() { return moveBlock(0, 1); }

bool BlockManager::rotateBlock() {

	const int r = currentBlock.getRow();
	const int c = currentBlock.getCol();

	// 1. 보드에서 현재 블록 지우기
	removeBlock(currentBlock);

	// 2. 기존 Block::rotate90()을 호출해 회전된 모양 미리 계산 (원본은 아직 안 바뀜!)
	auto& currentCells = currentBlock.getCells();
	auto rotatedCells = currentBlock.rotate90(currentCells);

	// 3. 회전된 모양이 벽이나 다른 블록과 부딪히는지 검사
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (rotatedCells[i][j] != nullptr) {
				if (!canOccupyCell(r + i, c + j)) {
					appendBlock(currentBlock);
					return false;
				}
			}
		}
	}

	// 4. 안 부딪히면 실제 블록 배열에 회전 결과 덮어쓰고 보드에 그리기
	currentCells = rotatedCells;
	appendBlock(currentBlock);
	return true;
}
