#pragma once

#include <cstddef>
#include <queue>
#include <unordered_map>
#include "AugmentManager.h"
#include "BlockManager.h"
#include "DisplayManager.h"
#include "GameContext.h"
#include "InputManager.h"
#include "StageManager.h"
#include "Events.h"
#include "Thief.h"
using std::queue;
using std::unordered_map;

// 전체 게임 데이터 관리 및 진행(루프)
// 
class GameManager
{
private: 

	queue<Events> eventQueue;

	int score = 0, lines = 0;
	int turnId = 0;
	std::size_t selectedAugmentIndex = 0;
	bool gameOver = false;
	bool gameCleared = false;
	bool currentPieceCooled = false;
	bool heldPieceCooled = false;
	unordered_map<int, BlockType> placedBlockTypes;

	BlockManager bm;
	DisplayManager dm;
	InputManager im;
	StageManager sm;

	AugmentManager am;
	GameContext ctx;

	Thief thief;

	void updateBoard(Inputs input, Block& currentBlock, int& tick);
	void handleAugmentSelection(Inputs input, Block& currentBlock);
	void processEvents(Block& currentBlock);
	void setupAugmentCallbacks();
	int getStageLineTarget();
	void updateStageProgress();
	void showHUD();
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

