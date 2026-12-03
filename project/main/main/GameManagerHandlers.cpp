#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "GameManager.h"
#include "Sound.h"

using std::rand;

GameEventData blockEventData(const Block& block, int turnId) {
	GameEventData data;
	data.blockId = block.getBlockid();
	data.blockType = block.getType();
	data.isGiant = block.isGiant();
	data.turnId = turnId;
	return data;
}

void GameManager::handleStartRound() {
	gameOver = false;
	gameCleared = false;
	endingShown = false;
	artTick = 0;
	artFrame = 0;
	bm.Resume();
	bm.resetBlocks();
	score = 0;
	lines = 0;
	turnId = 0;
	tick = 0;
	currentPieceFallSpeedMultiplier = 1.0f;
	heldPieceFallSpeedMultiplier = 1.0f;
	placedBlockTypes.clear();
	linesClearedSinceSpawn = false;
	ctx.dirtyVoidColumns.fill(true);
	ctx.event = AugmentEventData{};

	sm.setCurrentStage(dm.showKeys(5) - 1);
	const Stage stage = sm.getCurrentStageData();
	bm.getSevenBag().setReinforceRate(stage.getReinforceRate());
	bm.getSevenBag().setGiantEnabled(stage.getGimmicks().has(StageGimmick::GIANT_BLOCK));
	dm.showLayout(sm.getCurrentStage() + 1, artFrame, getRevealedArtRows());
	showHUD();
	Sound::instance().beginRound();

	em.Publish(Events::SPAWN_REQUESTED);
}

void GameManager::handleFrameInput(Inputs input) {
	if (input == Inputs::QUIT) {
		running = false;
		em.ClearPendingEvents();
		return;
	}
	if (input == Inputs::TOGGLE_MUSIC) {
		Sound::instance().toggleMusic();
		input = Inputs::NONE;
	}
	if (gameOver || gameCleared) {
		if (input == Inputs::RESTART) restartGame();
		return;
	}

	GameEventData data;
	data.input = input;
	if (!am.getPendingOffers().empty()) {
		em.Publish(Events::AUGMENT_SELECTION_INPUT, data);
		return;
	}
	if (bm.isPaused()) return;

	switch (input) {
	case Inputs::LEFT:
	case Inputs::RIGHT:
		em.Publish(Events::MOVE_REQUESTED, data);
		break;
	case Inputs::DOWN:
		tick = 0;
		em.Publish(Events::STEP_DOWN_REQUESTED);
		break;
	case Inputs::ROTATE:
		em.Publish(Events::ROTATE_REQUESTED);
		break;
	case Inputs::DROP:
		em.Publish(Events::HARD_DROP_REQUESTED);
		return;
	case Inputs::HOLD:
		em.Publish(Events::HOLD_REQUESTED);
		break;
	case Inputs::SKIP:
		advanceStage(data);
		break;
	default:
		break;
	}
	em.Publish(Events::SOFT_DROP);
}

void GameManager::handleSoftDrop() {
	if (bm.isPaused()) return;
	const float slamMultiplier = bm.isSlamEnabled() ? 1.2f : 1.0f;
	const float speedMultiplier = ctx.coolantMultiplier * currentPieceFallSpeedMultiplier * slamMultiplier;
	const int fallInterval = (std::max)(1, static_cast<int>(std::lround(20.0f / speedMultiplier)));
	if (++tick >= fallInterval) {
		tick = 0;
		em.Publish(Events::STEP_DOWN_REQUESTED);
	}
}

void GameManager::handleMoveRequested(const GameEventData& data) {
	const bool moved = data.input == Inputs::LEFT ? bm.moveLeft() : bm.moveRight();
	if (moved) em.Publish(Events::ON_MOVE_BLOCK, blockEventData(bm.getCurrentBlock(), turnId));
}

void GameManager::handleStepDownRequested() {
	vector<SlamCrush> crushes;
	const bool moved = bm.moveDown(&crushes);
	publishSlamCrushes(crushes);
	if (moved && crushes.empty()) {
		em.Publish(Events::ON_MOVE_BLOCK, blockEventData(bm.getCurrentBlock(), turnId));
	}
	else {
		publishBlockPlacement(blockEventData(bm.getCurrentBlock(), turnId + 1));
	}
}

void GameManager::handleRotateRequested() {
	if (bm.rotateBlock()) {
		em.Publish(Events::ON_ROTATE_BLOCK, blockEventData(bm.getCurrentBlock(), turnId));
	}
}

void GameManager::handleHardDropRequested() {
	vector<SlamCrush> crushes;
	if (bm.dropBlock(&crushes)) {
		publishSlamCrushes(crushes);
		auto data = blockEventData(bm.getCurrentBlock(), turnId + 1);
		data.hardDrop = true;
		em.Publish(Events::ON_HARD_DROP, data);
	}
}

