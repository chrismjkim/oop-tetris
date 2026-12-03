#include "Sound.h"
#include "SoundDesign.h"

#include <Windows.h>
#include <xaudio2.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>

struct Sound::Playback {
    HMODULE library = nullptr;
    IXAudio2* engine = nullptr;
    IXAudio2MasteringVoice* output = nullptr;
    IXAudio2SubmixVoice* stereo = nullptr;
    std::array<IXAudio2SourceVoice*, 12> voices{};
    std::array<SoundDesign::PcmView, static_cast<std::size_t>(SoundCue::Count)> clips{};
    std::array<unsigned int, static_cast<std::size_t>(SoundCue::Count)> variants{};
    bool ownsCom = false;

    std::array<SoundDesign::PcmView, static_cast<std::size_t>(MusicTrack::Silent)> music{};
    IXAudio2SourceVoice* musicVoice = nullptr;
    MusicTrack musicTrack = MusicTrack::Silent;
    MusicTrack playingTrack = MusicTrack::Silent;
    float musicGain = 0.f;
    bool musicMuted = false;
    bool endCuePlayed = false;
    std::chrono::steady_clock::time_point lastUpdate;

    void initialize()
    {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(com) && com != RPC_E_CHANGED_MODE) return;
        ownsCom = SUCCEEDED(com);

        library = LoadLibraryExW(L"xaudio2_9.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!library) return;
        const FARPROC exportAddress = GetProcAddress(library, "XAudio2Create");
        if (!exportAddress) return;
        using CreateEngine = HRESULT (WINAPI*)(IXAudio2**, UINT32, XAUDIO2_PROCESSOR);
        CreateEngine createEngine;
        static_assert(sizeof(createEngine) == sizeof(exportAddress));
        std::memcpy(&createEngine, &exportAddress, sizeof(createEngine));
        if (FAILED(createEngine(&engine, 0, XAUDIO2_DEFAULT_PROCESSOR))) return;
        if (FAILED(engine->CreateMasteringVoice(&output))) return;
        if (FAILED(engine->CreateSubmixVoice(&stereo, 2, SoundDesign::sampleRate))) return;
        stereo->SetVolume(0.72f);

        const WAVEFORMATEX format{
            WAVE_FORMAT_PCM, 1, SoundDesign::sampleRate,
            SoundDesign::sampleRate * sizeof(int16_t), sizeof(int16_t), 16, 0
        };
        XAUDIO2_SEND_DESCRIPTOR route{0, stereo};
        const XAUDIO2_VOICE_SENDS sends{1, &route};
        for (auto& voice : voices) {
            if (FAILED(engine->CreateSourceVoice(&voice, &format, 0, 1.25f, nullptr, &sends))) break;
            if (FAILED(voice->Start())) {
                voice->DestroyVoice();
                voice = nullptr;
                break;
            }
        }

        if (!voices.front()) return;
        for (std::size_t i = 0; i < clips.size(); ++i) {
            clips[i] = SoundDesign::loadCue(static_cast<SoundCue>(i));
        }

        for (std::size_t i = 0; i < music.size(); ++i) {
            music[i] = SoundDesign::loadMusic(static_cast<MusicTrack>(i));
        }
    }

    bool startMusic(MusicTrack track)
    {
        const auto& samples = music[static_cast<std::size_t>(track)];
        if (!samples.data) return false;

        const WAVEFORMATEX format{
            WAVE_FORMAT_PCM, SoundDesign::musicChannels, SoundDesign::musicSampleRate,
            SoundDesign::musicSampleRate * SoundDesign::musicChannels * sizeof(int16_t),
            SoundDesign::musicChannels * sizeof(int16_t), 16, 0
        };
        XAUDIO2_BUFFER loop{};
        loop.AudioBytes = static_cast<UINT32>(samples.size);
        loop.pAudioData = samples.data;
        loop.LoopCount = XAUDIO2_LOOP_INFINITE;
        if (FAILED(engine->CreateSourceVoice(&musicVoice, &format, XAUDIO2_VOICE_NOPITCH)) ||
            FAILED(musicVoice->SetVolume(0.f)) ||
            FAILED(musicVoice->SubmitSourceBuffer(&loop)) ||
            FAILED(musicVoice->Start())) {
            releaseMusic();
            return false;
        }
        playingTrack = track;
        return true;
    }

    void setMusicGain(float gain)
    {
        if (gain == musicGain) return;
        musicVoice->SetVolume(gain * .53f);
        musicGain = gain;
    }

    void releaseMusic()
    {
        if (musicVoice) musicVoice->DestroyVoice();
        musicVoice = nullptr;
        playingTrack = MusicTrack::Silent;
        musicGain = 0.f;
    }

    ~Playback()
    {
        releaseMusic();
        for (auto* voice : voices) if (voice) voice->DestroyVoice();
        if (stereo) stereo->DestroyVoice();
        if (output) output->DestroyVoice();
        if (engine) engine->Release();
        if (library) FreeLibrary(library);
        if (ownsCom) CoUninitialize();
    }
};

