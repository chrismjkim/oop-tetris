#include "StageManager.h"
#include <iterator>
#include <utility>

void StageManager::setLine(const int l) {
	lines = l;
}

void StageManager::addNewStage(Stage s) {
	if (stageCount < static_cast<int>(std::size(stages))) {
		stages[stageCount] = std::move(s);
		++stageCount;
	}
}

Stage StageManager::getStageData(int stageNum) {
	return stages[stageNum];
}

Stage StageManager::getCurrentStageData() {
	return stages[currentStage];
}

bool StageManager::checkStageCleared(int clearedLines) {
	if (currentStage < 0 || currentStage >= stageCount) {
		return false;
	}
	bool result = clearedLines >= getCurrentStageData().getClearLines(); 
	if (result && currentStage + 1 < stageCount) {
		currentStage++;
	}
	return result;
}

bool StageManager::checkGameCleared(int clearedLines) const {
	return stageCount > 0 && currentStage == stageCount - 1 &&
		clearedLines >= stages[currentStage].getClearLines();
}
