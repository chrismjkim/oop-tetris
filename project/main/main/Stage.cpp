#include "Stage.h"
#include <utility>

Stage::Stage(string stageName, const StageArtFrame& stageArt, StageGimmickSet gimmicks,
	int speed, int clearLine, float thiefRate, float reinforceRate)
	: stageName(std::move(stageName)), stageArt(&stageArt), gimmicks(gimmicks),
	  speed(speed), clearLine(clearLine), thiefRate(thiefRate), reinforceRate(reinforceRate) {
}

string Stage::getStageName() const {
	return stageName;
}

const StageArtFrame* Stage::getStageArt() const {
	return stageArt;
}

StageGimmickSet Stage::getGimmicks() const {
	return gimmicks;
}

int Stage::getSpeed() const {
	return speed;
}

int Stage::getClearLines() const {
	return clearLine;
}
