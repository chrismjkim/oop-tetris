#pragma region 설정
#include "Colors.h"
#include "DisplayManager.h"
#include "Augment.h"
#include "CutScene.h"
#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <iostream>
#include <Windows.h>
#include <conio.h>

using std::cin;
using std::wstring;
using std::to_wstring;
#pragma endregion

std::optional<std::array<std::wstring, 3>> makeAugmentCardText(const Augment& offer);

static void writeConsoleText(const wstring& text) {
	DWORD written;
	WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), text.c_str(),
		static_cast<DWORD>(text.size()), &written, nullptr);
}

#pragma region 색상 관련
static constexpr Colors blockColors[] = {
	Colors::DARK_BLUE, Colors::DARK_GREEN, Colors::DARK_SKY_BLUE,
	Colors::DARK_RED, Colors::DARK_VOILET, Colors::DARK_YELLOW,
};

static wstring rgbToWstring(int color) {
	// int를 rgb string으로 변환
	const int red = (color >> 16) & 0xFF;
	const int green = (color >> 8) & 0xFF;
	const int blue = color & 0xFF;
	return to_wstring(red) + L";" + to_wstring(green) + L";" + to_wstring(blue);
}

void DisplayManager::setTextColor(Colors color) {

	const int icolor = static_cast<int>(color);
	writeConsoleText(L"\x1b[38;2;" + rgbToWstring(icolor) + L"m");
}
#pragma endregion


static void writeCell(const wstring& background) {
	// 검정 글자색, 셀 배경색, 윗줄과 오른쪽 구분선
	writeConsoleText(L"\x1b[0;30;" + background + L";53m \u2595\x1b[0m");
}

int DisplayManager::detectHalfBlockWidth() {
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_SCREEN_BUFFER_INFO before{};
	CONSOLE_SCREEN_BUFFER_INFO after{};
	if (!GetConsoleScreenBufferInfo(hConsole, &before)) {
		return 1;
	}

	gotoxy(0, 0);
	GetConsoleScreenBufferInfo(hConsole, &before);
	writeConsoleText(L"\u2580");
	GetConsoleScreenBufferInfo(hConsole, &after);

	gotoxy(0, 0);
	writeConsoleText(L"  ");
	gotoxy(0, 0);

	const int delta = after.dwCursorPosition.X - before.dwCursorPosition.X;
	return (delta >= 2) ? 2 : 1;
}

DisplayManager::DisplayManager() {

	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO cursorInfo;
	GetConsoleCursorInfo(hConsole, &cursorInfo);
	cursorInfo.bVisible = FALSE; 
	SetConsoleCursorInfo(hConsole, &cursorInfo);

	DWORD mode = 0;
	if (GetConsoleMode(hConsole, &mode)) {
		SetConsoleMode(hConsole, mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING
			| DISABLE_NEWLINE_AUTO_RETURN);
	}
	halfBlockWidth = detectHalfBlockWidth();
}



void DisplayManager::gotoxy(int x, int y) {
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	COORD pos;
	pos.Y = y;
	pos.X = x;
	SetConsoleCursorPosition(hConsole, pos);

}

void DisplayManager::gotoxyFromRC(int row, int col) {
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	COORD pos;
	pos.Y = row + ab_y;
	pos.X = (col * WIDTH) + ab_x + 2;
	// +2 는 좌측 벽면 사이즈
	SetConsoleCursorPosition(hConsole, pos);
}


void DisplayManager::resetab_xy() {
	ab_x = Util::getDisplayX();
	ab_y = Util::getDisplayY();
}

