#pragma once

#include <array>
#include "CutSceneArt.h"

class CutScene
{
private:
	CutSceneArt::OpeningSceneId sceneId;
	float durationSeconds;
	int starIntervalMs;

public:
	constexpr CutScene(CutSceneArt::OpeningSceneId sceneId, float durationSeconds, int starIntervalMs = 220)
		: sceneId(sceneId), durationSeconds(durationSeconds), starIntervalMs(starIntervalMs) {}

	constexpr CutSceneArt::OpeningSceneId getSceneId() const { return sceneId; }
	constexpr float getDurationSeconds() const { return durationSeconds; }
	constexpr int getStarIntervalMs() const { return starIntervalMs; }
};

// 게임 시작 시 재생할 오프닝 컷신 시퀀스 (소인국 운석 낙하 -> 마을 파괴)
inline constexpr std::array<CutScene, 2> OpeningCutScenes = {
	CutScene(CutSceneArt::OpeningSceneId::METEOR, 2.8f, 220),
	CutScene(CutSceneArt::OpeningSceneId::RUINED_VILLAGE, 2.8f, 220)
};
