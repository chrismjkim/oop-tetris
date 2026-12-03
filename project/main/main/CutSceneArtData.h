#pragma once

#include "CutSceneArt.h"

namespace CutSceneArtData {

inline constexpr int OPENING_H = 60;
inline constexpr int STAGE_H = 40;
inline constexpr int HALO_FRAME_COUNT = 12;
inline constexpr int VICTORY_FRAME_COUNT = 12;

// 문자 1개 -> RGB 색상 변환 (별빛 문자 '*', '+', '-', '\''는 starFrame에 따라 반짝임)
CutSceneArt::Rgb colorFromChar(char ch, int starFrame = 0, int x = 0, int y = 0);

// 1) 오프닝 컷신 (108글자 x 60줄)
extern const char* const OPENING_METEOR[OPENING_H];
extern const char* const OPENING_RUINED[OPENING_H];

// 2) 인게임 오른쪽 배경 및 복구 건물 4종 (48글자 x 40줄, '.'은 투명)
extern const char* const STAGE_SKY[STAGE_H];
extern const char* const STAGE_BUILDINGS[4][STAGE_H];

// 3) 스테이지 클리어 회전 노란 후광 (4건물 x 12프레임 x 40줄)
extern const char* const STAGE_CLEAR_HALO[4][HALO_FRAME_COUNT][STAGE_H];

// 4) 게임 종료 이미지 (108글자 x 60줄)
extern const char* const ENDING_VICTORY[VICTORY_FRAME_COUNT][OPENING_H];
extern const char* const ENDING_GAMEOVER[OPENING_H];

} // namespace CutSceneArtData
