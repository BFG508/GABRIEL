// This file replaces raylib's raudio.c in the build, with the few functions
// that the game uses. raylib would mix the sound in the moment when the browser
// asks for it, and one slow image would be heard as a crack. Here the game
// mixes it a little ahead.
#include "sound.h"

#include <stddef.h>

#include "raylib.h"

#define PIECE 512                   // Samples of each piece, 12 ms.
#define MOST_PIECES 16

extern int WebOpenSound(int rate);
extern int WebCountMissing(void);
extern void WebAddSound(const float *samples, int frames);
extern void WebCloseSound(void);

static bool ready, playing;
static AudioCallback fill;

void InitAudioDevice(void) { ready = true; }
bool IsAudioDeviceReady(void) { return ready; }
void SetAudioStreamBufferSizeDefault(int size) { (void)size; }

AudioStream LoadAudioStream(unsigned int sampleRate, unsigned int sampleSize, unsigned int channels) {
    ready = WebOpenSound((int)sampleRate) != 0;
    return (AudioStream){ .sampleRate = sampleRate, .sampleSize = sampleSize, .channels = channels };
}

void SetAudioStreamCallback(AudioStream stream, AudioCallback callback) { (void)stream; fill = callback; }
void PlayAudioStream(AudioStream stream) { (void)stream; playing = ready; }
void StopAudioStream(AudioStream stream) { (void)stream; playing = false; }
void UnloadAudioStream(AudioStream stream) { (void)stream; WebCloseSound(); }
void CloseAudioDevice(void) { ready = false; }

void FeedSound(void) {
    static float samples[PIECE * 2];
    if (!playing || fill == NULL) return;
    int missing = WebCountMissing();
    for (int i = 0; i < MOST_PIECES && missing > 0; i++, missing -= PIECE) {
        fill(samples, PIECE);
        WebAddSound(samples, PIECE);
    }
}
