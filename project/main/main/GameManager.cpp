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
	score(0), lines(0), bm(), dm(), im(), sm(), em(), am(em), thief(),
	ctx(score, lines, sm.getCurrentStageRef(), bm, sm) {
	
	subscribeInputEvents();
	subscribeTurnEvents();
	subscribeAugmentEvents();
	setupAugmentCallbacks();
}

void GameManager::subscribeInputEvents() {
	em.Subscribe(Events::START_ROUND, [this]() { handleStartRound(); });
	em.Subscribe(Events::FRAME_INPUT, [this](const GameEventData& data) { handleFrameInput(data.input); });
	em.Subscribe(Events::SOFT_DROP, [this]() { handleSoftDrop(); });
	em.Subscribe(Events::MOVE_REQUESTED, [this](const GameEventData& data) { handleMoveRequested(data); });
	em.Subscribe(Events::STEP_DOWN_REQUESTED, [this]() { handleStepDownRequested(); });
	em.Subscribe(Events::ROTATE_REQUESTED, [this]() { handleRotateRequested(); });
	em.Subscribe(Events::HARD_DROP_REQUESTED, [this]() { handleHardDropRequested(); });
	em.Subscribe(Events::HOLD_REQUESTED, [this]() { handleHoldRequested(); });
	em.Subscribe(Events::ON_MOVE_BLOCK, [this]() { handleBlockMoved(); });
	em.Subscribe(Events::ON_ROTATE_BLOCK, [this]() { handleBlockRotated(); });
	em.Subscribe(Events::ON_HARD_DROP, [this](const GameEventData& data) { handleHardDrop(data); });
	em.Subscribe(Events::ON_HOLD, [this](const GameEventData& data) { handleHoldSucceeded(data); });
	em.Subscribe(Events::FINISH_HOLD, [this](const GameEventData& data) { handleFinishHold(data); });
}

void GameManager::subscribeTurnEvents() {
	em.Subscribe(Events::ON_PLACE, [this](const GameEventData& data) { handleBlockPlaced(data); });
	em.Subscribe(Events::CHECK_FULL_LINES, [this](const GameEventData& data) { handleLineCheck(data); });
	em.Subscribe(Events::CHECK_STAGE_PROGRESS, [this](const GameEventData& data) { handleStageProgressCheck(data); });
	em.Subscribe(Events::RESOLVE_THIEF, [this]() { handleResolveThief(); });
	em.Subscribe(Events::ON_BLOCK_STOLEN, [this](const GameEventData& data) { handleBlockStolen(data); });
	em.Subscribe(Events::ON_CELL_CRUSHED, [this](const GameEventData& data) { handleSlamCellDestroyed(data); });
	em.Subscribe(Events::ON_THIEF_WARNING, []() { handleThiefWarning(); });
	em.Subscribe(Events::SPAWN_REQUESTED, [this]() { handleSpawnRequested(); });
	em.Subscribe(Events::ON_CREATE_BLOCK, [this]() { handleBlockCreated(); });
	em.Subscribe(Events::REFRESH_HUD_AND_BOARD, [this]() { handleRefreshHUDAndBoard(); });
	em.Subscribe(Events::CHECK_AUGMENT_OFFER, [this]() { handleAugmentOfferCheck(); });
	em.Subscribe(Events::GAME_CLEAR, [this]() { handleGameClear(); });
	em.Subscribe(Events::GAME_DEFEAT, [this]() { handleGameDefeat(); });
}

void GameManager::subscribeAugmentEvents() {
	em.Subscribe(Events::APPLY_AUGMENT, [this](const GameEventData& data) { handleApplyAugment(data); });
	em.Subscribe(Events::AUGMENT_SELECTION_INPUT, [this](const GameEventData& data) { handleAugmentSelection(data.input); });
	em.Subscribe(Events::FINISH_SELECTION, [this]() { handleFinishSelection(); });
}

void GameManager::setupAugmentCallbacks() {
	ctx.onFillerCellPlaced = [this](int, int, const CellPtr&) { handleFillerCellPlaced(); };
	ctx.onFillerLineClearDelay = []() { handleFillerLineClearDelay(); };
	ctx.requestFillerLineCheck = [this]() { handleFillerLineCheckRequested(); };
}

void GameManager::consumeFallSpeedForNewPiece() {
	currentPieceFallSpeedMultiplier = ctx.consumeTemporaryFallSpeed();
}

void GameManager::dispatchDestroyedBlocks(const GameEventData& clear) {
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

	for (auto it = placedBlockTypes.begin(); it != placedBlockTypes.end(); ) {
		if (survivingIds.find(it->first) != survivingIds.end()) {
			++it;
			continue;
		}
		GameEventData data;
		data.blockId = it->first;
		data.blockType = it->second;
		data.destroyedByLineClear = true;
		data.turnId = clear.turnId;
		data.isFromFiller = clear.isFromFiller;
		em.Publish(Events::ON_BLOCK_DESTROYED, data);
		it = placedBlockTypes.erase(it);
	}
}

