#pragma once
#include "EventManager.h"
#include "Events.h"
#include "Inputs.h"
#include <conio.h>


// 키 입력 및 처리 담당
class InputManager
{
private:
	bool canInput = true;
public:
	InputManager();
	Inputs checkInput();
	void processInput(Inputs input, EventManager& em);
	void ToggleInput(bool can) { canInput = can; }
};

