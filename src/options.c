#include "options.h"

#include <math.h>

#include "core.h"
#include "pace.h"
#include "render.h"

#define QUICKEST_GOAL (1.0f / 120.0f)   // Above this, a better image is worth more than more images.
#define SLOWEST_GOAL (1.0f / 60.0f)
#define ROOM 0.50f                      // A flight is heavier than the scene of the title.

int ListFrameRates(int fastest, bool phone, int *rates) {
    static const int all[] = { 30, 60, 75, 90, 100, 120, 144, 165, 180, 200, 240, 300, 360, 480, 500, 540, 600, 750, MAX_FRAME_RATE };
    int count = 0;
    rates[count++] = 0;
    for (int i = 0; i < COUNT_OF(all); i++) if (!phone || all[i] <= fastest + 1) rates[count++] = all[i];
    return count;
}

int ListLines(int most, int *lines) {
    static const int all[] = { 4320, 2880, 2160, 1800, 1600, 1440, 1200, 1080, 900, 768, 720, 600, 540, 480, 360 };
    int count = 0;
    lines[count++] = 0;
    for (int i = 0; i < COUNT_OF(all); i++) if (all[i] < most) lines[count++] = all[i];
    return count;
}

int FindOption(const int *options, int count, int value) {
    for (int i = 0; i < count; i++) if (options[i] == value) return i;
    return 0;
}

bool ChooseQuality(const float *seconds, float period, int *quality) {
    // From the cheapest one, because a device without a graphics card needs seconds for each image.
    *quality = QUALITY_LOW;
    if (seconds[QUALITY_LOW] <= 0.0f) return false;
    if (seconds[QUALITY_LOW] > SLOWEST_GOAL * ROOM) return true;
    *quality = QUALITY_MEDIUM;
    if (seconds[QUALITY_MEDIUM] <= 0.0f) return false;
    float goal = ClampF(period, QUICKEST_GOAL, SLOWEST_GOAL) * ROOM;
    // On a fast screen, a good image at 60 is better than a poor one at 120.
    if (seconds[QUALITY_MEDIUM] > goal) goal = SLOWEST_GOAL * ROOM;
    if (seconds[QUALITY_MEDIUM] > goal) { *quality = QUALITY_LOW; return true; }
    while (*quality < QUALITY_ULTRA) {
        float next = seconds[*quality + 1];
        if (next <= 0.0f) { (*quality)++; return false; }
        if (next > goal) break;
        (*quality)++;
    }
    return true;
}

bool DidPixelsHelp(float workBefore, float shareBefore, float workNow, float shareNow) {
    float fewer = 1.0f - (shareNow * shareNow) / fmaxf(shareBefore * shareBefore, 0.0001f), saved = 1.0f - workNow / fmaxf(workBefore, 0.00001f);
    return saved > fewer * 0.35f;
}
