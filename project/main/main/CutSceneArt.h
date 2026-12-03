#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace CutSceneArt {

inline constexpr int OPENING_COLS = 108;
inline constexpr int OPENING_ROWS = 30;
inline constexpr int STAGE_ART_COLS = 48; // artWidth(52) - 양쪽 벽(4)

enum class OpeningSceneId {
	METEOR = 0,         // 1컷: 소인국 마을 위로 떨어지는 운석 (자연재해)
	RUINED_VILLAGE = 1  // 2컷: 충격으로 파괴된 소인국 마을
};

enum class StageBuilding {
	FACTORY = 0,     // 1단계: 공장 (낮고 가로로 넓은 건물)
	FOUNTAIN = 1,    // 2단계: 분수대 (좌우는 낮고 중앙만 높아짐)
	CLOCK_TOWER = 2, // 3단계: 시계탑 (중앙이 더 높아짐)
	PALACE = 3       // 4단계: 왕궁 (전체적으로 크고 웅장한 분위기)
};

enum class EndingSceneId {
	VICTORY = 0,     // 4스테이지 클리어: 소인국 마을 재건 완료 파노라마
	GAME_OVER = 1    // 게임 오버: 재건 실패 폐허 컷
};

struct Rgb {
	uint8_t r, g, b;
	bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; }
	bool operator!=(const Rgb& o) const { return !(*this == o); }
};

struct PixelBuffer {
	int width;
	int height;
	std::vector<Rgb> pixels;

	PixelBuffer(int w, int h, Rgb fill);
	Rgb& at(int x, int y);
	const Rgb& at(int x, int y) const;
};

// 1-based 스테이지 번호(1~4) -> 복구 건물 4단계 매핑
StageBuilding buildingFromStage(int stage);

// 오프닝 컷신 (전체화면 108x30 -> 108x60 픽셀)
PixelBuffer renderOpeningScene(OpeningSceneId scene, int starFrame);

// 인게임 오른쪽 스테이지 복구 아트 (내부 48 x rows -> 48 x (rows*2) 픽셀)
// revealedRows: 아래에서부터 공개할 행 수 (0 ~ rows, 음수면 전체 공개)
PixelBuffer renderStageBuilding(StageBuilding building, int rows, int starFrame, int revealedRows = -1);

// 스테이지 클리어 연출: 100% 완성된 건물 뒤에 회전하는 원형 노란 후광
PixelBuffer renderStageClearHalo(StageBuilding building, int rows, int haloFrame);

// 게임 종료 화면 (전체화면 108x30 -> 108x60 픽셀, 승리 / 게임오버)
PixelBuffer renderEndingScene(EndingSceneId scene, int animFrame);

// 하프블록('▀', U+2580) ANSI 24-bit 인코더
// cellWidth: 콘솔에서 '▀' 1글자가 차지하는 칸 수 (Windows Terminal=1, 구형 한글 conhost=2)
std::vector<std::wstring> encodeHalfBlockLines(const PixelBuffer& buf, int cellWidth = 1);

} // namespace CutSceneArt
