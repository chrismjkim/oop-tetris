#pragma once

#include <memory>

enum class SoundCue {
    Start, Rotate, Hold, Lock, Drop, Heavy,
    Clear, ClearMany, ClearFour, Reinforced,
    Select, Offer, Choose, Chapter,
    ThiefWarn, Thief, GameOver, Victory, Count,
};

enum class RoundSound { Playing, Victory, Defeat };

class Sound {
public:
    static Sound& instance();
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;

    bool play(SoundCue cue, float pan = 0.f);
    void playLineClear(int count, bool downgradedReinforced);
    void beginRound();
    void updateRound(int stage, RoundSound state);
    void resetRound();
    void toggleMusic();

private:
    Sound();
    ~Sound();
    void updateMusic(double elapsedMs);
    struct Playback;
    std::unique_ptr<Playback> playback;
};