void DisplayManager::showLogo() {
	const wstring indent(7, L' ');
	const wstring logo[] = {
		indent + L"##########  ##########  ##########  ########    ##########  ########       ####     ########  \r\n" +
		indent + L"##########  ##########  ##########  #########   ##########  #########     ######    ######### \r\n" +
		indent + L"   ####     ###            ####     ###    ###  ###         ###    ###   ###  ###   ###    ###",
		indent + L"   ####     ###            ####     ###    ###  ###         ###    ###  ###    ###  ###    ###\r\n" +
		indent + L"   ####     ########       ####     #########   ########    #########   ##########  ######### \r\n" +
		indent + L"   ####     ########       ####     ######      ########    ###    ###  ##########  ######    ",
		indent + L"   ####     ###            ####     ### ###     ###         ###    ###  ###    ###  ### ###   \r\n" +
		indent + L"   ####     ###            ####     ###  ###    ###         #########   ###    ###  ###  ###  \r\n" +
		indent + L"   ####     ##########     ####     ###   ###   ##########  ########    ###    ###  ###   ### "
	};
	const wstring blankLine(108, L' ');
	writeConsoleText(L"\x1b[0;48;2;0;0;0m");
	for (int row = 0; row < 30; ++row) {
		gotoxy(0, row);
		writeConsoleText(blankLine);
	}

	setTextColor(Colors::REBAR_HIGHLIGHT);
	gotoxy(0, 8);
	writeConsoleText(logo[0]);
	setTextColor(Colors::REBAR_RED);
	gotoxy(0, 11);
	writeConsoleText(logo[1]);
	setTextColor(Colors::REBAR_SHADOW);
	gotoxy(0, 14);
	writeConsoleText(logo[2]);

	const wstring horizontal(100, L'━');
	gotoxy(3, 5);
	writeConsoleText(L"┏" + horizontal + L"┓");
	for (int row = 6; row < 19; ++row) {
		gotoxy(3, row);
		writeConsoleText(L"┃");
		gotoxy(104, row);
		writeConsoleText(L"┃");
	}
	gotoxy(3, 19);
	writeConsoleText(L"┗" + horizontal + L"┛");

	setTextColor(Colors::WHITE);
	gotoxy(43, 23);
	writeConsoleText(L"Press any key to start");

	while (!_kbhit()) Sleep(30);
	const int key = _getch();
	if (key == 0 || key == 224) (void)_getch();
	writeConsoleText(L"\x1b[0m");
	system("cls");
}

void DisplayManager::showOpeningCutScene() {
	system("cls");
	for (const auto& scene : OpeningCutScenes) {
		const int totalMs = static_cast<int>(scene.getDurationSeconds() * 1000.0f);
		const int stepMs = scene.getStarIntervalMs();
		int elapsed = 0;
		int starFrame = 0;

		while (elapsed < totalMs) {
			const auto buffer = CutSceneArt::renderOpeningScene(scene.getSceneId(), starFrame);
			const auto lines = CutSceneArt::encodeHalfBlockLines(buffer, halfBlockWidth);
			for (int row = 0; row < static_cast<int>(lines.size()); ++row) {
				gotoxy(0, row);
				writeConsoleText(lines[row]);
			}

			int waited = 0;
			while (waited < stepMs) {
				if (_kbhit()) {
					const int k = _getch();
					if (k == 0 || k == 224) {
						(void)_getch();
					}
					writeConsoleText(L"\x1b[0m");
					system("cls");
					return;
				}
				Sleep(20);
				waited += 20;
			}
			elapsed += stepMs;
			++starFrame;
		}
	}
	writeConsoleText(L"\x1b[0m");
	system("cls");
}

void DisplayManager::showGameBoard() {
	for (int r = 0; r <= ROW; r++) {
		gotoxy((-1 * WIDTH) + ab_x + 2, r + ab_y);
		drawCell(Colors::DARK_GRAY);

		gotoxy((COL * WIDTH) + ab_x + 2, r + ab_y);
		drawCell(Colors::DARK_GRAY);
	}

	for (int c = -1; c <= COL; c++) {
		gotoxy((c * WIDTH) + ab_x + 2, ROW + ab_y);
		drawCell(Colors::DARK_GRAY);
	}
}

void DisplayManager::showLayout(int stage, int starFrame, int revealedRows) {
	showPreviewFrame(ab_x - previewWidth, L"HOLD");
	showGameBoard();
	showPreviewFrame(ab_x + (COL + 2) * WIDTH, L"NEXT");
	showStageArt(stage, starFrame, revealedRows);
	showControls();
}

static constexpr std::wstring_view augmentPrompt = L"CHOOSE AUGMENT";

