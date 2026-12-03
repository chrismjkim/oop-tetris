# 오프닝 · 스테이지 클리어 회전 후광 · 게임 종료 화면 통합 가이드

## 1. 전체 연출 흐름 요약

1. **오프닝 컷신 (전체화면 108×30)**
   * 로고(`showLogo`) 직후 `dm.showOpeningCutScene()`이 실행됩니다.
   * **1컷(운석 낙하)** → **2컷(파괴된 소인국 마을)**이 고정 일러스트 + 별빛 반짝임으로 재생되며, 아무 키나 누르면 즉시 스킵됩니다.
2. **인게임 복구 진행 (오른쪽 아트 박스 48×20)**
   * 스테이지별 목표 구간(`10 / 20 / 30 / 40` 누적 라인)에 맞춰 줄을 지울 때마다 아래에서부터 건물이 단계적으로 드러납니다.
   * **Stage 1 공장** → **Stage 2 분수대** → **Stage 3 시계탑** → **Stage 4 왕궁** 순으로 규모가 커지며, 플레이 중 약 240ms마다 밤하늘 별빛이 반짝입니다.
3. **1~4 스테이지 클리어 연출 (Pause → 회전 노란 후광 → Enter 진행)**
   * 목표 라인 달성 시 `GameManager::updateStageProgress()`가 게임을 일시정지(`bm.Pause()`)하고 `dm.showStageClearHalo(clearedStage, isFinalStage)`를 호출합니다.
   * **완성된 건물(100%)**을 먼저 350ms 동안 정지 상태로 보여준 뒤, 건물 뒤쪽에서 **원형 노란 후광(황금 링 + 8방향 회전 광선 + 공전 빛망울 6개)**이 75ms 간격으로 회전합니다.
   * 하단에 `[ STAGE N CLEAR! PRESS ENTER >> ]` (4스테이지 완료 시 `[ ALL CLEAR! PRESS ENTER FOR ENDING ]`) 안내가 뜨며, **Enter 키**를 누르면 다음 스테이지(또는 엔딩 화면)로 전환됩니다.
4. **게임 종료 이미지 (전체화면 108×30)**
   * **승리 엔딩 (`VICTORY`)**: 4스테이지 왕궁 완공 후 `Enter`를 누르면 공장·분수대·시계탑·왕궁·소인국 마을이 한 화면에 복구된 파노라마와 회전하는 황금 후광이 출력됩니다.
   * **게임 오버 (`GAME_OVER`)**: 블록이 상단을 초과해 패배하면 붉은 밤하늘 아래 폐허와 꺼져가는 잔광 일러스트가 출력됩니다.
   * 두 화면 모두 최하단(29행)에 최종 `SCORE`, `LINES`와 `[R] RESTART   [ESC] QUIT` 안내가 표시되며, 대기 중에도 별빛과 후광이 계속 살아 움직입니다.

## 2. 파일별 추가·수정 내역

| 파일명 | 상태 | 주요 변경 내용 |
| :--- | :--- | :--- |
| `CutSceneArt.h` | 수정 | `EndingSceneId`, `renderStageClearHalo()`, `renderEndingScene()` 선언 추가 |
| `CutSceneArt.cpp` | **신규 추가** | 오프닝 2컷, 스테이지 건물 4종, `drawRotatingGoldenHalo()` 회전 원형 노란 후광, 승리 파노라마/게임오버 종료 일러스트, 하프블록 인코더 구현 |
| `CutScene.h` | 수정 | `OpeningCutScenes` 2컷 시퀀스 정의 |
| `DisplayManager.h` | 수정 | `showOpeningCutScene()`, `updateStageArt()`, `showStageClearHalo()`, `showEndingScreen()`, `detectHalfBlockWidth()` 선언 추가 |
| `DisplayManager.cpp` | 수정 | UTF-8/VT/자동줄바꿈 방지, 전각 `▀` 폭 감지, 클리어 회전 후광(Enter 대기) 루프, 전체화면 종료 이미지 및 하단 결과 바 출력 구현 |
| `GameManager.h` | 수정 | `starTick`, `starFrame`, `endingTick`, `endingFrame`, `endingShown` 및 `getRevealedArtRows()` 선언 추가 |
| `GameManager.cpp` | 수정 | 오프닝 호출, 누적 라인 기준 스테이지별 공개 행 계산, `updateStageProgress()` 클리어 Pause+후광 연동, `Update()` 종료 화면 렌더링·애니메이션·재시작 연동 |
| `main.vcxproj` / `.filters` | 수정 | `CutSceneArt.cpp` 컴파일 대상 자동 등록 |

## 3. 핵심 함수 동작 상세

* **`CutSceneArt::drawRotatingGoldenHalo(buf, cx, cy, baseRadius, haloFrame, clip)`**
  * `haloFrame`마다 각도를 15°(`PI / 12`)씩 증가시켜 24프레임당 1회전하는 황금 원형 링, 8갈래 방사형 광선, 공전 빛망울 6개를 건물 뒤쪽 레이어에 합성합니다.
* **`DisplayManager::showStageClearHalo(int clearedStage, bool isFinalStage)`**
  * 100% 완성 건물 출력 → `Sleep(350)` 짧은 Pause → 이전 키 버퍼 비우기 → 회전 후광 루프(75ms/프레임, 15ms 단위 `_kbhit()` 폴링) → 방향키 등 오입력 무시 후 `'\r'`/`'\n'`(Enter) 입력 시에만 복귀합니다.
* **`GameManager::getRevealedArtRows()`**
  * 누적 라인 기반(`StageManager::checkStageCleared`) 구조에 맞춰 `(lines - prevTarget) / (currTarget - prevTarget)` 비율로 현재 스테이지의 공개 행 수(`0 ~ 20`)를 계산합니다.
* **`GameManager::Update()` 종료 상태 처리**
  * `gameOver || gameCleared` 진입 시 최초 1회 `system("cls")`와 함께 `showEndingScreen()`을 호출하고, 이후 4틱(120ms)마다 `endingFrame`을 증가시켜 종료 화면의 별빛과 후광을 부드럽게 갱신합니다. `R` 입력 시 `restartGame()`으로 새 게임을 시작합니다.

## 4. 빌드 및 실행 안내
* **Visual Studio**: `main.vcxproj`와 `main.vcxproj.filters`에 `CutSceneArt.cpp`가 이미 등록되어 있으므로 압축 해제 후 바로 빌드(`C++20`, `/utf-8`)할 수 있습니다.
* **권장 콘솔 환경**: **Windows Terminal** (`Cascadia Mono` 또는 `Consolas`, 창 크기 **108×30 이상**). 구형 한글 콘솔에서도 `detectHalfBlockWidth()`가 2칸 폭을 자동 감지해 깨짐 없이 출력합니다.
