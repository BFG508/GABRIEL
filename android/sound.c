// This file replaces raylib's raudio.c in the build and includes it unchanged,
// except for how the sound device closes. raylib 5.5 destroys its lock first and
// stops the device later. In between, the thread of the sound can still ask for
// the lock, and Android ends the game for that. Here the device closes first.
#define CloseAudioDevice CloseAudioDeviceTooEarly
#include "raudio.c"
#undef CloseAudioDevice

void CloseAudioDevice(void);

void CloseAudioDevice(void) {
    if (!AUDIO.System.isReady) return;
    ma_device_uninit(&AUDIO.System.device);     // Waits for the thread of the sound.
    ma_context_uninit(&AUDIO.System.context);
    ma_mutex_uninit(&AUDIO.System.lock);
    AUDIO.System.isReady = false;
    RL_FREE(AUDIO.System.pcmBuffer);
    AUDIO.System.pcmBuffer = NULL;
    AUDIO.System.pcmBufferSize = 0;
}
