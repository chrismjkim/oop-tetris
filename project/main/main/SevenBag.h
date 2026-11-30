#pragma once
#include "Block.h"
#include <array>

constexpr int BAG_SIZE = 7;

class SevenBag
{
private:
	array<Block, BAG_SIZE> bag;
	int count = 0;
	int lastBlockId = 0;
	bool hasReservation = false;
	BlockType reservedFirst = BlockType::I;
	void clearBag();
	void tryRefill();

public:
	SevenBag();
	~SevenBag();
	SevenBag(const SevenBag&) = delete;
	// 복사 대입 생성자 방지
	SevenBag& operator=(const SevenBag&) = delete;
	void restoreBag();
	void shuffleBag();
	bool reserveNextFirst(BlockType type);
	bool hasNextFirstReservation() const;
	BlockType getNextFirstReservation() const;
	void clearNextFirstReservation();
	const Block& top();
	Block pop();
};

