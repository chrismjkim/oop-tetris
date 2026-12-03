#include "CutSceneArt.h"
#include "CutSceneArtData.h"

#include <algorithm>
#include <cstring>

namespace CutSceneArt {

namespace {

int wrapMod(int value, int period) {
	int m = value % period;
	return (m < 0) ? (m + period) : m;
}

// 문자열 배열("" 사이 문자)을 PixelBuffer로 단순 변환
PixelBuffer fromCharArray(const char* const* rows, int width, int height, int starFrame) {
	PixelBuffer buf(width, height, Rgb{ 8, 9, 16 });
	for (int y = 0; y < height; ++y) {
		const char* line = rows[y];
		const int len = static_cast<int>(std::strlen(line));
		const int copyW = (std::min)(width, len);
		for (int x = 0; x < copyW; ++x) {
			buf.at(x, y) = CutSceneArtData::colorFromChar(line[x], starFrame, x, y);
		}
	}
	return buf;
}

// 문자열 배열 오버레이('.'은 투명)를 y >= minY 영역에만 덮어쓰기 (줄 클리어 단계 공개용)
void overlayCharArrayFromY(PixelBuffer& dst, const char* const* rows, int height, int minY) {
	for (int y = (std::max)(0, minY); y < height && y < dst.height; ++y) {
		const char* line = rows[y];
		const int len = static_cast<int>(std::strlen(line));
		const int copyW = (std::min)(dst.width, len);
		for (int x = 0; x < copyW; ++x) {
			const char ch = line[x];
			if (ch != '.') {
				dst.at(x, y) = CutSceneArtData::colorFromChar(ch, 0, x, y);
			}
		}
	}
}

void appendAnsiW(std::wstring& out, bool isFg, Rgb c) {
	out += (isFg ? L"\x1b[38;2;" : L"\x1b[48;2;");
	out += std::to_wstring(c.r);
	out += L';';
	out += std::to_wstring(c.g);
	out += L';';
	out += std::to_wstring(c.b);
	out += L'm';
}

Rgb avgColor(Rgb a, Rgb b) {
	return {
		static_cast<uint8_t>((static_cast<int>(a.r) + b.r) / 2),
		static_cast<uint8_t>((static_cast<int>(a.g) + b.g) / 2),
		static_cast<uint8_t>((static_cast<int>(a.b) + b.b) / 2),
	};
}

} // namespace

PixelBuffer::PixelBuffer(int w, int h, Rgb fill)
	: width(w), height(h), pixels(static_cast<size_t>(w * h), fill) {}

Rgb& PixelBuffer::at(int x, int y) {
	return pixels[static_cast<size_t>(y * width + x)];
}

const Rgb& PixelBuffer::at(int x, int y) const {
	return pixels[static_cast<size_t>(y * width + x)];
}

StageBuilding buildingFromStage(int stage) {
	if (stage <= 1) return StageBuilding::FACTORY;
	if (stage == 2) return StageBuilding::FOUNTAIN;
	if (stage == 3) return StageBuilding::CLOCK_TOWER;
	return StageBuilding::PALACE;
}

// 1) 오프닝 컷신: "" 문자열 배열에서 단순 불러오기
PixelBuffer renderOpeningScene(OpeningSceneId scene, int starFrame) {
	const char* const* art = (scene == OpeningSceneId::METEOR)
		? CutSceneArtData::OPENING_METEOR
		: CutSceneArtData::OPENING_RUINED;
	return fromCharArray(art, OPENING_COLS, CutSceneArtData::OPENING_H, starFrame);
}

// 2) 인게임 스테이지 복구 아트: 하늘 "" 배열 + 건물 "" 배열을 하단부터 단계 공개
PixelBuffer renderStageBuilding(StageBuilding building, int rows, int starFrame, int revealedRows) {
	PixelBuffer buf = fromCharArray(CutSceneArtData::STAGE_SKY, STAGE_ART_COLS, CutSceneArtData::STAGE_H, starFrame);
	const int effectiveRows = (rows > 0) ? rows : (CutSceneArtData::STAGE_H / 2);
	const int clampedRows = (revealedRows < 0) ? effectiveRows : std::clamp(revealedRows, 0, effectiveRows);
	if (clampedRows > 0) {
		const int revealTopY = buf.height - clampedRows * 2;
		const int bIdx = std::clamp(static_cast<int>(building), 0, 3);
		overlayCharArrayFromY(buf, CutSceneArtData::STAGE_BUILDINGS[bIdx], CutSceneArtData::STAGE_H, revealTopY);
	}
	return buf;
}

// 3) 스테이지 클리어 회전 노란 후광: 12프레임 "" 문자열 배열에서 단순 불러오기
PixelBuffer renderStageClearHalo(StageBuilding building, int /*rows*/, int haloFrame) {
	const int bIdx = std::clamp(static_cast<int>(building), 0, 3);
	const int f = wrapMod(haloFrame, CutSceneArtData::HALO_FRAME_COUNT);
	return fromCharArray(CutSceneArtData::STAGE_CLEAR_HALO[bIdx][f], STAGE_ART_COLS, CutSceneArtData::STAGE_H, haloFrame / 2);
}

// 4) 게임 종료 화면 (승리 / 게임오버): "" 문자열 배열에서 단순 불러오기
PixelBuffer renderEndingScene(EndingSceneId scene, int animFrame) {
	if (scene == EndingSceneId::VICTORY) {
		const int f = wrapMod(animFrame, CutSceneArtData::VICTORY_FRAME_COUNT);
		return fromCharArray(CutSceneArtData::ENDING_VICTORY[f], OPENING_COLS, CutSceneArtData::OPENING_H, animFrame / 2);
	}
	return fromCharArray(CutSceneArtData::ENDING_GAMEOVER, OPENING_COLS, CutSceneArtData::OPENING_H, animFrame / 2);
}

// 5) 하프블록('▀', U+2580) ANSI 24-bit 단순 출력 인코더
std::vector<std::wstring> encodeHalfBlockLines(const PixelBuffer& buf, int cellWidth) {
	const int stepX = (cellWidth >= 2) ? 2 : 1;
	const int rows = buf.height / 2;
	std::vector<std::wstring> lines;
	lines.reserve(static_cast<size_t>(rows));

	for (int row = 0; row < rows; ++row) {
		const int yTop = row * 2;
		const int yBot = yTop + 1;
		std::wstring line;
		line.reserve(static_cast<size_t>((buf.width / stepX) * 18));

		bool hasFg = false;
		bool hasBg = false;
		Rgb prevFg{};
		Rgb prevBg{};

		for (int x = 0; x < buf.width; x += stepX) {
			Rgb fg = buf.at(x, yTop);
			Rgb bg = buf.at(x, yBot);
			if (stepX == 2 && x + 1 < buf.width) {
				fg = avgColor(fg, buf.at(x + 1, yTop));
				bg = avgColor(bg, buf.at(x + 1, yBot));
			}
			if (!hasFg || fg != prevFg) {
				appendAnsiW(line, true, fg);
				prevFg = fg;
				hasFg = true;
			}
			if (!hasBg || bg != prevBg) {
				appendAnsiW(line, false, bg);
				prevBg = bg;
				hasBg = true;
			}
			line.push_back(L'\u2580'); // '▀' (상단 = 전경색, 하단 = 배경색)
		}
		line += L"\x1b[0m";
		lines.push_back(std::move(line));
	}
	return lines;
}

} // namespace CutSceneArt