// 증강 패널 3개를 띄우기
void DisplayManager::showAugmentPanel(const std::vector<Augment>& offers, std::size_t selectedIndex) {
	setTextColor(Colors::YELLOW);
	gotoxy(ab_x - previewWidth, ab_y - 3);
	writeConsoleText(wstring(augmentPrompt));

	constexpr int cardHeight = 5;
	constexpr int cardGap = 1;
	const int innerWidth = (COL + 2) * WIDTH - 2;
	const wstring horizontal(innerWidth, L'━');
	const wstring upperEdge = L"┏" + horizontal + L"┓";
	const wstring lowerEdge = L"┗" + horizontal + L"┛";
	const wstring interior = L"┃" + wstring(innerWidth, L' ') + L"┃";

	for (std::size_t index = 0; index < offers.size() && index < 3; ++index) {
		const bool selected = index == selectedIndex;
		const int top = ab_y + 1 + static_cast<int>(index) * (cardHeight + cardGap);
		setTextColor(selected ? Colors::YELLOW : Colors::GRAY);

		gotoxy(ab_x, top);
		writeConsoleText(upperEdge);
		for (int row = 1; row < cardHeight - 1; ++row) {
			gotoxy(ab_x, top + row);
			writeConsoleText(interior);
		}
		gotoxy(ab_x, top + cardHeight - 1);
		writeConsoleText(lowerEdge);

		const auto cardText = makeAugmentCardText(offers[index]);
		if (!cardText) continue;

		int textRow = top + 1;
		for (const auto& line : *cardText) {
			gotoxy(ab_x + 1, textRow++);
			writeConsoleText(line);
		}
	}
}

void DisplayManager::clearAugmentPrompt() {
	gotoxy(ab_x - previewWidth, ab_y - 3);
	writeConsoleText(wstring(augmentPrompt.size(), L' '));
}

void DisplayManager::showHUD(int level, int score, int lines, int lineTarget) {
	setTextColor(Colors::WHITE);
	gotoxy(1, 0);
	writeConsoleText(L"SCORE " + to_wstring(score) + L"          ");
	gotoxy(22, 0);
	wstring lineText = L"LINES " + to_wstring(lines);
	if (lineTarget > 0) {
		lineText += L" / " + to_wstring(lineTarget);
	}
	lineText.resize(20, L' ');
	writeConsoleText(lineText);
	gotoxy(42, 0);
	writeConsoleText(L"STAGE " + to_wstring(level) + L" ");
}

void DisplayManager::showPreviewFrame(int x, const wchar_t* title) {
	setTextColor(Colors::GRAY);
	gotoxy(x, ab_y);
	writeConsoleText(wstring(L"┏━━━") + title + L"━━━┓");
	for (int row = 1; row <= 5; ++row) {
		gotoxy(x, ab_y + row);
		writeConsoleText(L"┃          ┃");
	}
	gotoxy(x, ab_y + 6);
	writeConsoleText(L"┗━━━━━━━━━━┛");
}

void DisplayManager::showHold(const Block& block) {
	const auto& cells = block.getCells();
	const int x = ab_x - previewWidth + 1 + WIDTH;
	for (int row = 0; row < 4; ++row) {
		for (int col = 0; col < 4; ++col) {
			gotoxy(x + col * WIDTH, ab_y + 2 + row);
			if (cells[row][col]) {
				drawCell(cells[row][col]);
			}
			else {
				writeConsoleText(L"  ");
			}
		}
	}
}

void DisplayManager::showNext(const Block& block) {
	const auto& cells = block.getCells();
	const int x = ab_x + (COL + 2) * WIDTH + 1 + WIDTH;
	for (int row = 0; row < 4; ++row) {
		for (int col = 0; col < 4; ++col) {
			gotoxy(x + col * WIDTH, ab_y + 2 + row);
			if (cells[row][col]) {
				drawCell(cells[row][col]);
			}
			else {
				writeConsoleText(L"  ");
			}
		}
	}
}

void DisplayManager::showGhost(const Block& block) {
	const auto& cells = block.getCells();
	for (int row = 0; row < 4; ++row) {
		if (block.getRow() + row < 0) continue;
		for (int col = 0; col < 4; ++col) {
			const auto& cell = cells[row][col];
			if (cell == nullptr) {
				continue;
			}
			gotoxyFromRC(block.getRow() + row, block.getCol() + col);
			drawCell(cell, static_cast<int>(Colors::GRAY));
		}
	}
}

void DisplayManager::showStageArt(int stage, int starFrame, int revealedRows) {
	const int x = ab_x + (COL + 2) * WIDTH + previewWidth + 6;
	const int artWidth = 52;
	for (int row = 0; row < ROW; ++row) {
		gotoxy(x, ab_y + row);
		drawCell(Colors::DARK_GRAY);
		gotoxy(x + artWidth - WIDTH, ab_y + row);
		drawCell(Colors::DARK_GRAY);
	}
	for (int col = 0; col < artWidth; col += WIDTH) {
		gotoxy(x + col, ab_y + ROW);
		drawCell(Colors::DARK_GRAY);
	}
	updateStageArt(stage, starFrame, revealedRows);
}

