# 효과음 출처

Kenney의 [Interface Sounds](https://kenney.nl/assets/interface-sounds), [Impact Sounds](https://kenney.nl/assets/impact-sounds), [Digital Audio](https://kenney.nl/assets/digital-audio)는 모두 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)으로 공개되어 있습니다.

| 게임 내 효과음 | 사용한 원본 |
| --- | --- |
| rotate.wav, select.wav | Interface Sounds의 tick_002.ogg |
| lock.wav | Impact Sounds의 impactWood_light_002.ogg, Interface Sounds의 tick_002.ogg |
| hard-drop.wav | Impact Sounds의 impactWood_medium_003.ogg, impactMetal_light_001.ogg |
| heavy-drop.wav | Impact Sounds의 impactWood_heavy_001.ogg, impactWood_medium_003.ogg, impactMetal_light_001.ogg |
| clear.wav, clear-multiple.wav, clear-four.wav | Digital Audio의 phaserUp4.ogg와 이 프로젝트용으로 만든 전자음 |
| augment.wav | Digital Audio의 threeTone2.ogg와 이 프로젝트용으로 만든 전자음 |
| hold.wav | Impact Sounds의 impactWood_light_004.ogg와 슬라이드 소리 |
| hard-drop.wav, heavy-drop.wav의 돌 타격 레이어 | Impact Sounds의 impactMining_001.ogg |
| reinforced.wav, thief-warning.wav의 금속판 레이어 | Impact Sounds의 impactPlate_light_002.ogg |

원본은 [Open Game SFX Index의 미러](https://github.com/Mcamento8/open-game-sfx-index/tree/34bbe8b525b5ceff3804915ea745532af11f6055/audio)에서 받았습니다. 필요한 구간을 자르고 필터와 음량을 조정해 합성음과 섞었습니다.

이 폴더에는 믹싱을 마친 48 kHz 모노 16비트 PCM WAV 18종을 저장합니다. 빌드 시 실행 파일에 포함되며, `SoundDesign.cpp`에서 바로 읽어 재생합니다. 효과음을 교체하려면 같은 이름과 형식으로 저장한 뒤 Visual Studio 프로젝트를 다시 빌드하세요.
