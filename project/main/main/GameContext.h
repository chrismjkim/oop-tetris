#pragma once
#include <array>
#include <functional>
#include <vector>
#include "Block.h"
#include "BlockManager.h"
#include "BlockType.h"
#include "Colors.h"
#include "Events.h"
#include "StageManager.h"
#include "Util.h"

using std::array;
using std::vector;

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
	vector<int> importedRowIndices;

	// 비상 압축 (거대 블록 생성 실패 복구)용
	bool hasGiantReinforcedCell = false;
	int giantReinforcedLocalRow = 0; // 0..7 범위 거대 블록 내 강화 칸 행
	int giantReinforcedLocalCol = 0; // 0..7 범위 거대 블록 내 강화 칸 열
	bool spawnRecovered = false;     // 비상 압축으로 생성 성공 시 true로 설정

	int fillerColor = static_cast<int>(Colors::GRAY);
};

struct GameContext
{
	int& score;
	int& lines;
	int& currentStage;
	BlockManager& bm;
	StageManager& sm;

	float scoreMultiplier = 1.0f;

	// 공극 플래그 상태 (기술_문서.txt 공극 플래그 관리)
	array<array<bool, Util::MAXBOARDCOL>, Util::MAXBOARDROW> isVoid{};
	array<bool, Util::MAXBOARDCOL> dirtyVoidColumns{};

	// 충전재 관련 상태
	int fillerBonusCount = 0;
	bool hasFillerAugment = false;

	// 7-bag 다음 바구니 첫 자리 예약 상태
	bool hasNextBagReservation = false;
	BlockType reservedNextBagFirst = BlockType::I;

	// 자동 낙하 속도 감속(냉각) 상태
	int cooledPiecesRemaining = 0;
	float cooledSpeedMultiplier = 0.8f;

	// 확률 조정 지속 효과 상태
	float thiefRateMultiplier = 1.0f;
	float reinforceRateMultiplier = 1.0f;
	float giantBagRate = 0.14f;

	// 거대 블록 생성 실패 압축 상태
	bool emergencyCompressionUsed = false;
	Block compressedSpawnBlock{};

	// 현재 이벤트 페이로드
	AugmentEventData event{};

	// 연출/게임 루프 연동 콜백 (미설정 시 보드 상태만 즉시 반영)
	std::function<void(int r, int c, const CellPtr& cell)> onFillerCellPlaced;
	std::function<void()> onFillerLineClearDelay;
	std::function<int()> onFillerLineClear;
	std::function<void(Events)> onDispatchChainedEvent;

	GameContext(int& score, int& lines, int& currentStage, BlockManager& bm, StageManager& sm)
		: score(score), lines(lines), currentStage(currentStage), bm(bm), sm(sm) {
		dirtyVoidColumns.fill(true);
	}

	void resetAugmentState() {
		scoreMultiplier = 1.0f;
		for (auto& row : isVoid) {
			row.fill(false);
		}
		dirtyVoidColumns.fill(true);
		fillerBonusCount = 0;
		hasFillerAugment = false;
		hasNextBagReservation = false;
		reservedNextBagFirst = BlockType::I;
		cooledPiecesRemaining = 0;
		cooledSpeedMultiplier = 0.8f;
		thiefRateMultiplier = 1.0f;
		reinforceRateMultiplier = 1.0f;
		giantBagRate = 0.14f;
		emergencyCompressionUsed = false;
		compressedSpawnBlock = Block{};
		event = AugmentEventData{};
	}
};
