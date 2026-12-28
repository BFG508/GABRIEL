// The image that the 3D scene is painted on before it reaches the screen. Its
// resolution can change at any time, while the interface always stays sharp.
#ifndef TARGET_H
#define TARGET_H

#include "raylib.h"

// `lines` is the height of the image, or 0 for the one of the screen, and `share` the part of it in use now.
// With 0 `samples` nothing smooths the edges, with 1 a filter does, and with more each pixel has several samples.
void BeginSceneTarget(int lines, float share, int samples);
void EndSceneTarget(void);
void UnloadTargets(void);

// A copy of the whole screen, to blend one screen of the menu into the next.
void TakeSnapshot(void);
bool HasSnapshot(void);
void DrawSnapshot(float alpha);

void WaitForGraphics(void);     // Returns when the graphics card has nothing left to do.

int GetGraphicsId(void);        // A number from 0 to 999999 that changes with the graphics card or its driver.

bool HasCheapSamples(void);             // On most phones, several samples for each pixel cost nearly nothing.
bool CanDrawOffscreen(void);           // False with a driver that is too old for the game.

#endif
