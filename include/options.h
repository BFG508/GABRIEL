// What the settings offer on each device, and how the Balanced quality is chosen.
#ifndef OPTIONS_H
#define OPTIONS_H

#include <stdbool.h>

#define MAX_OPTIONS 24

// Images per second to choose from. The first one is 0, to follow the screen. A
// phone never shows more than its screen, and a computer always offers all of them.
int ListFrameRates(int fastest, bool phone, int *rates);
// Lines of the image to choose from, always fewer than `most`. The first one is 0, for the largest size.
int ListLines(int most, int *lines);
int FindOption(const int *options, int count, int value);      // 0 when it is not there.

// Decides from the seconds that the scene takes in each quality, with 0 for the
// ones not measured yet. Returns false while it needs one more, left in `quality`.
bool ChooseQuality(const float *seconds, float period, int *quality);

// Whether painting fewer pixels made the frames cheaper. On many phones and in every
// emulator the processor is the slow part, and then a blurred image wins nothing.
bool DidPixelsHelp(float workBefore, float shareBefore, float workNow, float shareNow);

#endif
