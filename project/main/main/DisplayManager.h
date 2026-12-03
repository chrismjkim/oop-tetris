#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "Util.h"
#include "BlockType.h"
#include "Block.h"
#include "Colors.h"

using std::array;

class Augment;


// 화면 출력 및 연출 담당
class DisplayManager
{
private:
	static inline constexpr int ROW = Util::MAXBOARDROW;
	static inline constexpr int COL = Util::MAXBOARDCOL;
	const int WIDTH = 2;
	int ab_x = Util::getDisplayX();
	int ab_y = Util::getDisplayY();
	static constexpr int previewWidth = 12;
	int halfBlockWidth = 1;
	int detectHalfBlockWidth();
	void showPreviewFrame(int x, const wchar_t* title);
	void drawCell(const CellPtr& cell, int backgroundColor);
public:
	DisplayManager();
	void gotoxy(int x, int y);
	void gotoxyFromRC(int row, int col);
	void showLogo();
	void showOpeningCutScene();
	int showKeys(int maxLevel = 5);
	void showBlock(Block& block);
	void showGameBoard();
	void showLayout(int stage, int starFrame, int revealedRows);
	void showAugmentPanel(const std::vector<Augment>& offers, std::size_t selectedIndex);
	void clearAugmentPrompt();
	void showHUD(int level, int score, int lines, int lineTarget = 0);
	void showHold(const Block& block);
	void showNext(const Block& block);
	void showGhost(const Block& block);
	void showStageArt(int stage, int starFrame, int revealedRows);
	void updateStageArt(int stage, int starFrame, int revealedRows);
	void showStageClearHalo(int clearedStage, bool isFinalStage);
	void showEndingScreen(bool victory, int score, int lines, int animFrame, bool clearFirst);
	void showControls();
	void showGameStat(const int level, const int score, const int lines);
	void setTextColor(Colors color);
	void resetab_xy();
	void showNextBlockContainer(BlockType type, int level);
	void eraseBlock(Block& block);
	void showCells(const array<array<CellPtr, Util::MAXBOARDCOL>, Util::MAXBOARDROW>& cellList);
	void drawCell(int color);
	void drawCell(Colors color);
	void drawCell(CellPtr cell);
};

