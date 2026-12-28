// On-screen controls for phones and tablets.
#ifndef TOUCH_H
#define TOUCH_H

#include "input.h"

#define MAX_FINGERS 8

typedef struct Finger { int id; Vector2 position; } Finger;      // Virtual units.

// Works out what the fingers are doing. It does not read the device, so that it can be tested.
TouchState UpdateTouch(const Finger *fingers, int count, const Settings *settings, const Flight *flight, Vector2 tilt);
TouchState ReadTouch(const Settings *settings, const Flight *flight, Vector2 tilt);
// Where a perfect pilot would put the fingers. Returns how many, up to three.
int PlaceFingers(Finger *fingers, const PilotInput *wanted, const Settings *settings, const Flight *flight);
TouchState WatchTouch(const Settings *settings);        // Only pause and camera, while the autopilot flies.
float GetStickRadius(const Settings *settings);
void ResetTouch(void);
void DrawTouchControls(const Settings *settings, const Flight *flight);
// How much room the controls take at each side of the bottom, for the HUD.
float GetTouchMargin(const Settings *settings);

#endif