bool GameManager::addDebugAugment(Augment aug) {
	const auto added = am.storeAugment(move(aug), ctx);
	if (!added) return false;
	GameEventData data(ctx.event);
	acquisitionEffectApplied = false;
	data.augmentIndex = *added;
	data.turnId = turnId;
	em.Publish(Events::ON_ACQUIRE, data);
	handleEvents();
	return acquisitionEffectApplied;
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

	running = true;
	em.Publish(Events::START_ROUND);
	handleEvents();
	while (Update()) {
		LateUpdate();
		Sleep(frameInterval);
	}
	cleanupGame();
}

void GameManager::restartGame() {
	cleanupGame();
	em.Publish(Events::START_ROUND);
}

void GameManager::cleanupGame() {
	Sound::instance().resetRound();
	em.ClearPendingEvents();
	am.clearAug();
	ctx.resetAugmentState();
	thief = Thief{};
}

#pragma region Update
bool GameManager::Update() {
	im.processInput(im.checkInput(), em);
	handleEvents();
	if (running) updateSceneArt();
	return running;
}

void GameManager::updateSceneArt() {
	if (gameOver || gameCleared) {
		if (!endingShown) {
			artTick = 0;
			artFrame = 0;
			dm.showEndingScreen(gameCleared, score, lines, artFrame, true);
			endingShown = true;
		}
		else if (++artTick >= 4) {
			artTick = 0;
			dm.showEndingScreen(gameCleared, score, lines, ++artFrame, false);
		}
		return;
	}
	if (!bm.isPaused() && ++artTick >= 8) {
		artTick = 0;
		dm.updateStageArt(sm.getCurrentStage() + 1, ++artFrame, getRevealedArtRows());
	}
}

void GameManager::LateUpdate() {
	const auto state = gameCleared ? RoundSound::Victory
		: gameOver ? RoundSound::Defeat : RoundSound::Playing;
	Sound::instance().updateRound(sm.getCurrentStage(), state);
}

#pragma endregion

int GameManager::getRevealedArtRows() {
	const int idx = sm.getCurrentStage();
	if (idx == 4) return Util::MAXBOARDROW; // 무한 스테이지는 완성된 궁전을 표시한다.

	const int prevTarget = (idx > 0) ? sm.getStageData(idx - 1).getClearLines() : 0;
	const int currTarget = sm.getCurrentStageData().getClearLines();
	const int stageLines = (std::max)(0, lines - prevTarget);
	const int stageGoal = (std::max)(1, currTarget - prevTarget);
	return std::clamp((stageLines * Util::MAXBOARDROW) / stageGoal, 0, Util::MAXBOARDROW);
}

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

void GameManager::handleEvents() {
	while (em.DispatchNext()) {
		// 자식 이벤트와 그 뒤의 턴 마무리까지 같은 프레임에서 처리한다.
	}
}

void GameManager::resolveThief() {
	GameEventData data;
	data.turnId = turnId;
	if (thief.hasPendingTarget()) {
		TheftCancellation cancellation;
		data.blockId = thief.stealTargetBlock(bm, &cancellation);
		if (data.blockId != 0) {
			em.Publish(Events::ON_BLOCK_STOLEN, data);
		}
		else if (cancellation.blockId != 0) {
			data.blockId = cancellation.blockId;
			data.thiefWarningId = cancellation.warningId;
			data.cancelledByLineClear = true;
			em.Publish(Events::ON_THIEF_CANCELLED, data);
		}
		return;
	}
	const float thiefRate = sm.getCurrentStageData().getThiefRate() * ctx.thiefRateMultiplier;
	data.blockId = thief.tryTargetBlock(thiefRate, bm, ctx.canStealGiantBlocks);
	if (data.blockId != 0) em.Publish(Events::ON_THIEF_WARNING, data);
}

#pragma region 게임 시작 설정
void GameManager::init() {
	bm.resetBlocks();
	sm.setLine(0);
	dm.resetab_xy();
	sm.setCurrentStage(0);
	int step = 20;
	sm.addNewStage(Stage("마을", StageArt[0], StageGimmickSet::village(), 1, 1 * step));
	sm.addNewStage(Stage("광장", StageArt[1], StageGimmickSet::plaza(), 2, 2 * step, 0.1f));
	sm.addNewStage(Stage("시계탑", StageArt[2], StageGimmickSet::clocktower(), 3, 3 * step, 0.15f, 0.10f));
	sm.addNewStage(Stage("궁전", StageArt[3], StageGimmickSet::palace(), 4, 4 * step, 0.2f, 0.20f));
	sm.addNewStage(Stage("궁전", StageArt[3], StageGimmickSet::palace(), 5, 999999, 0.3f, 0.3f));
}
#pragma endregion
