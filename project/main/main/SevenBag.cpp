#include "SevenBag.h"
#include <stdlib.h>
#include <utility>

using std::exchange;
using std::swap;

void SevenBag::setReinforceRate(float rate) {
	reinforceRate = rate;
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
	// 뒤에서 꺼내므로 복원할 때는 역순으로 채운다.
	for (int i = BAG_SIZE - 1; i >= 0; --i) {
		Block& block = bag[count];
		block = Block(types[i], ++lastBlockId);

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

bool SevenBag::reserveNextFirst(BlockType type) {
	if (hasReservation) {
		return false;
	}
	hasReservation = true;
	reservedFirst = type;
	return true;
}

bool SevenBag::hasNextFirstReservation() const {
	return hasReservation;
}

BlockType SevenBag::getNextFirstReservation() const {
	return reservedFirst;
}

void SevenBag::clearNextFirstReservation() {
	hasReservation = false;
}

void SevenBag::tryRefill() {
	if (count == 0) {
		restoreBag();
		shuffleBag();
		if (hasReservation) {
			// pop()은 bag[count - 1]부터 꺼내므로 예약된 형태를 맨 끝 인덱스에 배치한다.
			for (int i = 0; i < count; ++i) {
				if (bag[i].getType() == reservedFirst) {
					swap(bag[i], bag[count - 1]);
					break;
				}
			}
			hasReservation = false;
		}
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
