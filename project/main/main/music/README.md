# 스테이지 배경음악

| 스테이지 | 원본 제목 | 실행 파일 리소스 |
| --- | --- | --- |
| 마을 | Miniature Town at Night | `village.wav` |
| 광장 | Market Pursuit | `plaza.wav` |
| 시계탑 | Clockwork Hypnosis | `clock-tower.wav` |
| 궁전 | Royal Tension | `palace.wav` |

첨부 WAV의 전체 길이를 유지하고, 24 kHz 스테레오 16비트 PCM으로 변환했다. 곡 간 음량을 맞추고 반복 경계 양쪽에 5 ms 테이퍼를 적용했다. `SoundAssets.rc`가 네 WAV와 효과음을 실행 파일에 포함한다.

`Sound::instance()`가 배경음악과 효과음을 관리한다. 선택한 스테이지의 곡을 처음부터 재생하고, 다음 스테이지로 넘어갈 때 짧게 페이드한다. 게임 중 M 키로 배경음악을 켜고 끌 수 있다.
