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
	currentBlock = Block{};
	sevenBag.clearBag();
	resetOffBoardBlocks();
}

int BlockManager::clearFullLines(bool* downgradedReinforced) {
	// 가득찬 줄을 한 번에 지우고 한 번에 내리기
	array<bool, ROW> fullRows{};
	int clearedLines = 0;
	if (downgradedReinforced) *downgradedReinforced = false;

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
			clearedLines++;
		}
	}

	if (clearedLines == 0) {
		return 0;
	}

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
					if (downgradedReinforced) *downgradedReinforced = true;
				}
				// 일반칸이면 
				else {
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

	return clearedLines;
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



bool BlockManager::canPlace(Block& block) const {
	const auto& cells = block.getCells();
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			if (cells[i][j] == nullptr) {
				continue;
			}

			const int row = block.getRow() + i;
			const int col = block.getCol() + j;
			if (!isInside(row, col, 0, 0) || cellList[row][col] != nullptr) {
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

				if (!isInside(r + dr, c + dc, i, j) || cellList[nextR][nextC] != nullptr) {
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

bool BlockManager::dropBlock() {
    const int distance = ghostBlock.getRow() - currentBlock.getRow();
    return moveBlock(distance, 0);
}

// 다음 블럭을 설치할 수 없으면 게임오버
bool BlockManager::isGameOver() {
	Block nextBlock = getNextBlock();
	return !canPlace(nextBlock);
}

void BlockManager::calculateGhostBlock() {
	const Block& block = currentBlock;
	ghostBlock = block;
	if (block.getBlockid() == 0) {
		return;
	}

	const auto& cells = block.getCells();
	const int col = block.getCol();
	for (int nextRow = block.getRow() + 1; nextRow < ROW; ++nextRow) {
		for (int i = 0; i < 4; ++i) {
			for (int j = 0; j < 4; ++j) {
				if (cells[i][j] == nullptr) {
					continue;
				}
				if (!isInside(nextRow, col, i, j)) {
					return;
				}
				const auto& occupied = cellList[nextRow + i][col + j];
				if (occupied != nullptr && occupied->getBlockId() != block.getBlockid()) {
					return;
				}
			}
		}
		ghostBlock.setPos(nextRow, col);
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

// 기존 함수들은 한 줄로 연결
bool BlockManager::moveDown() { return moveBlock(1, 0); }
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
				if (!isInside(r, c, i, j) || cellList[r + i][c + j] != nullptr) {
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
