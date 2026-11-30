#pragma once

#include "CutSceneArt.h"

class CutScene
{
private:
	const CutSceneFrame& art;
	float durationSeconds;

public:
	CutScene(const CutSceneFrame& art, float durationSeconds)
		: art(art), durationSeconds(durationSeconds) {}

	const CutSceneFrame& getArt() const { return art; }
	float getDurationSeconds() const { return durationSeconds; }
};