void GameManager::handleHoldRequested() {
	auto data = blockEventData(bm.getCurrentBlock(), turnId);
	data.firstHold = bm.getHeldBlock().getBlockid() == 0;
	if (bm.holdBlock()) {
		em.Publish(Events::ON_HOLD, data);
		em.Publish(Events::FINISH_HOLD, data);
	}
}

void GameManager::handleBlockMoved() {
	showBoardWithCurrentBlock();
}

void GameManager::handleBlockRotated() {
	Sound::instance().play(SoundCue::Rotate);
	showBoardWithCurrentBlock();
}

void GameManager::handleHardDrop(const GameEventData& data) {
	publishBlockPlacement(data);
}

void GameManager::publishSlamCrushes(const vector<SlamCrush>& crushes) {
	for (const auto& crush : crushes) {
		GameEventData data;
		data.blockId = crush.blockId;
		data.crushedColumn = crush.column;
		data.turnId = turnId;
		em.Publish(Events::ON_CELL_CRUSHED, data);
	}
}

void GameManager::publishBlockPlacement(const GameEventData& data) {
	if (bm.isCurrentBlockAboveBoard()) {
		bm.removeBlock(bm.getCurrentBlock());
		em.Publish(Events::GAME_DEFEAT);
		return;
	}
	em.Publish(Events::ON_PLACE, data);
	em.Publish(Events::CHECK_FULL_LINES, data);
}

void GameManager::handleHoldSucceeded(const GameEventData& data) {
	tick = 0;
	Sound::instance().play(SoundCue::Hold);
	bm.removeBlock(bm.getCurrentBlock());
	ctx.dirtyVoidColumns.fill(true);
}

void GameManager::handleFinishHold(const GameEventData& data) {
	bm.appendBlock(bm.getCurrentBlock());
	ctx.dirtyVoidColumns.fill(true);
	if (data.firstHold) {
		heldPieceFallSpeedMultiplier = currentPieceFallSpeedMultiplier;
		consumeFallSpeedForNewPiece();
	}
	else {
		std::swap(currentPieceFallSpeedMultiplier, heldPieceFallSpeedMultiplier);
	}
	dm.showHold(bm.getHeldBlock());
	showNextAndBoard();
	showHUD();
}

void GameManager::handleBlockPlaced(const GameEventData& data) {
	turnId = data.turnId;
	placedBlockTypes[data.blockId] = data.blockType;
	ctx.dirtyVoidColumns.fill(true);
	const SoundCue contact = data.hardDrop ? SoundCue::Drop : SoundCue::Lock;
	Sound::instance().play(data.isGiant ? SoundCue::Heavy : contact);
}

void GameManager::handleLineCheck(GameEventData data) {
	const auto result = bm.clearFullLinesWithResult([&](int clearedLines) {
		if (data.isFromFiller && ctx.onFillerLineClearDelay) ctx.onFillerLineClearDelay();
		if (bm.isSlamEnabled()) {
			dm.showCells(bm.getCellList());
			Sleep(250 * clearedLines);
		}
	});
	data.clearedLines = result.lines;
	data.downgradedReinforcedCount = result.downgradedReinforcedCount;
	if (data.clearedLines > 0) {
		if (result.removedThiefTargetCell) thief.noteTargetCellCleared();
		Sound::instance().playLineClear(data.clearedLines, data.downgradedReinforcedCount > 0);
		lines += data.clearedLines;
		linesClearedSinceSpawn = true;
		score += data.clearedLines * (100 + sm.getCurrentStage() * 10 + rand() % 10);
		ctx.dirtyVoidColumns.fill(true);
		dispatchDestroyedBlocks(data);
		em.Publish(Events::ON_CLEAR_LINE, data);
		em.Publish(Events::CHECK_STAGE_PROGRESS, data);
		if (data.isFromFiller) em.Publish(Events::REFRESH_HUD_AND_BOARD);
	}
	// 충전재 연쇄는 자신을 발동시킨 효과로 복귀한다. 고정 턴만 다음 블록으로 진행한다.
	if (!data.isFromFiller) em.Publish(Events::RESOLVE_THIEF);
}

void GameManager::handleStageProgressCheck(const GameEventData& data) {
	if (gameCleared) return;
	if (!sm.checkStageCleared(lines)) {
		dm.updateStageArt(sm.getCurrentStage() + 1, artFrame, getRevealedArtRows());
		return;
	}

	advanceStage(data);
	if (!gameCleared) em.Publish(Events::CHECK_STAGE_PROGRESS, data);
}

void GameManager::handleResolveThief() {
	resolveThief();
	em.Publish(Events::SPAWN_REQUESTED);
}

void GameManager::handleBlockStolen(const GameEventData& data) {
	placedBlockTypes.erase(data.blockId);
	ctx.dirtyVoidColumns.fill(true);
	Sound::instance().play(SoundCue::Thief);
}

