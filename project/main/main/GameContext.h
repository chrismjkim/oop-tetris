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

enum class FallSpeedSource { SLOW_FALL, PANIC, STEADY, COUNT };

struct TemporaryFallSpeed {
	int piecesRemaining = 0;
	float multiplier = 1.0f;
};

// GameManager와 증강이 공유하는 게임 상태와 현재 이벤트 정보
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
	int fillerAmount = 0; // 충전재 발동 당 충전량
	bool hasFillerAugment = false;

	float coolantMultiplier = 1.0f;
	array<TemporaryFallSpeed, static_cast<std::size_t>(FallSpeedSource::COUNT)> temporaryFallSpeeds{};
	bool canStealGiantBlocks = false;

	// 확률 조정 지속 효과 상태
	float thiefRateMultiplier = 1.0f;      // 도둑 출현률 변화
	float reinforceRateMultiplier = 1.0f;  // 강화블럭 출현률 변화

	// 거대 블록 생성 실패 압축 상태
	bool emergencyCompressionUsed = false; // 
	Block compressedSpawnBlock{};

	// 현재 이벤트 페이로드
	AugmentEventData event{};

	// 충전재 연출 및 줄 검사 이벤트 요청
	std::function<void(int r, int c, const CellPtr& cell)> onFillerCellPlaced;
	std::function<void()> onFillerLineClearDelay;
	std::function<void()> requestFillerLineCheck;

	GameContext(int& score, int& lines, int& currentStage, BlockManager& bm, StageManager& sm)
		: score(score), lines(lines), currentStage(currentStage), bm(bm), sm(sm) {
		dirtyVoidColumns.fill(true);
	}

	void setTemporaryFallSpeed(FallSpeedSource source, int pieces, float multiplier) {
		temporaryFallSpeeds[static_cast<std::size_t>(source)] = {pieces, multiplier};
	}

	float consumeTemporaryFallSpeed() {
		float multiplier = 1.0f;
		for (auto& effect : temporaryFallSpeeds) {
			if (effect.piecesRemaining > 0) {
				multiplier *= effect.multiplier;
				--effect.piecesRemaining;
			}
		}
		return multiplier;
	}

	void resetAugmentState() {
		scoreMultiplier = 1.0f;
		for (auto& row : isVoid) {
			row.fill(false);
		}
		dirtyVoidColumns.fill(true);
		fillerAmount = 0;
		hasFillerAugment = false;
		coolantMultiplier = 1.0f;
		temporaryFallSpeeds = {};
		canStealGiantBlocks = false;
		thiefRateMultiplier = 1.0f;
		reinforceRateMultiplier = 1.0f;
		emergencyCompressionUsed = false;
		compressedSpawnBlock = Block{};
		event = AugmentEventData{};
	}
};
