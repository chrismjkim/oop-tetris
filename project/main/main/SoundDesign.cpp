#include "SoundDesign.h"
#include "SoundResources.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <array>
#include <cstring>

namespace {
constexpr std::array cueResources{
    IDR_SFX_START, IDR_SFX_ROTATE, IDR_SFX_HOLD, IDR_SFX_LOCK, IDR_SFX_DROP, IDR_SFX_HEAVY,
    IDR_SFX_CLEAR, IDR_SFX_CLEAR_MANY, IDR_SFX_CLEAR_FOUR, IDR_SFX_REINFORCED,
    IDR_SFX_SELECT, IDR_SFX_OFFER, IDR_SFX_CHOOSE, IDR_SFX_CHAPTER,
    IDR_SFX_THIEF_WARN, IDR_SFX_THIEF, IDR_SFX_GAME_OVER, IDR_SFX_VICTORY,
};
static_assert(cueResources.size() == static_cast<std::size_t>(SoundCue::Count));

template <typename T>
T readField(const BYTE* bytes)
{
    T value{};
    std::memcpy(&value, bytes, sizeof(value));
    return value;
}

SoundDesign::PcmView loadPcm(int id, uint16_t channels, uint32_t rate)
{
    if (!id) return {};
    const HRSRC resource = FindResource(nullptr, MAKEINTRESOURCE(id), RT_RCDATA);
    if (!resource) return {};

    const std::size_t size = SizeofResource(nullptr, resource);
    const auto* bytes = static_cast<const BYTE*>(LockResource(LoadResource(nullptr, resource)));
    if (!bytes || size < 12 || std::memcmp(bytes, "RIFF", 4)
        || std::memcmp(bytes + 8, "WAVE", 4)) return {};

    bool pcmFormat = false;
    const BYTE* audio = nullptr;
    std::size_t audioSize = 0;
    for (std::size_t offset = 12; size - offset >= 8;) {
        const auto* chunk = bytes + offset;
        const std::size_t length = readField<uint32_t>(chunk + 4);
        offset += 8;
        if (length > size - offset) return {};
        const auto* data = bytes + offset;
        if (!std::memcmp(chunk, "fmt ", 4) && length >= 16) {
            pcmFormat = readField<uint16_t>(data) == 1
                && readField<uint16_t>(data + 2) == channels
                && readField<uint32_t>(data + 4) == rate
                && readField<uint16_t>(data + 12) == channels * sizeof(int16_t)
                && readField<uint16_t>(data + 14) == 16;
        } else if (!std::memcmp(chunk, "data", 4)) {
            audio = data;
            audioSize = length;
        }

        offset += length;
        if (length % 2 && offset < size) ++offset;
    }

    if (!pcmFormat || !audio || audioSize == 0 || audioSize % (channels * sizeof(int16_t))) return {};
    return {audio, audioSize};
}

}

SoundDesign::PcmView SoundDesign::loadMusic(MusicTrack track)
{
    switch (track) {
    case MusicTrack::Village: return loadPcm(IDR_MUSIC_VILLAGE, musicChannels, musicSampleRate);
    case MusicTrack::Plaza: return loadPcm(IDR_MUSIC_PLAZA, musicChannels, musicSampleRate);
    case MusicTrack::ClockTower: return loadPcm(IDR_MUSIC_CLOCK, musicChannels, musicSampleRate);
    case MusicTrack::Palace: return loadPcm(IDR_MUSIC_PALACE, musicChannels, musicSampleRate);
    case MusicTrack::Silent: return {};
    }
    return {};
}

SoundDesign::PcmView SoundDesign::loadCue(SoundCue cue)
{
    const auto index = static_cast<std::size_t>(cue);
    if (index >= cueResources.size()) return {};
    return loadPcm(cueResources[index], 1, sampleRate);
}
