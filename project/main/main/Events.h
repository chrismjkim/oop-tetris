#pragma once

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
};
