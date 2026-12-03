#include "GameManager.h"
#include "Block.h"
#include "Sound.h"
#include "StageArt.h"
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

GameManager::GameManager() :
	score(0), lines(0), bm(), dm(), im(), sm(), em(), am(), thief(),
	ctx(score, lines, sm.getCurrentStageRef(), bm, sm) {
	
	// 이벤트 구독 (함수 객체 이용)
	em.Subscribe(Events::ON_MOVE_BLOCK, [this]() { handleBlockMoved(); });
	em.Subscribe(Events::ON_ROTATE_BLOCK, [this]() {
		Sound::instance().play(SoundCue::Rotate);
		handleBlockMoved();
	});
	em.Subscribe(Events::ON_PLACE, [this]() { handleBlockPlaced(SoundCue::Lock); });
	em.Subscribe(Events::ON_HARD_DROP, [this]() { handleBlockPlaced(SoundCue::Drop); });

	setupAugmentCallbacks();
}

int GameManager::getRevealedArtRows() {
	const int idx = sm.getCurrentStage();
	const int prevTarget = (idx > 0) ? sm.getStageData(idx - 1).getClearLines() : 0;
	const int currTarget = sm.getCurrentStageData().getClearLines();
	const int stageLines = (std::max)(0, lines - prevTarget);
	const int stageGoal = (std::max)(1, currTarget - prevTarget);
	return std::clamp((stageLines * Util::MAXBOARDROW) / stageGoal, 0, Util::MAXBOARDROW);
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
		bool downgradedReinforced = false;
		const int cleared = bm.clearFullLines(&downgradedReinforced);
		if (cleared > 0) {
			Sound::instance().playLineClear(cleared, downgradedReinforced);
			lines += cleared;
			score += cleared * (100 + (sm.getCurrentStage() * 10) + (rand() % 10));
			ctx.dirtyVoidColumns.fill(true);

			updateStageProgress();

			if (!gameCleared) {
				dm.updateStageArt(sm.getCurrentStage() + 1, starFrame, getRevealedArtRows());
				showHUDAndBoard();
			}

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
		const int prevStage = sm.getCurrentStage();
		const bool finalStageCleared = sm.checkGameCleared(lines);
		if (!sm.checkStageCleared(lines)) {
			return;
		}
		gameCleared = finalStageCleared;
		const Stage stage = sm.getCurrentStageData();
		bm.getSevenBag().setReinforceRate(stage.getReinforceRate());
		bm.getSevenBag().setGiantEnabled(stage.getGimmicks().has(StageGimmick::GIANT_BLOCK));
		am.checkEvent(Events::ON_STAGE_CLEAR, ctx);

		// 1~4 스테이지 클리어 연출:
		// 잠시 Pause -> 완성된 건물 뒤에 회전하는 원형 노란 후광 -> Enter 후 다음 스테이지(또는 엔딩)
		bm.Pause();
		showHUD();
		dm.showStageClearHalo(prevStage + 1, finalStageCleared);
		if (!finalStageCleared) {
			dm.updateStageArt(sm.getCurrentStage() + 1, starFrame, getRevealedArtRows());
			bm.Resume();
		}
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
	Sound::instance().play(SoundCue::Start);
	dm.showLogo();
	dm.showOpeningCutScene();

	gameOver = !prepareGame();

	int tick = 0;
	while (Update(tick)) {
		LateUpdate();
		Sleep(frameInterval);
	}
	cleanupGame();
}

bool GameManager::prepareGame() {
	gameOver = false;
	gameCleared = false;
	endingShown = false;
	starTick = 0;
	starFrame = 0;
	endingTick = 0;
	endingFrame = 0;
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

	sm.setCurrentStage(dm.showKeys(4) - 1);
	const Stage stage = sm.getCurrentStageData();
	bm.getSevenBag().setReinforceRate(stage.getReinforceRate());
	bm.getSevenBag().setGiantEnabled(stage.getGimmicks().has(StageGimmick::GIANT_BLOCK));
	dm.showLayout(sm.getCurrentStage() + 1, 0);
	showHUD();
	Sound::instance().beginRound();

	if (bm.isGameOver()) {
		return false;
	}
	bm.makeNewBlock();
	consumeCoolingForNewPiece();
	bm.appendBlock(bm.getCurrentBlock());
	showNextAndBoard();
	return true;
}

void GameManager::restartGame() {
	cleanupGame();
	system("cls");
	gameOver = !prepareGame();
}

void GameManager::cleanupGame() {
	Sound::instance().resetRound();
	em.ClearPendingEvents();
	am.clearAug();
	ctx.resetAugmentState();
	thief = Thief{};
}

#pragma region Update
bool GameManager::Update(int& tick) {
	// 한 프레임 단위
	Inputs input = im.checkInput();
	if (input == Inputs::QUIT) {
		return false;
	}
	if (input == Inputs::TOGGLE_MUSIC) {
		Sound::instance().toggleMusic();
		input = Inputs::NONE;
	}
	if (gameOver || gameCleared) {
		if (!endingShown) {
			endingShown = true;
			endingTick = 0;
			endingFrame = 0;
			dm.showEndingScreen(gameCleared, score, lines, endingFrame, true);
		}
		else if (++endingTick >= 4) {
			endingTick = 0;
			++endingFrame;
			dm.showEndingScreen(gameCleared, score, lines, endingFrame, false);
		}

		if (input == Inputs::RESTART) {
			restartGame();
			tick = 0;
		}
		return true;
	}
	if (!am.getPendingOffers().empty()) {
		handleAugmentSelection(input);
	}
	else if (!bm.isPaused()) {
		updateBoard(input, tick);
		if (!gameOver && !gameCleared && !bm.isPaused() && am.getPendingOffers().empty()) {
			if (++starTick >= 8) {
				starTick = 0;
				++starFrame;
				dm.updateStageArt(sm.getCurrentStage() + 1, starFrame, getRevealedArtRows());
			}
		}
	}
	return true;
}

void GameManager::LateUpdate() {
	const auto state = gameCleared ? RoundSound::Victory
		: gameOver ? RoundSound::Defeat : RoundSound::Playing;
	Sound::instance().updateRound(sm.getCurrentStage(), state);
}

#pragma endregion

#pragma region updateBoard
void GameManager::updateBoard(Inputs input, int& tick) {
	// 재개 시 이전 이벤트를 먼저 마무리한다.
	if (em.HasPendingEvents()) {
		handleEvents();
		if (gameOver || gameCleared || bm.isPaused()) {
			return;
		}
	}

	im.processInput(input, bm, em);
	if (input == Inputs::DOWN) {
		tick = 0;
	}
	if (input == Inputs::HOLD) {
		Block& currentBlock = bm.getCurrentBlock();
		const BlockType heldShape = currentBlock.getType();
		const int heldBlockId = currentBlock.getBlockid();
		const bool firstHold = bm.getHeldBlock().getBlockid() == 0;
		if (bm.holdBlock()) {
			Sound::instance().play(SoundCue::Hold);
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

			showBoardWithCurrentBlock();

			dm.showHold(bm.getHeldBlock());
			dm.showNext(bm.getNextBlock());
			dm.showCells(bm.getCellList());
			showHUD();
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
			if (bm.moveDown()) {
				em.Publish(Events::ON_MOVE_BLOCK);
			}
			else {
				em.Publish(Events::ON_PLACE);
			}
		}
	}

	handleEvents();
}
#pragma endregion

#pragma region Augment
void GameManager::handleAugmentSelection(Inputs input) {
	const auto& offers = am.getPendingOffers();
	if (input == Inputs::ROTATE && selectedAugmentIndex > 0) {
		--selectedAugmentIndex;
	}
	else if (input == Inputs::DOWN && selectedAugmentIndex + 1 < offers.size()) {
		++selectedAugmentIndex;
	}
	else if (input == Inputs::DROP && am.selectOffer(selectedAugmentIndex, ctx)) {
		Sound::instance().play(SoundCue::Choose);
		dm.clearAugmentPrompt();
		dm.showLayout(sm.getCurrentStage() + 1, getRevealedArtRows());
		if (gameCleared) {
			return;
		}
		showHUD();
		dm.showHold(bm.getHeldBlock());
		showNextAndBoard();
		bm.Resume();
		return;
	}
	else {
		return;
	}
	Sound::instance().play(SoundCue::Select);
	dm.showAugmentPanel(offers, selectedAugmentIndex);
}
#pragma endregion

void GameManager::showHUD() {
	dm.showHUD(sm.getCurrentStage() + 1, score, lines, sm.getCurrentStageData().getClearLines());
}

void GameManager::showHUDAndBoard() {
	showHUD();
	dm.showCells(bm.getCellList());
}

void GameManager::showBoardWithCurrentBlock() {
	bm.calculateGhostBlock();
	dm.showCells(bm.getCellList());
	dm.showGhost(bm.getGhostBlock());
	dm.showBlock(bm.getCurrentBlock());
}

void GameManager::showNextAndBoard() {
	dm.showNext(bm.getNextBlock());
	showBoardWithCurrentBlock();
}

#pragma region 이벤트 핸들링
// queue에 있는 이벤트들 순차 핸들링
void GameManager::handleEvents() {
    while (!bm.isPaused() && !gameCleared && !gameOver && em.DispatchNext()) {
		// 루프 내가 비어있는 것이 맞음!
	}
}

void GameManager::handleBlockMoved() {
	showBoardWithCurrentBlock();
}


void GameManager::handleBlockPlaced(SoundCue contact) {
	auto& sound = Sound::instance();
	const BlockType placedType = bm.getCurrentBlock().getType();
	const bool giant = placedType == BlockType::GIANT1 || placedType == BlockType::GIANT2 ||
		placedType == BlockType::GIANT3;
	sound.play(giant ? SoundCue::Heavy : contact);
	turnId++;
	placedBlockTypes[bm.getCurrentBlock().getBlockid()] = placedType;
	ctx.dirtyVoidColumns.fill(true);

	// 0. 블록 고정 직후 증강 처리 (줄 제거 검사 전)
	ctx.event = AugmentEventData{};
	ctx.event.blockType = bm.getCurrentBlock().getType();
	ctx.event.blockId = bm.getCurrentBlock().getBlockid();
	ctx.event.turnId = turnId;
	am.checkEvent(Events::ON_PLACE, ctx);
	if (gameCleared) {
		return;
	}

	// 1. 먼저 꽉 찬 줄이 있는지 검사하고 삭제
	bool downgradedReinforced = false;
	const int cleared = bm.clearFullLines(&downgradedReinforced);
	if (cleared > 0) {
		sound.playLineClear(cleared, downgradedReinforced);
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
		dm.updateStageArt(sm.getCurrentStage() + 1, starFrame, getRevealedArtRows());
	}

	// 훔치려는 블럭이 있는 경우 블럭을 훔침
	if (thief.hasPendingTarget()) {
		const int stolenBlockId = thief.stealTargetBlock(bm);
		if (stolenBlockId != 0) {
			sound.play(SoundCue::Thief);
			placedBlockTypes.erase(stolenBlockId);
			ctx.dirtyVoidColumns.fill(true);
		}
	}
	// 훔치려는 블럭이 없는 경우 무작위로 블럭을 훔칠지를 결정
	else {
		float thiefRate = sm.getCurrentStageData().getThiefRate();
		if (thief.tryTargetBlock(thiefRate, bm) != 0) {
			sound.play(SoundCue::ThiefWarn);
		}
	}

	// 2. 새 블록 생성 및 화면 갱신
	if (bm.isGameOver()) {
		gameOver = true;
		return;
	}
	bm.makeNewBlock();
	consumeCoolingForNewPiece();
	bm.appendBlock(bm.getCurrentBlock());
	showNextAndBoard();

	if (cleared > 0) {
		showHUD();
		if (lines >= am.getNextOfferLine()) {
			const auto& offers = am.rollOffersForStage(sm.getCurrentStageData().getGimmicks());
			if (!offers.empty()) {
				sound.play(SoundCue::Offer);
				selectedAugmentIndex = 0;
				bm.Pause();
				dm.showAugmentPanel(offers, selectedAugmentIndex);
			}
		}
	}
}
#pragma endregion

#pragma region 게임 시작 설정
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
#pragma endregion