void GameManager::handleSlamCellDestroyed(const GameEventData& data) {
	ctx.dirtyVoidColumns[data.crushedColumn] = true;
	if (placedBlockTypes.find(data.blockId) == placedBlockTypes.end()) return;

	for (const auto& row : bm.getCellList()) {
		if (std::any_of(row.begin(), row.end(), [&](const CellPtr& cell) {
			return cell != nullptr && cell->getBlockId() == data.blockId;
		})) {
			return;
		}
	}
	placedBlockTypes.erase(data.blockId);
}

void GameManager::handleThiefWarning() {
	Sound::instance().play(SoundCue::ThiefWarn);
}

void GameManager::handleSpawnRequested() {
	if (bm.isGameOver()) {
		em.Publish(Events::GAME_DEFEAT);
		return;
	}
	bm.makeNewBlock();
	em.Publish(Events::ON_CREATE_BLOCK, blockEventData(bm.getCurrentBlock(), turnId));
}

void GameManager::handleBlockCreated() {
	consumeFallSpeedForNewPiece();
	bm.appendBlock(bm.getCurrentBlock());
	showNextAndBoard();
	if (std::exchange(linesClearedSinceSpawn, false)) {
		showHUD();
		em.Publish(Events::CHECK_AUGMENT_OFFER);
	}
}

void GameManager::handleRefreshHUDAndBoard() {
	showHUDAndBoard();
}

void GameManager::handleAugmentOfferCheck() {
	if (lines < am.getNextOfferLine()) return;
	const auto& offers = am.rollOffersForStage(sm.getCurrentStageData().getGimmicks());
	if (offers.empty()) return;
	Sound::instance().play(SoundCue::Offer);
	selectedAugmentIndex = 0;
	bm.Pause();
	dm.showAugmentPanel(offers, selectedAugmentIndex);
}

void GameManager::handleGameClear() {
	gameCleared = true;
	em.ClearPendingEvents();
	showHUDAndBoard();
}

void GameManager::handleGameDefeat() {
	gameOver = true;
	em.ClearPendingEvents();
}

void GameManager::advanceStage(const GameEventData& data) {
	if (gameCleared) return;

	const bool finalStage = sm.checkGameCleared();
	dm.showStageClearHalo(sm.getCurrentStage() + 1, finalStage);
	if (finalStage) {
		// 마지막 스테이지 증강만 마치고, 보류 중인 턴과 입력은 전부 취소
		gameCleared = true;
		em.ClearPendingEvents();
	}
	else {
		sm.setCurrentStage(sm.getCurrentStage() + 1);
		const Stage stage = sm.getCurrentStageData();
		bm.getSevenBag().setReinforceRate(stage.getReinforceRate());
		bm.getSevenBag().setGiantEnabled(stage.getGimmicks().has(StageGimmick::GIANT_BLOCK));
		showHUD();
		dm.updateStageArt(sm.getCurrentStage() + 1, artFrame, getRevealedArtRows());
	}
	em.Publish(Events::ON_STAGE_CLEAR, data);
	if (finalStage) em.Publish(Events::GAME_CLEAR, data);
}

void GameManager::handleApplyAugment(const GameEventData& data) {
	ctx.event = data;
	const bool applied = am.applyEffect(data.augmentIndex, ctx);
	if (data.augmentSource == Events::ON_ACQUIRE) acquisitionEffectApplied = applied;
}

void GameManager::handleAugmentSelection(Inputs input) {
	const auto& offers = am.getPendingOffers();
	if (input == Inputs::ROTATE && selectedAugmentIndex > 0) {
		--selectedAugmentIndex;
	}
	else if (input == Inputs::DOWN && selectedAugmentIndex + 1 < offers.size()) {
		++selectedAugmentIndex;
	}
	else if (input == Inputs::DROP) {
		const auto added = am.storeOffer(selectedAugmentIndex, ctx);
		if (!added) return;
		Sound::instance().play(SoundCue::Choose);
		dm.clearAugmentPrompt();
		dm.showLayout(sm.getCurrentStage() + 1, artFrame, getRevealedArtRows());
		GameEventData data;
		data.augmentIndex = *added;
		data.turnId = turnId;
		em.Publish(Events::ON_ACQUIRE, data);
		em.Publish(Events::FINISH_SELECTION);
		return;
	}
	else {
		return;
	}
	Sound::instance().play(SoundCue::Select);
	dm.showAugmentPanel(offers, selectedAugmentIndex);
}

void GameManager::handleFinishSelection() {
	showHUD();
	dm.showHold(bm.getHeldBlock());
	showNextAndBoard();
	bm.Resume();
}

void GameManager::handleFillerCellPlaced() {
	dm.showCells(bm.getCellList());
	Sleep(250);
}

void GameManager::handleFillerLineClearDelay() {
	Sleep(500);
}

void GameManager::handleFillerLineCheckRequested() {
	GameEventData data(ctx.event);
	data.turnId = turnId;
	data.isFromFiller = true;
	em.Publish(Events::CHECK_FULL_LINES, data);
}
