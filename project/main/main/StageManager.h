#pragma once
#include "Stage.h"

// 스테이지별 기믹 관리
class StageManager
{
	// NOTE: 실제 아래 구현은 아예 바꿔야 할 것 같습니다.
private: 
	int currentStage = 0;
	int lines = 0;
	bool isGameOver = false;
	int stageCount = 0;
	Stage stages[10];
public:
	StageManager()=default;
	void setLine(const int l);
	void setCurrentStage(int stage) { currentStage = stage; }
	void addNewStage(Stage s);
	Stage getStageData(int stageNum);
	Stage getCurrentStageData();
	bool checkStageCleared(int clearedLines);
	bool checkGameCleared(int clearedLines) const;
	int getCurrentStage() { return currentStage; }
	int& getCurrentStageRef() { return currentStage; }
};