void DisplayManager::updateStageArt(int stage, int starFrame, int revealedRows) {
	const int innerX = ab_x + (COL + 2) * WIDTH + previewWidth + 6 + WIDTH;
	const auto building = CutSceneArt::buildingFromStage(stage);
	const auto buffer = CutSceneArt::renderStageBuilding(building, ROW, starFrame, revealedRows);
	const auto lines = CutSceneArt::encodeHalfBlockLines(buffer, halfBlockWidth);

	for (int row = 0; row < static_cast<int>(lines.size()); ++row) {
		gotoxy(innerX, ab_y + row);
		writeConsoleText(lines[row]);
	}
}

void DisplayManager::showStageClearHalo(int clearedStage, bool isFinalStage) {
	const int frameX = ab_x + (COL + 2) * WIDTH + previewWidth + 6;
	const int innerX = frameX + WIDTH;
	const auto building = CutSceneArt::buildingFromStage(clearedStage);

	// 1) 완성된 건물(100%)을 먼저 보여주고 짧게 pause
	updateStageArt(clearedStage, 0, ROW);
	Sleep(350);

	// 이전에 쌓여있던 키 입력 비우기
	while (_kbhit()) {
		const int k = _getch();
		if (k == 0 || k == 224) (void)_getch();
	}

	// 오른쪽 아트 하단에 Enter 안내 문구 출력
	setTextColor(Colors::YELLOW);
	gotoxy(frameX, ab_y + ROW + 1);
	if (isFinalStage) {
		writeConsoleText(L"  [ ALL CLEAR! PRESS ENTER FOR ENDING ]   ");
	}
	else {
		writeConsoleText(L"  [ STAGE " + to_wstring(clearedStage) + L" CLEAR! PRESS ENTER >> ]      ");
	}

	// 2) 완성된 건물 뒤에서 원형 노란 후광이 회전하며 Enter 입력 대기
	int haloFrame = 0;
	while (true) {
		const auto buffer = CutSceneArt::renderStageClearHalo(building, ROW, haloFrame);
		const auto lines = CutSceneArt::encodeHalfBlockLines(buffer, halfBlockWidth);
		for (int row = 0; row < static_cast<int>(lines.size()); ++row) {
			gotoxy(innerX, ab_y + row);
			writeConsoleText(lines[row]);
		}

		// 75ms 동안 15ms 간격으로 Enter 키 폴링
		for (int waited = 0; waited < 75; waited += 15) {
			if (_kbhit()) {
				const int key = _getch();
				if (key == 0 || key == 224) {
					(void)_getch(); // 방향키 등 확장키 소비
				}
				else if (key == '\r' || key == '\n') {
					// 하단 안내줄 정리 후 다음 스테이지(또는 엔딩)로 진행
					gotoxy(frameX, ab_y + ROW + 1);
					writeConsoleText(L"                                            ");
					showControls();
					return;
				}
			}
			Sleep(15);
		}
		++haloFrame;
	}
}

void DisplayManager::showEndingScreen(bool victory, int score, int lines, int animFrame, bool clearFirst) {
	if (clearFirst) {
		system("cls");
	}

	const auto scene = victory ? CutSceneArt::EndingSceneId::VICTORY : CutSceneArt::EndingSceneId::GAME_OVER;
	const auto buffer = CutSceneArt::renderEndingScene(scene, animFrame);
	const auto encoded = CutSceneArt::encodeHalfBlockLines(buffer, halfBlockWidth);

	// 0~28행: 108x29 전체화면 엔딩 일러스트 (29행은 결과 상태 바용으로 확보)
	const int drawRows = (std::min)(static_cast<int>(encoded.size()), CutSceneArt::OPENING_ROWS - 1);
	for (int row = 0; row < drawRows; ++row) {
		gotoxy(0, row);
		writeConsoleText(encoded[row]);
	}

	// 29행: 최종 점수 및 재시작/종료 안내 바
	gotoxy(0, CutSceneArt::OPENING_ROWS - 1);
	setTextColor(victory ? Colors::YELLOW : Colors::RED);
	wstring footer = victory
		? L"  [ VILLAGE RESTORED! ]  SCORE: "
		: L"  [ GAME OVER ]          SCORE: ";
	footer += to_wstring(score) + L"   LINES: " + to_wstring(lines) + L"   |   [R] RESTART   [ESC] QUIT";
	if (footer.size() < static_cast<size_t>(CutSceneArt::OPENING_COLS)) {
		footer.resize(CutSceneArt::OPENING_COLS, L' ');
	}
	writeConsoleText(footer + L"\x1b[0m");
}

