// Flight instruments and mission information, drawn over the 3D view.
#ifndef HUD_H
#define HUD_H

#include "cameras.h"
#include "mission.h"
#include "profile.h"

typedef struct HudView {
    const Flight *flight;
    const Mission *mission;
    const World *world;
    const Settings *settings;
    Camera3D camera;
    bool touch;                 // Leaves room for the on-screen controls.
    float touchMargin;
    float corner;               // Height of what the lower left corner shows, or 0.
} HudView;

void DrawHud(const HudView *view);
void ShowMessage(const char *text, Color color);    // A short note in the middle of the screen.
void UpdateMessages(float dt);
void ClearMessages(void);
const char *FormatTime(float seconds);
const char *FormatDistance(float meters, int units);
float ConvertSpeed(float metersPerSecond, int units);
float ConvertAltitude(float meters, int units);

#endif
