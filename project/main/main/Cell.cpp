#include "Cell.h"
Cell::Cell(int id, int color, bool fromGiantBlock) : Cell(CellState::NORMAL, id, color, false, false) {
	this->fromGiantBlock = fromGiantBlock;
}

Cell::Cell(CellState type, int id, int color, bool isReinforced=false, bool isThiefTargeted=false) 
	: type(type), blockid(id), color(color), isReinforced(isReinforced), isThiefTargeted(isThiefTargeted) {}

CellState Cell::getType() {
	return type;
}

void Cell::setType(CellState type) {
	this->type = type;
	if (type == CellState::NORMAL || type == CellState::REINFORCED) {
		isReinforced = type == CellState::REINFORCED;
	}
}

int Cell::getBlockId() const {
	return blockid;
}

int Cell::getColor() {
	return color;
}

