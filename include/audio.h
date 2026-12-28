// All sound is synthesized while the game runs: there are no audio files.
#ifndef AUDIO_H
#define AUDIO_H

#include "flight.h"

#define AUDIO_RATE 44100

typedef enum SoundId {
    SOUND_MOVE, SOUND_CONFIRM, SOUND_BACK, SOUND_TYPE, SOUND_ERASE,
    SOUND_RING, SOUND_CHECKPOINT, SOUND_CLIP, SOUND_WIN, SOUND_LOSE,
    SOUND_CRASH, SOUND_SPLASH, SOUND_TOUCHDOWN, SOUND_SWITCH, SOUND_WARNING,
    SOUND_BURNER, SOUND_DEPART,
    SOUND_COUNT
} SoundId;

// The end of a mission has two: one while you write your name and one with the score. A lost mission has its own.
typedef enum MusicId { MUSIC_NONE, MUSIC_MENU, MUSIC_FLIGHT, MUSIC_FINISH, MUSIC_SCORE, MUSIC_LOST, MUSIC_COUNT } MusicId;

void InitAudio(void);
void ShutdownAudio(void);
void PlaySoundEffect(SoundId id);
void PlayMusic(MusicId id);                 // Fades from the current track.
void SetAudioVolumes(float music, float effects, float engine);
// Call every frame. NULL silences the aircraft.
void SetFlightAudio(const Flight *flight, bool inCockpit);
// The sound of the place, from 0 to 1 each.
void SetWeatherAudio(float rain, float wind);
void SetAudioPaused(bool paused);

// Fills interleaved stereo samples. The device calls it, and so do the tests.
void MixAudio(float *output, int frames);

#endif
