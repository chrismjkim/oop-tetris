#include "GameManager.h"
#include "Block.h"
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

GameManager::GameManager() :
	score(0), lines(0), bm(), dm(), im(), sm(), am(),
	ctx(score, lines, current_stage, bm, sm) {
	setupAugmentCallbacks();
}

void GameManager::setupAugmentCallbacks() {
	ctx.onFillerCellPlaced = [this](int, int, const CellPtr&) {
		dm.showCells(bm.getCellList());
		Sleep(250);
	};

	ctx.onFillerLineClearDelay = []() {
		Sleep(500);
	};

	ctx.onFillerLineClear = [this]() -> int {
		const int cleared = bm.clearFullLines();
		if (cleared > 0) {
			lines += cleared;
			score += cleared * (100 + (current_stage * 10) + (rand() % 10));
			ctx.dirtyVoidColumns.fill(true);

			if (lines >= sm.getStageData(current_stage).getClearLine()) {
				if (current_stage < 9) {
					current_stage++;
					lines = 0;
					am.checkEvent(Events::ON_STAGE_CLEAR, ctx);
				}
			}

			dm.showHUD(current_stage, score, lines);
			dm.showCells(bm.getCellList());

			const AugmentEventData savedEvent = ctx.event;
			ctx.event.clearedLines = cleared;
			ctx.event.downgradedReinforcedCount = 0;
			ctx.event.turnId = turnId;
			ctx.event.isFromFiller = true;
			am.checkEvent(Events::ON_CLEAR_LINE, ctx);
			dispatchDestroyedBlocks();
			ctx.event = savedEvent;
		}
		return cleared;
	};

	ctx.onDispatchChainedEvent = [this](Events chainedEvent) {
		am.checkEvent(chainedEvent, ctx);
	};
}

void GameManager::consumeCoolingForNewPiece() {
	if (ctx.cooledPiecesRemaining > 0) {
		currentPieceCooled = true;
		ctx.cooledPiecesRemaining--;
	}
	else {
		currentPieceCooled = false;
	}
}

void GameManager::dispatchDestroyedBlocks() {
	if (placedBlockTypes.empty()) {
		return;
	}

	std::unordered_set<int> survivingIds;
	const auto& cells = bm.getCellList();
	for (int r = 0; r < Util::MAXBOARDROW; ++r) {
		for (int c = 0; c < Util::MAXBOARDCOL; ++c) {
			if (cells[r][c] != nullptr && cells[r][c]->getBlockId() != 0) {
				survivingIds.insert(cells[r][c]->getBlockId());
			}
		}
	}

	vector<std::pair<int, BlockType>> destroyed;
	for (auto it = placedBlockTypes.begin(); it != placedBlockTypes.end(); ) {
		if (survivingIds.find(it->first) == survivingIds.end()) {
			destroyed.emplace_back(it->first, it->second);
			it = placedBlockTypes.erase(it);
		}
		else {
			++it;
		}
	}

	const AugmentEventData savedEvent = ctx.event;
	for (const auto& [blockId, blockType] : destroyed) {
		ctx.event = AugmentEventData{};
		ctx.event.blockId = blockId;
		ctx.event.blockType = blockType;
		ctx.event.destroyedByLineClear = true;
		ctx.event.turnId = turnId;
		am.checkEvent(Events::ON_BLOCK_DESTROYED, ctx);
	}
	ctx.event = savedEvent;
}

bool GameManager::addDebugAugment(Augment aug) {
	return am.addAug(move(aug), ctx);
}

enum class gameMode {
	// SOLO
	// DUO
	// SOLO_INF
};

void GameManager::run() {
	init();
	dm.showLogo();
	while (true) {
		bm.Resume();
		bm.resetBlocks();
		score = 0;
		lines = 0;
		turnId = 0;
		currentPieceCooled = false;
		heldPieceCooled = false;
		placedBlockTypes.clear();
		ctx.dirtyVoidColumns.fill(true);
		ctx.cooledPiecesRemaining = 0;
		ctx.event = AugmentEventData{};
		while (!eventQueue.empty()) eventQueue.pop();

		current_stage = dm.showKeys();
		dm.showLayout();
		dm.showHUD(current_stage, score, lines);

		int stick_rate = sm.getStageData(current_stage).getStickRate();
		int tick = 0;

		Block currentBlock = bm.make_new_block();
		consumeCoolingForNewPiece();
		bm.appendBlock(currentBlock);
		dm.showNext(bm.getNextBlock());
		bm.calculateGhostBlock(currentBlock);
		dm.showCells(bm.getCellList());
		dm.showGhost(bm.getGhostBlock());
		dm.showBlock(currentBlock);

		while (true) {
			const Inputs input = im.checkInput();
			if (input == Inputs::QUIT) {
				return;
			}
			if (!bm.isPaused()) {
				updateBoard(input, currentBlock, tick);
			}
			Sleep(30);
		}
	}
}

