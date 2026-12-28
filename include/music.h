// The soundtrack: three quiet pieces played by a small built-in synthesizer.
// They are a background. The aircraft and the effects always come first.
#ifndef MUSIC_H
#define MUSIC_H

#include "audio.h"

// Adds one stereo sample of the wanted piece: what sounds near, and what goes to
// the echo of the room. Called by the audio thread.
void MixMusic(MusicId wanted, float near[2], float room[2]);

#endif
