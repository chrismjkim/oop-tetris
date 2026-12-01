#pragma once
class Stage
{
private: 
	int speed = 40;
	int clearLine = 20;
public:
	Stage() = default;
	Stage(int speed, int clearLine);
	int getClearLine();
};

