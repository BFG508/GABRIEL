// A perfect flight that shows how it is done. The autopilot decides, and its
// decisions become keys, a stick or fingers that go through the same code as
// those of a player, so the screen shows exactly what the aircraft obeys.
//
// Its hands are those of a person: they react late, a key needs a moment to go
// down and up, a stick cannot jump, and a phone has only two thumbs.
#ifndef DEMO_H
#define DEMO_H

#include "autopilot.h"
#include "touch.h"

#define REACTION_STEPS 24           // 0.2 s of the physics from seeing to doing.
#define KEY_TIME 0.1f               // Seconds that a key stays down, and also up: five taps per second at most.
#define STICK_SPEED 8.0f            // From the middle to the edge in an eighth of a second.
#define THUMB_TRAVEL 0.12f          // Seconds from the slider to the brake on a phone.

enum { TAP_LEFT, TAP_RIGHT, TAP_CLIMB, TAP_DIVE, TAP_FASTER, TAP_SLOWER, TAP_BRAKE, TAP_COUNT };

typedef struct Demo {
    Autopilot pilot;
    InputDevice device;
    PilotInput plans[REACTION_STEPS];   // Decided, and not done yet.
    int step;
    float rest[TAP_COUNT];      // How long each finger still needs before it moves again.
    HeldKeys keys;
    KeyAxes axes;
    Vector2 debt;               // How much the keys still owe to the stick that the autopilot wants.
    HeldPad pad;
    Finger fingers[2];          // Two thumbs.
    int fingerCount;
    bool braking;               // The right thumb is on the brake, or on its way.
    float travel;
} Demo;

// The settings for this flight: the steering of a phone is always the stick, because nobody can see a tilt.
Settings GetDemoSettings(const Settings *settings);
// Flies the mission in advance with each style until one wins the gold medal
// without a penalty, and leaves the demo ready to repeat it. The physics always
// takes the same steps, so the real flight goes the same way. It restarts the mission.
bool RehearseDemo(Demo *demo, InputDevice device, const Settings *settings, Mission *mission, World *world, Flight *flight, AircraftId aircraft);
void ResetDemo(Demo *demo);         // Before the same flight again.
PilotInput StepDemo(Demo *demo, const Settings *settings, const Mission *mission, const World *world, const Flight *flight);
#define DEMO_HEIGHT 172.0f         // From the bottom of the screen.
// The keys or the gamepad. The controls of a phone are already on its screen.
void DrawDemoControls(const Demo *demo, const Settings *settings);

#endif
