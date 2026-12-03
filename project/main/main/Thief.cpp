#include "Thief.h"
#include "BlockManager.h"
#include <array>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using std::rand;
using std::vector;
using std::array;
using std::pair;
using std::unordered_set;
using std::unordered_map;

int Thief::stealTargetBlock(BlockManager& board, TheftCancellation* lineClearCancellation) {
    if (lineClearCancellation) *lineClearCancellation = {};
    if (targetBlockId == 0) {
        return 0;
    }

    const int blockId = targetBlockId;
    const int expectedCellCount = targetCellCount;
    const auto& cells = board.getCellList();
    vector<pair<int, int>> targetCells;

    for (int row = 0; row < Util::MAXBOARDROW; ++row) {
        for (int col = 0; col < Util::MAXBOARDCOL; ++col) {
            const auto& cell = cells[row][col];
            if (cell != nullptr && cell->getBlockId() == blockId) {
                targetCells.emplace_back(row, col);
            }
        }
    }

    const bool cancelledByLineClear = targetCellCleared;
    targetBlockId = 0;
    targetCellCount = 0;
    resolveTurnId = 0;
    targetCellCleared = false;

    if (expectedCellCount <= 0 || targetCells.size() != static_cast<size_t>(expectedCellCount)) {
        for (const auto& [row, col] : targetCells) {
            cells[row][col]->setIsThiefTargeted(false);
        }
        if (lineClearCancellation && cancelledByLineClear) {
            *lineClearCancellation = {blockId, warningId};
        }
        return 0;
    }

    for (const auto& [row, col] : targetCells) {
        board.setCell(row, col, nullptr);
    }
    return blockId;
}

int Thief::tryTargetBlock(float rate, BlockManager& board, bool canStealGiantBlocks) {
    const double roll = rand() / (RAND_MAX + 1.0);
    if (roll >= rate) {
        return 0;
    }

    constexpr int searchDepth = 5;
    constexpr int minimumCellCount = 4;
    const auto& cells = board.getCellList();
    array<int, Util::MAXBOARDCOL> topRows;
    topRows.fill(-1);
    unordered_set<int> skippedBlockIds;
    unordered_map<int, int> cellCounts;

    for (int col = 0; col < Util::MAXBOARDCOL; ++col) {
        for (int row = 0; row < Util::MAXBOARDROW; ++row) {
            const auto& cell = cells[row][col];
            if (cell == nullptr) {
                continue;
            }
            const int blockId = cell->getBlockId();
            if (topRows[col] == -1) {
                topRows[col] = row;
                skippedBlockIds.insert(blockId);
            }
            if (blockId != 0) {
                ++cellCounts[blockId];
            }
        }
    }

    vector<int> candidates;
    for (int col = 0; col < Util::MAXBOARDCOL; ++col) {
        const int topRow = topRows[col];
        if (topRow == -1) {
            continue;
        }
        for (int row = topRow + 1; row < Util::MAXBOARDROW && row < topRow + searchDepth; ++row) {
            const auto& cell = cells[row][col];
            if (cell == nullptr || cell->getBlockId() == 0 ||
                (cell->isFromGiantBlock() && !canStealGiantBlocks)) {
                continue;
            }
            const int blockId = cell->getBlockId();
            if (cellCounts.at(blockId) >= minimumCellCount && skippedBlockIds.insert(blockId).second) {
                candidates.push_back(blockId);
            }
        }
    }
    if (candidates.empty()) {
        return 0;
    }
    targetBlockId = candidates[rand() % candidates.size()];
    targetCellCount = cellCounts.at(targetBlockId);
    ++warningId;
    targetCellCleared = false;
    for (const auto& row : cells) {
        for (const auto& cell : row) {
            if (cell != nullptr && cell->getBlockId() == targetBlockId) {
                cell->setIsThiefTargeted(true);
            }
        }
    }
    return targetBlockId;
}
