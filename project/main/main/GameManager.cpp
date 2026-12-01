#include "GameManager.h"
#include "Block.h"
#include "StageArt.h"
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

GameManager::GameManager() :
	score(0), lines(0), bm(), dm(), im(), sm(), am(), thief(),
	ctx(score, lines, sm.getCurrentStageRef(), bm, sm) {
	setupAugmentCallbacks();
}

/*
절도와 충전재에서 공통으로 사용할 연출 호출 순서.
재생이 끝날 때까지 게임 루프가 대기하고, 그동안 들어온 키는 재생 직후 버린다.

void GameManager::playAnimation(const Animation& animation) {
	dm.playAnimation(animation);
	im.clearPendingInput();
}
*/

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
			score += cleared * (100 + (sm.getCurrentStage() * 10) + (rand() % 10));
			ctx.dirtyVoidColumns.fill(true);

			updateStageProgress();

			dm.showHUD(sm.getCurrentStage() + 1, score, lines, sm.getCurrentStageData().getClearLines());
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

void GameManager::updateStageProgress() {
	while (!gameCleared) {
		const bool finalStageCleared = sm.checkGameCleared(lines);
		if (!sm.checkStageCleared(lines)) {
			return;
		}
		gameCleared = finalStageCleared;
		bm.getSevenBag().setReinforceRate(sm.getCurrentStageData().getReinforceRate());
		am.checkEvent(Events::ON_STAGE_CLEAR, ctx);
	}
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
		gameOver = false;
		gameCleared = false;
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

		sm.setCurrentStage(dm.showKeys(4) - 1);
		bm.getSevenBag().setReinforceRate(sm.getCurrentStageData().getReinforceRate());
		dm.showLayout();
		dm.showHUD(sm.getCurrentStage() + 1, score, lines, sm.getCurrentStageData().getClearLines());

		int tick = 0;

		if (bm.isGameOver()) {
			return;
		}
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
			if (!am.getPendingOffers().empty()) {
				handleAugmentSelection(input, currentBlock);
			}
			else if (!bm.isPaused()) {
				updateBoard(input, currentBlock, tick);
			}
			if (gameCleared) {
				dm.showHUD(sm.getCurrentStage() + 1, score, lines, sm.getCurrentStageData().getClearLines());
				dm.showCells(bm.getCellList());
				return;
			}
			if (gameOver) {
				return;
			}
			Sleep(30);
		}
	}
}

void GameManager::handleAugmentSelection(Inputs input, Block& currentBlock) {
	const auto& offers = am.getPendingOffers();
	if (input == Inputs::ROTATE && selectedAugmentIndex > 0) {
		--selectedAugmentIndex;
	}
	else if (input == Inputs::DOWN && selectedAugmentIndex + 1 < offers.size()) {
		++selectedAugmentIndex;
	}
	else if (input == Inputs::DROP && am.selectOffer(selectedAugmentIndex, ctx)) {
		dm.clearAugmentPrompt();
		dm.showLayout();
		if (gameCleared) {
			return;
		}
		dm.showHUD(sm.getCurrentStage() + 1, score, lines, sm.getCurrentStageData().getClearLines());
		dm.showHold(bm.getHeldBlock());
		dm.showNext(bm.getNextBlock());
		bm.calculateGhostBlock(currentBlock);
		dm.showCells(bm.getCellList());
		dm.showGhost(bm.getGhostBlock());
		dm.showBlock(currentBlock);
		bm.Resume();
		return;
	}
	else {
		return;
	}
	dm.showAugmentPanel(offers, selectedAugmentIndex);
}

void GameManager::updateBoard(Inputs input, Block& currentBlock, int& tick) {
	// 재개 시 이전 이벤트를 먼저 마무리한다.
	if (!eventQueue.empty()) {
		processEvents(currentBlock);
		if (gameOver || gameCleared || bm.isPaused()) {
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
			if (gameCleared) {
				return;
			}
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
			dm.showHUD(sm.getCurrentStage() + 1, score, lines, sm.getCurrentStageData().getClearLines());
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
	while (!eventQueue.empty() && !bm.isPaused() && !gameCleared) {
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
			if (gameCleared) {
				return;
			}

			// 1. 먼저 꽉 찬 줄이 있는지 검사하고 삭제
			int cleared = bm.clearFullLines();
			if (cleared > 0) {
				lines += cleared;
				score += cleared * (100 + (sm.getCurrentStage() * 10) + (rand() % 10));
				ctx.dirtyVoidColumns.fill(true);
				ctx.event.clearedLines = cleared;
				ctx.event.isFromFiller = false;
				dispatchDestroyedBlocks();
				am.checkEvent(Events::ON_CLEAR_LINE, ctx);
				updateStageProgress();
				if (gameCleared) {
					return;
				}
			}

			// 훔치려는 블럭이 있는 경우 블럭을 훔침
			if (thief.hasPendingTarget()) {
				const int stolenBlockId = thief.stealTargetBlock(bm);
				if (stolenBlockId != 0) {
					placedBlockTypes.erase(stolenBlockId);
					ctx.dirtyVoidColumns.fill(true);
				}
			}
			// 훔치려는 블럭이 없는 경우 무작위로 블럭을 훔칠지를 결정
			else {
				float thiefRate = sm.getCurrentStageData().getThiefRate();
				thief.tryTargetBlock(thiefRate, bm); // 임시 출현 확률
			}

			// 2. 새 블록 생성 및 화면 갱신
			if (bm.isGameOver()) {
				gameOver = true;
				return;
			}
			currentBlock = bm.make_new_block();
			consumeCoolingForNewPiece();
			bm.appendBlock(currentBlock);
			dm.showNext(bm.getNextBlock());
			bm.calculateGhostBlock(currentBlock);
			dm.showCells(bm.getCellList());
			dm.showGhost(bm.getGhostBlock());
			dm.showBlock(currentBlock);

			if (cleared > 0) {
				dm.showHUD(sm.getCurrentStage() + 1, score, lines, sm.getCurrentStageData().getClearLines());
				if (lines >= am.getNextOfferLine()) {
					const auto& offers = am.rollOffersForStage(sm.getCurrentStageData().getGimmicks());
					if (!offers.empty()) {
						selectedAugmentIndex = 0;
						bm.Pause();
						dm.showAugmentPanel(offers, selectedAugmentIndex);
					}
				}
			}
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
	sm.setCurrentStage(0);
	int step = 10;
	sm.addNewStage(Stage("마을", StageArt[0], StageGimmickSet::village(), 1, 1 * step));
	sm.addNewStage(Stage("광장", StageArt[1], StageGimmickSet::plaza(), 2, 2 * step, 0.05f));
	sm.addNewStage(Stage("시계탑", StageArt[2], StageGimmickSet::clocktower(), 3, 3 * step, 0.10f, 0.10f));
	sm.addNewStage(Stage("궁전", StageArt[3], StageGimmickSet::palace(), 4, 4 * step, 0.15f, 0.20f));
}
