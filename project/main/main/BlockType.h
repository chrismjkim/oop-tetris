#pragma once

#include <array>

enum class BlockType
{
	I, // 일자형
	O, // 2x2 정사각형
	T, // T자형
	J, // J자형, L자형과는 좌우반전 
	L, // L자형, J자형과는 좌우반전
	S, // S자형, Z와 좌우반전
	Z, // Z자형, S와 좌우반전
	GIANT1,
	GIANT2,
	GIANT3
};

inline constexpr std::array ALL_SHAPES = {
	BlockType::I, BlockType::O, BlockType::T, BlockType::J,
	BlockType::L, BlockType::S, BlockType::Z
};

constexpr char getBlockLetter(BlockType type) {
	switch (type) {
	case BlockType::I: return 'I';
	case BlockType::O: return 'O';
	case BlockType::T: return 'T';
	case BlockType::J: return 'J';
	case BlockType::L: return 'L';
	case BlockType::S: return 'S';
	case BlockType::Z: return 'Z';
	default: return '?';
	}
}
	
