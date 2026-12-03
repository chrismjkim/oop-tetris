#pragma once

#include "Sound.h"
#include <cstddef>
#include <cstdint>

enum class MusicTrack { Village, Plaza, ClockTower, Palace, Silent };

namespace SoundDesign {
    constexpr int sampleRate = 48000;
    constexpr int musicSampleRate = 24000;
    constexpr int musicChannels = 2;

    struct PcmView {
        const uint8_t* data = nullptr;
        std::size_t size = 0;
    };

    PcmView loadMusic(MusicTrack track);
    PcmView loadCue(SoundCue cue);
}
