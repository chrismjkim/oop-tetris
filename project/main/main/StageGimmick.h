#pragma once

#include <cstdint>
#include <initializer_list>

// 증강과 트리거를 스테이지/모드 기믹 단위로 묶기 위한 분류
enum class StageGimmick
{
	NONE,        // 전역 (기믹 비종속)
	THIEF,       // 광장: 도둑 기믹
	REINFORCED,  // 시계탑: 강화 칸 기믹
	GIANT_BLOCK, // 궁전: 거대 블록 기믹
	LINE_IMPORT, // 2인 협동: 줄 가져오기 기믹
};

class StageGimmickSet
{
private:
	uint32_t mask = 0;

	static constexpr uint32_t bit(StageGimmick g) {
		return g == StageGimmick::NONE ? 0u : (1u << static_cast<uint32_t>(g));
	}

public:
	constexpr StageGimmickSet() = default;

	StageGimmickSet(std::initializer_list<StageGimmick> gimmicks) {
		for (StageGimmick g : gimmicks) {
			enable(g);
		}
	}

	constexpr void enable(StageGimmick g) { mask |= bit(g); }
	constexpr void disable(StageGimmick g) { mask &= ~bit(g); }

	constexpr bool has(StageGimmick g) const {
		return g == StageGimmick::NONE || (mask & bit(g)) != 0;
	}

	constexpr bool empty() const { return mask == 0; }

	// 스테이지/모드별 활성 기믹 묶음 프리셋
	static StageGimmickSet village() { return {}; }
	static StageGimmickSet plaza() { return { StageGimmick::THIEF }; }
	static StageGimmickSet clocktower() { return { StageGimmick::THIEF, StageGimmick::REINFORCED }; }
	static StageGimmickSet palace() { return { StageGimmick::THIEF, StageGimmick::REINFORCED, StageGimmick::GIANT_BLOCK }; }
	static StageGimmickSet coop(StageGimmickSet base = palace()) {
		base.enable(StageGimmick::LINE_IMPORT);
		return base;
	}
};
