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

enum class SoundCue;

// 전체 게임 데이터 관리 및 진행(루프)
// 
class GameManager
{
static const int frameInterval = 30;
private: 
	
	int score = 0, lines = 0;
	int turnId = 0;
	int starTick = 0;
	int starFrame = 0;
	int endingTick = 0;
	int endingFrame = 0;
	std::size_t selectedAugmentIndex = 0;
	bool gameOver = false;
	bool gameCleared = false;
	bool endingShown = false;
	bool currentPieceCooled = false;
	bool heldPieceCooled = false;
	unordered_map<int, BlockType> placedBlockTypes;

	BlockManager bm;
	DisplayManager dm;
	InputManager im;
	StageManager sm;
	EventManager em;
	AugmentManager am;
	GameContext ctx;

	Thief thief;
	
	bool prepareGame();
	void restartGame();
	void cleanupGame();


	bool Update(int& tick);
	void LateUpdate();
	
	void updateBoard(Inputs input, int& tick);
	void handleAugmentSelection(Inputs input);
	void handleBlockMoved();
	void handleBlockPlaced(SoundCue contact);
	void handleEvents();
	void setupAugmentCallbacks();
	int getStageLineTarget();
	int getRevealedArtRows();
	void updateStageProgress();
	void showHUD();
	void showHUDAndBoard();
	void showBoardWithCurrentBlock();
	void showNextAndBoard();
	void consumeCoolingForNewPiece();
	void dispatchDestroyedBlocks();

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