void DisplayManager::showControls() {
	setTextColor(Colors::GRAY);
	gotoxy(ab_x - previewWidth, ab_y + ROW + 1);
	writeConsoleText(L"Arrows: move/rotate/drop  SPACE: hard drop  C: hold  S: Skip Stage  ESC: quit");
}

int DisplayManager::showKeys(int maxLevel) {
	system("cls");
	int in = 0;
	setTextColor(Colors::GRAY);
	const wstring ip[] = {
		L"┏━━━━━━━━━<GAME KEY>━━━━━━━━━┓",
		L"┃ UP   : Rotate Block        ┃",
		L"┃ DOWN : Move One-Step Down  ┃",
		L"┃ SPACE: Move Bottom Down    ┃",
		L"┃ LEFT : Move Left           ┃",
		L"┃ RIGHT: Move Right          ┃",
		L"┃ C    : Hold Block          ┃",
		L"┃ S    : Skip Stage          ┃",
		L"┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛"
	};

	int row = 11;
	for (const auto& line : ip) {
		gotoxy(39, row++);
		writeConsoleText(line);
		Sleep(10);
	}
	while (in < 1 || in > maxLevel) {
		gotoxy(41, 9);
		writeConsoleText(L"Select Start level[1-" + to_wstring(maxLevel) + L"]:        \b\b\b\b\b\b\b");
		cin >> in;
	}
	system("cls");
	return in;
}

void DisplayManager::showGameStat(const int level, const int score, const int lines) {
	showHUD(level, score, lines);
}



void DisplayManager::showNextBlockContainer(BlockType type, int level) {
	int i, j;
	const Colors color = blockColors[(static_cast<unsigned>(level) + 1) % 6];
	for (i = 1;i < 7;i++)
	{
		gotoxy(33, i);
		for (j = 0;j < 6;j++)
		{
			if (i == 1 || i == 6 || j == 0 || j == 5)
			{
				drawCell(color);
			}
			else {
				writeConsoleText(L"  ");
			}

		}
	}
}

void DisplayManager::eraseBlock(Block& block) {
	int r = block.getRow();
	int c = block.getCol();	
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (i + r >= 0 && i + r < Util::MAXBOARDROW && j + c < Util::MAXBOARDCOL) {
				gotoxyFromRC(r + i, c + j);
			}
		}
	}
}

void DisplayManager::showBlock(Block& block) {
	int r = block.getRow();
	int c = block.getCol();
	const auto& cells = block.getCells();

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			if (r + i >= 0 && cells[i][j] != nullptr) {
				gotoxyFromRC(r + i, c + j);
				drawCell(cells[i][j]);
			}
		}
	}
}

void DisplayManager::showCells(const array<array<CellPtr, Util::MAXBOARDCOL>, Util::MAXBOARDROW>& cellList) {

	for (int r = 0; r < Util::MAXBOARDROW; r++) {
		for (int c = 0; c < Util::MAXBOARDCOL; c++) {
			const auto& cell = cellList[r][c];
			if (cell != nullptr) {
				gotoxyFromRC(r, c); 

				drawCell(cell);
			}
			else {
				gotoxyFromRC(r, c);

				setTextColor(Colors::DARK_GRAY);
				writeConsoleText(L" .");
			}
		}
	}
}

void DisplayManager::drawCell(int color) {
	// cell의 경우 배경색을 변경
	writeConsoleText(L"\x1b[0;30;48;2;" + rgbToWstring(color) + L";53m \u2595\x1b[0m");
}

void DisplayManager::drawCell(Colors color) {
	drawCell(static_cast<int>(color));
}

void DisplayManager::drawCell(CellPtr cell) {
	if (cell == nullptr) {
		return;
	}
	drawCell(cell, cell->getColor());
}

void DisplayManager::drawCell(const CellPtr& cell, int backgroundColor) {
	if (cell->getIsThiefTargeted()) {
		// 도둑 셀 렌더링(##)
		writeConsoleText(L"\x1b[0;38;2;" + rgbToWstring(cell->getColor()) + L"m##\x1b[0m");
		return;
	}

	if (!cell->getIsReinforced()) {
		drawCell(backgroundColor);
		return;
	}
	// 강화 셀 렌더링(==)
	writeConsoleText(L"\x1b[0;30;48;2;" + rgbToWstring(backgroundColor) + L";53m==\x1b[0m");
}
