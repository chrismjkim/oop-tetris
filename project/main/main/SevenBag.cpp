#include "SevenBag.h"
#include <stdlib.h>
#include <utility>

using std::exchange;
using std::swap;

void SevenBag::setReinforceRate(float rate) {
	reinforceRate = rate;
}

void SevenBag::setGiantEnabled(bool enabled) {
	giantEnabled = enabled;
}

void SevenBag::clearBag() {
	while (count > 0) {
		bag[--count] = Block{};
	}
}

void SevenBag::restoreBag() {
	constexpr BlockType types[BAG_SIZE] = 
	{
		BlockType::I, 
		BlockType::O, 
		BlockType::T, 
		BlockType::J,
		BlockType::L, 
		BlockType::S, 
		BlockType::Z
	};

	clearBag();
	constexpr double giantBagChance = 0.14;
	int giantIndex = -1;
	if (giantEnabled && rand() / (RAND_MAX + 1.0) < giantBagChance) {
		giantIndex = rand() % BAG_SIZE;
	}
	// 뒤에서 꺼내므로 복원할 때는 역순으로 채운다.
	for (int i = BAG_SIZE - 1; i >= 0; --i) {
		Block& block = bag[count];
		block = Block(types[i], ++lastBlockId, i == giantIndex);

		if (reinforceRate > 0.0f && rand() / (RAND_MAX + 1.0) < reinforceRate) {
			array<Cell*, 16> occupiedCells{};
			int occupiedCount = 0;
			for (const auto& row : block.getCells()) {
				for (const auto& cell : row) {
					if (cell) {
						occupiedCells[occupiedCount++] = cell.get();
					}
				}
			}
			if (occupiedCount > 0) {
				occupiedCells[rand() % occupiedCount]->setType(CellState::REINFORCED);
			}
		}
		++count;
	}
}

void SevenBag::shuffleBag() {
	for (int i = count - 1; i > 0; --i) {
		const int count = i + 1;
		const int limit = RAND_MAX - RAND_MAX % count;
		int draw;
		do {
			draw = rand();
		} while (draw >= limit);
		const int j = draw % count;
		swap(bag[i], bag.at(j));
	}
}

void SevenBag::tryRefill() {
	if (count == 0) {
		restoreBag();
		shuffleBag();
	}
}

const Block& SevenBag::top() {
	tryRefill();
	return bag[count - 1];
}

Block SevenBag::pop() {
	tryRefill();
	return exchange(bag[--count], Block{});
}
