#pragma once
#include "BlockManager.h"
#include "Events.h"
#include "Inputs.h"
#include <queue>
#include <conio.h>


// 키 입력 및 처리 담당
class InputManager
{
private:
	bool canInput = true;
public:
	InputManager();
	Inputs checkInput();
	void processInput(Inputs input, BlockManager& bm, Block& currentBlock, std::queue<Events>& eventQueue);
	void ToggleInput(bool can) { canInput = can; }
};

