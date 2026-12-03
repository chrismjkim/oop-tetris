#pragma once

#include <cstddef>
#include <unordered_map>
#include "AugmentManager.h"
#include "BlockManager.h"
#include "DisplayManager.h"
#include "GameContext.h"
#include "InputManager.h"
#include "StageManager.h"
#include "EventManager.h"

#include "Events.h"
#include "Thief.h"
using std::unordered_map;

// 전체 게임 데이터 관리 및 진행(루프)
// 
class GameManager
{
static const int frameInterval = 30;
private: 
	
	int score = 0, lines = 0;
	int turnId = 0;
	int tick = 0;
	int artTick = 0;
	int artFrame = 0;
	bool running = true;
	bool acquisitionEffectApplied = false; // addDebugAugment의 동기 반환값
	std::size_t selectedAugmentIndex = 0;
	bool gameOver = false;
	bool gameCleared = false;
	bool endingShown = false;
	bool linesClearedSinceSpawn = false;
	float currentPieceFallSpeedMultiplier = 1.0f;
	float heldPieceFallSpeedMultiplier = 1.0f;
	unordered_map<int, BlockType> placedBlockTypes;

	BlockManager bm;
	DisplayManager dm;
	InputManager im;
	StageManager sm;
	EventManager em;
	AugmentManager am;
	GameContext ctx;

	Thief thief;
	
	void restartGame();
	void cleanupGame();
	bool Update();
	void LateUpdate();
	void updateSceneArt();
	int getRevealedArtRows();
	void handleEvents();

	void subscribeInputEvents();
	void subscribeTurnEvents();
	void subscribeAugmentEvents();
	void setupAugmentCallbacks();

#pragma region 이벤트 핸들러
	void handleStartRound();
	void handleFrameInput(Inputs input);
	void handleSoftDrop();
	void handleMoveRequested(const GameEventData& data);
	void handleStepDownRequested();
	void handleRotateRequested();
	void handleHardDropRequested();
	void handleHoldRequested();
	void handleBlockMoved();
	void handleBlockRotated();
	void handleHardDrop(const GameEventData& data);
	void handleHoldSucceeded(const GameEventData& data);
	void handleFinishHold(const GameEventData& data);

	void handleBlockPlaced(const GameEventData& data);
	void handleLineCheck(GameEventData data);
	void handleStageProgressCheck(const GameEventData& data);
	void handleResolveThief();
	void handleBlockStolen(const GameEventData& data);
	void handleSlamCellDestroyed(const GameEventData& data);
	static void handleThiefWarning();
	void handleSpawnRequested();
	void handleBlockCreated();
	void handleRefreshHUDAndBoard();
	void handleAugmentOfferCheck();
	void handleGameClear();
	void handleGameDefeat();

	void handleApplyAugment(const GameEventData& data);
	void handleAugmentSelection(Inputs input);
	void handleFinishSelection();

	void handleFillerCellPlaced();
	static void handleFillerLineClearDelay();
	void handleFillerLineCheckRequested();
#pragma endregion

	void resolveThief();
	void showHUD();
	void showHUDAndBoard();
	void showBoardWithCurrentBlock();
	void showNextAndBoard();
	void consumeFallSpeedForNewPiece();
	void publishBlockPlacement(const GameEventData& data);
	void publishSlamCrushes(const vector<SlamCrush>& crushes);
	void advanceStage(const GameEventData& data);
	void dispatchDestroyedBlocks(const GameEventData& clear);

public:
	// int current_stage = 0;
	GameManager();
	void run();
	void init();

	// 디버깅용 증강 추가 및 상태 접근
	bool addDebugAugment(Augment aug);
	AugmentManager& getAugmentManager() { return am; }
	GameContext& getGameContext() { return ctx; }
};

