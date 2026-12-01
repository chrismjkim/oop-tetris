#pragma once
#include "StageGimmick.h"
#include <string>
using std::string;

using StageArtFrame = char[21][52 + 1];

class Stage
{
private:
	string stageName;
	const StageArtFrame* stageArt = nullptr;
	StageGimmickSet gimmicks;
	int speed = 1;
	int clearLine = 20;
	float thiefRate = 0;
public:
	Stage() = default;
	Stage(string stageName, const StageArtFrame& stageArt, StageGimmickSet gimmicks,
		int speed, int clearLine);

	string getStageName() const;
	const StageArtFrame* getStageArt() const;
	StageGimmickSet getGimmicks() const;
	int getSpeed() const; // Cells per second
	int getClearLines() const;
	float setThiefRate(float rate ) { thiefRate = rate; }
	float getThiefRate() { return thiefRate; }
};

