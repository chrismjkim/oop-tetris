#pragma once
#include <memory>
#include "CellType.h"

class Cell
{
private: 
	CellState type; // 임시로 남겨둠! 제거할 예정임
	const int blockid;
	int color;
	bool isReinforced;
	bool isThiefTargeted;
public:
	Cell()=default;
	Cell(int id, int color);
	Cell(CellState type, int id, int color, bool isReinforced, bool isThiefTargeted);
	void setType(CellState type);
	CellState getType();
	int getBlockId() const;
	int getColor();
	bool getIsReinforced() const { return isReinforced; }
	bool getIsThiefTargeted() const { return isThiefTargeted; }
	void setIsThiefTargeted(bool targeted) { isThiefTargeted = targeted; }

};

using CellPtr = std::shared_ptr<Cell>;

