// When each frame starts. The controls are read as late as possible, so that
// the image on the screen always answers to what the player is doing now.
#ifndef PACE_H
#define PACE_H

#include <stdbool.h>

// Waits for the right moment, reads the controls and returns the seconds since the last frame.
float BeginFrame(void);
void EndFrame(void);            // Shows the frame and learns from how long it took.
void ForgetPace(void);          // After a long pause that says nothing about the speed of the device.

// How many images per second at most, or 0 to follow the screen. A limit that
// fits a whole number of times in the screen keeps its even rhythm. With any
// other one, also above what the screen shows, the game stops waiting for it.
#define MAX_FRAME_RATE 1000         // The fastest monitors of 2026.
void SetFrameLimit(int perSecond);
float GetWantedPeriod(void);        // Seconds that a frame may take.
int GetEvenImages(float period, int perSecond);    // Images of the screen for each frame, or 0 if they do not match.

// Seconds of work of a usual frame, and seconds between two images of the screen.
void ForgetFrameWork(void);       // Measures it again, after something changes how long it takes.
float GetFrameWork(void);
float GetScreenPeriod(void);

// The decisions, apart from the clock, so that they can be tested.
typedef struct Pace {
    float period;               // Seconds between two images of the screen.
    float work;                 // Seconds that a frame takes, on the safe side.
    float margin;               // Extra seconds for surprises. Grows after a late frame.
    int onTime, late;           // Frames in a row.
    int images;                 // How many images of a fast screen each frame stays, from 1.
    int least;                  // The fewest that the limit of the player allows, or 0.
    bool parallel;              // Too slow for one image at a time: the processor and the graphics card overlap.
} Pace;

void LearnPace(Pace *pace, float work, float interval);
// A browser does not tell how long the graphics card works, but the images that arrive late do.
float LearnLate(float late, float interval, float goal);     // The part of the last images that was late, from 0 to 1.
float GetLateWork(float late, float goal);                   // The seconds of work that this part means.
float GetPaceDelay(const Pace *pace);       // Seconds to wait after an image appears.
float GetSteadyTime(float elapsed, float period);

#endif