void GameManager::updateBoard(Inputs input, Block& currentBlock, int& tick) {
	// 재개 시 이전 이벤트를 먼저 마무리한다.
	if (!eventQueue.empty()) {
		processEvents(currentBlock);
		if (bm.isPaused()) {
			return;
		}
	}

	im.processInput(input, bm, currentBlock, eventQueue);
	if (input == Inputs::DOWN) {
		tick = 0;
	}
	if (input == Inputs::HOLD) {
		const BlockType heldShape = currentBlock.getType();
		const int heldBlockId = currentBlock.getBlockid();
		const bool firstHold = bm.getHeldBlock().getBlockid() == 0;
		if (bm.holdBlock(currentBlock)) {
			tick = 0;
			// 홀드 증강 실행 (낙하 중 블록을 잠시 보드에서 제외해 공극 판정 왜곡 방지)
			bm.removeBlock(currentBlock);
			ctx.dirtyVoidColumns.fill(true);
			ctx.event = AugmentEventData{};
			ctx.event.blockType = heldShape;
			ctx.event.blockId = heldBlockId;
			ctx.event.turnId = turnId;
			am.checkEvent(Events::ON_HOLD, ctx);
			bm.appendBlock(currentBlock);

			if (firstHold) {
				heldPieceCooled = currentPieceCooled;
				consumeCoolingForNewPiece();
			}
			else {
				std::swap(currentPieceCooled, heldPieceCooled);
			}

			bm.calculateGhostBlock(currentBlock);
			dm.showCells(bm.getCellList());
			dm.showGhost(bm.getGhostBlock());
			dm.showBlock(currentBlock);

			dm.showHold(bm.getHeldBlock());
			dm.showNext(bm.getNextBlock());
			dm.showCells(bm.getCellList());
			dm.showHUD(current_stage, score, lines);
		}
	}
	if (bm.isPaused()) {
		return;
	}

	if (input != Inputs::DROP) {
		tick++;
		int fallInterval = 20;
		if (currentPieceCooled && ctx.cooledSpeedMultiplier > 0.0f) {
			fallInterval = (std::max)(1, static_cast<int>(std::lround(20.0f / ctx.cooledSpeedMultiplier)));
		}
		if (tick >= fallInterval) {
			tick = 0;
			if (bm.moveDown(currentBlock)) {
				eventQueue.push(Events::ON_MOVE_BLOCK);
			}
			else {
				eventQueue.push(Events::ON_PLACE);
			}
		}
	}

	processEvents(currentBlock);
}

// queue에 있는 이벤트들 순차 핸들링
void GameManager::processEvents(Block& currentBlock) {
	while (!eventQueue.empty() && !bm.isPaused()) {
		Events e = eventQueue.front();
		eventQueue.pop();

		switch (e)
		{
		case Events::ON_MOVE_BLOCK:
		case Events::ON_ROTATE_BLOCK:
			bm.calculateGhostBlock(currentBlock);
			ctx.event = AugmentEventData{};
			ctx.event.blockType = currentBlock.getType();
			ctx.event.blockId = currentBlock.getBlockid();
			ctx.event.turnId = turnId;
			am.checkEvent(e, ctx);
			dm.showCells(bm.getCellList());
			dm.showGhost(bm.getGhostBlock());
			dm.showBlock(currentBlock);
			break;

		case Events::ON_PLACE: {
			turnId++;
			placedBlockTypes[currentBlock.getBlockid()] = currentBlock.getType();
			ctx.dirtyVoidColumns.fill(true);

			// 0. 블록 고정 직후 증강 처리 (줄 제거 검사 전)
			ctx.event = AugmentEventData{};
			ctx.event.blockType = currentBlock.getType();
			ctx.event.blockId = currentBlock.getBlockid();
			ctx.event.turnId = turnId;
			am.checkEvent(Events::ON_PLACE, ctx);

			// 1. 먼저 꽉 찬 줄이 있는지 검사하고 삭제
			int cleared = bm.clearFullLines();
			if (cleared > 0) {
				lines += cleared;
				score += cleared * (100 + (current_stage * 10) + (rand() % 10));
				ctx.dirtyVoidColumns.fill(true);
				ctx.event.clearedLines = cleared;
				ctx.event.isFromFiller = false;
				dispatchDestroyedBlocks();
				eventQueue.push(Events::ON_CLEAR_LINE);
			}

			// 2. 새 블록 생성 및 화면 갱신
			// currentBlock = bm.make_new_block(sm.getStageData(current_stage).getStickRate());
			currentBlock = bm.make_new_block();
			consumeCoolingForNewPiece();
			bm.appendBlock(currentBlock);
			dm.showNext(bm.getNextBlock());
			bm.calculateGhostBlock(currentBlock);
			dm.showCells(bm.getCellList());
			dm.showGhost(bm.getGhostBlock());
			dm.showBlock(currentBlock);
			break;
		}

		case Events::ON_CLEAR_LINE: {
			// 줄 제거 증강 처리 (새로 생성된 낙하 블록은 잠시 보드에서 제외)
			if (currentBlock.getBlockid() != 0) {
				bm.removeBlock(currentBlock);
			}
			am.checkEvent(Events::ON_CLEAR_LINE, ctx);
			if (currentBlock.getBlockid() != 0) {
				bm.appendBlock(currentBlock);
			}

			// 스테이지 목표 라인 달성 시 다음 스테이지로 이동
			if (lines >= sm.getStageData(current_stage).getClearLine()) {
				if (current_stage < 9) {
					current_stage++;
					lines = 0;
					am.checkEvent(Events::ON_STAGE_CLEAR, ctx);
				}
			}
			// 변경된 스탯(스테이지, 점수, 라인 수) 화면에 반영
			dm.showHUD(current_stage, score, lines);
			dm.showCells(bm.getCellList());
			break;
		}

		default:
			am.checkEvent(e, ctx);
			break;
		}
	}
}

void GameManager::init() {
	bm.resetBlocks();
	sm.setLine(0);
	dm.resetab_xy();
	current_stage = 0;
	sm.addNewStage(Stage(40, 20, 20));
	sm.addNewStage(Stage(38, 18, 20));
	sm.addNewStage(Stage(35, 18, 20));
	sm.addNewStage(Stage(30, 17, 20));
	sm.addNewStage(Stage(25, 16, 20));
	sm.addNewStage(Stage(20, 14, 20));
	sm.addNewStage(Stage(15, 14, 20));
	sm.addNewStage(Stage(10, 13, 20));
	sm.addNewStage(Stage(6, 12, 20));
	sm.addNewStage(Stage(4, 11, 99999));
}