Sound& Sound::instance()
{
    static Sound sound;
    return sound;
}

Sound::Sound() : playback(std::make_unique<Playback>())
{
    playback->initialize();
}

Sound::~Sound() = default;

bool Sound::play(SoundCue cue, float pan)
{
    const auto cueIndex = static_cast<std::size_t>(cue);
    if (cueIndex >= playback->clips.size() || !playback->voices.front()) return false;
    const auto& pcm = playback->clips[cueIndex];
    if (!pcm.data) return false;
    XAUDIO2_BUFFER buffer{};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = static_cast<UINT32>(pcm.size);
    buffer.pAudioData = pcm.data;

    // Reserve half the pool for impacts and rewards during fast local play.
    const bool quiet = cue == SoundCue::Rotate || cue == SoundCue::Select ||
        cue == SoundCue::Lock || cue == SoundCue::Hold;
    const std::size_t quietVoices = playback->voices.size() / 2;
    const std::size_t limit = quiet ? quietVoices : playback->voices.size();
    for (std::size_t i = 0; i < limit; ++i) {
        const std::size_t index = quiet ? i : (i + quietVoices) % playback->voices.size();
        auto* voice = playback->voices[index];
        if (!voice) continue;
        XAUDIO2_VOICE_STATE state{};
        voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        if (state.BuffersQueued != 0) continue;

        constexpr std::array pitches{1.0f, .975f, 1.023f, .991f};
        constexpr std::array levels{1.0f, .94f, .98f, .96f};
        const bool varies = quiet || cue == SoundCue::Drop || cue == SoundCue::Heavy;
        const std::size_t variant = varies ? playback->variants[cueIndex]++ % pitches.size() : 0;
        const float position = std::clamp(pan, -1.f, 1.f);
        const float gains[]{std::sqrt((1.f - position) * 0.5f), std::sqrt((1.f + position) * 0.5f)};
        voice->SetFrequencyRatio(pitches[variant]);
        voice->SetVolume(levels[variant]);
        voice->SetOutputMatrix(playback->stereo, 1, 2, gains);
        return SUCCEEDED(voice->SubmitSourceBuffer(&buffer));
    }
    return false;
}

void Sound::playLineClear(int count, bool downgradedReinforced)
{
    if (count <= 0) return;
    play(count >= 4 ? SoundCue::ClearFour : count >= 2 ? SoundCue::ClearMany : SoundCue::Clear);
    if (downgradedReinforced) play(SoundCue::Reinforced);
}

void Sound::beginRound()
{
    playback->lastUpdate = std::chrono::steady_clock::now();
    playback->endCuePlayed = false;
}

void Sound::updateRound(int stage, RoundSound state)
{
    constexpr std::array tracks{
        MusicTrack::Village, MusicTrack::Plaza, MusicTrack::ClockTower, MusicTrack::Palace,
    };
    MusicTrack next = MusicTrack::Silent;
    if (state == RoundSound::Playing) {
        if (stage >= 0 && static_cast<std::size_t>(stage) < tracks.size()) {
            next = tracks[stage];
            if (playback->musicTrack != MusicTrack::Silent && playback->musicTrack != next) {
                play(SoundCue::Chapter);
            }
        }
    } else if (!playback->endCuePlayed) {
        play(state == RoundSound::Victory ? SoundCue::Victory : SoundCue::GameOver);
        playback->endCuePlayed = true;
    }
    playback->musicTrack = next;
    const auto now = std::chrono::steady_clock::now();
    const std::chrono::duration<double, std::milli> elapsed = now - playback->lastUpdate;
    playback->lastUpdate = now;
    updateMusic(elapsed.count());
}

void Sound::resetRound()
{
    for (auto* voice : playback->voices) {
        if (!voice) break;
        voice->Stop();
        voice->FlushSourceBuffers();
        voice->Start();
    }
    playback->musicTrack = MusicTrack::Silent;
    playback->releaseMusic();
}

void Sound::toggleMusic()
{
    playback->musicMuted = !playback->musicMuted;
}

void Sound::updateMusic(double elapsedMs)
{
    const auto requested = playback->musicTrack;
    const auto fadeStep = [&elapsedMs](double fadeMs) {
        return static_cast<float>(std::clamp(elapsedMs / fadeMs, 0.0, 1.0));
    };
    if (playback->musicVoice && requested != playback->playingTrack) {
        // Fade the ending before starting the independent cue from its first beat.
        const float step = fadeStep(requested == MusicTrack::Silent ? 340.0 : 170.0);
        playback->setMusicGain(std::clamp(playback->musicGain - step, 0.f, 1.f));
        if (playback->musicGain > 0.f) return;
        playback->releaseMusic();
        elapsedMs = 0.;
    }
    if (requested == MusicTrack::Silent) return;
    if (!playback->musicVoice && (playback->musicMuted || !playback->startMusic(requested))) return;

    const float step = fadeStep(playback->musicMuted ? 340.0 : 210.0);
    const float delta = playback->musicMuted ? -step : step;
    playback->setMusicGain(std::clamp(playback->musicGain + delta, 0.f, 1.f));
}
