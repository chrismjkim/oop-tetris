#pragma once

#include <cstddef>
#include <vector>
#include "BlockType.h"
#include "Colors.h"
#include "Inputs.h"

enum class Events
{
	NONE,
	ON_PLACE,
	ON_CREATE_BLOCK, // 실제 게임 진행 상에서는 블록 설치와 동시에 진행되지만, 
	// 코드 상에서 분리할 필요가 있을 것 같아 추가했습니다.
	ON_MOVE_BLOCK,
	ON_ROTATE_BLOCK,
	ON_CLEAR_LINE,
	ON_STAGE_CLEAR,
	ON_CHANGE_CELL_STATE,
	ON_CELL_ADD,
	ON_CELL_REMOVE,
	ON_ACQUIRE,           // 증강 획득 시 1회 발동 (즉시/지속 효과용)
	ON_HOLD,              // 블록 홀드 성공 시
	ON_BLOCK_DESTROYED,   // 줄 제거로 조각의 마지막 칸이 사라져 완전 파괴될 때
	ON_THIEF_CANCELLED,   // 예고된 절도가 취소될 때
	ON_SPAWN_FAILED,      // 블록 생성 위치가 기존 블록과 겹쳐 생성에 실패할 때
	ON_LINES_IMPORTED,    // 2인 협동에서 상대 줄이 보드에 반입된 직후 (도둑 판정 전)
	ON_HARD_DROP,        // 하드드롭으로 블록이 고정될 때
	FRAME_INPUT,
	START_ROUND,
	SOFT_DROP,
	MOVE_REQUESTED,
	STEP_DOWN_REQUESTED,
	ROTATE_REQUESTED,
	HARD_DROP_REQUESTED,
	HOLD_REQUESTED,
	FINISH_HOLD,
	CHECK_FULL_LINES,
	CHECK_STAGE_PROGRESS,
	REFRESH_HUD_AND_BOARD,
	RESOLVE_THIEF,
	ON_BLOCK_STOLEN,
	ON_THIEF_WARNING,
	SPAWN_REQUESTED,
	CHECK_AUGMENT_OFFER,
	AUGMENT_SELECTION_INPUT,
	APPLY_AUGMENT,
	FINISH_SELECTION,
	GAME_CLEAR,
	GAME_DEFEAT,
	ON_CELL_CRUSHED,
};

struct AugmentEventData
{
	BlockType blockType = BlockType::I;
	int blockId = 0;
	bool isGiant = false;

	// 완전 파괴 판정용 (줄 제거로 마지막 칸이 사라진 경우만 true)
	bool destroyedByLineClear = false;

	// 도둑 절도 취소 판정용 (표적 회수)
	bool cancelledByLineClear = false;
	int thiefWarningId = 0;

	// 줄 제거 / 분리 회수 판정용
	int clearedLines = 0;
	int downgradedReinforcedCount = 0;
	int turnId = 0;
	bool isFromFiller = false;

	// 2인 협동 줄 가져오기 반입 판정용 (반입 가공)
	int importedRowCount = 0;
	bool canContinuePlay = true;
	std::vector<int> importedRowIndices;

	// 비상 압축 (거대 블록 생성 실패 복구)용
	bool hasGiantReinforcedCell = false;
	int giantReinforcedLocalRow = 0; // 0..7 범위 거대 블록 내 강화 칸 행
	int giantReinforcedLocalCol = 0; // 0..7 범위 거대 블록 내 강화 칸 열
	bool spawnRecovered = false;     // 비상 압축으로 생성 성공 시 true로 설정

	int fillerColor = static_cast<int>(Colors::GRAY);
};

struct GameEventData : AugmentEventData
{
	GameEventData() = default;
	explicit GameEventData(const AugmentEventData& data) : AugmentEventData(data) {}

	Inputs input = Inputs::NONE;
	std::size_t augmentIndex = 0;
	Events augmentSource = Events::NONE;
	bool firstHold = false;
	bool hardDrop = false;
	int crushedColumn = -1;
};
