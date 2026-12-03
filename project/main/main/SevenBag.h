#pragma once
#include "Block.h"
#include "BlockType.h"
#include <array>

constexpr int BAG_SIZE = static_cast<int>(ALL_SHAPES.size());

class SevenBag
{
private:
	array<Block, BAG_SIZE> bag;
	int count = 0;
	int lastBlockId = 0;
	float reinforceRate = 0.0f;
	bool giantEnabled = false;
	void tryRefill();

public:
	SevenBag() = default;
	SevenBag(const SevenBag&) = delete;
	// 복사 대입 생성자 방지
	SevenBag& operator=(const SevenBag&) = delete;
	void clearBag();
	void restoreBag();
	void setReinforceRate(float rate);
	void setGiantEnabled(bool enabled);
	void shuffleBag();
	const Block& top();
	Block pop();
};

