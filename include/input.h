// Reads the keyboard, the mouse, gamepads and touch, and turns them into the
// same few actions, so that every screen works with all of them.
#ifndef INPUT_H
#define INPUT_H

#include "profile.h"
#include "flight.h"

typedef enum InputDevice { DEVICE_KEYBOARD, DEVICE_GAMEPAD, DEVICE_TOUCH } InputDevice;

// A key that is held down: it acts at once, waits a little, and then repeats
// faster and faster.
typedef struct KeyRepeat { float held, next; } KeyRepeat;
int StepKeyRepeat(KeyRepeat *repeat, bool down, float dt);      // How many times it acts now.

// What the player is using now. A computer never answers DEVICE_TOUCH.
typedef struct DeviceUse { bool finger, pad, key, mouse; } DeviceUse;
InputDevice ChooseDevice(InputDevice now, bool phone, bool padConnected, DeviceUse use);
// What flies the aircraft. On a phone, a gamepad takes over as soon as it is
// connected, and the touch controls go away. They come back when it leaves, or
// when a finger stays on the screen for a moment.
#define FINGER_HOLD 1.0f            // Seconds.
InputDevice ChooseFlightDevice(InputDevice now, bool phone, bool padConnected, bool padUsed, float fingerHeld, InputDevice menus);
bool ShowsTouchControls(bool phone, InputDevice now);       // Phones only, unless a gamepad flies.
bool ShowsControlHints(bool phone, InputDevice now);        // A phone never shows keys.

// A press waits here for the next step of the physics, and then acts only once.
// A fast screen has frames without any step, and a slow one has several.
typedef struct PressLatch { bool gear, flaps; } PressLatch;
void HoldPresses(PressLatch *latch, const PilotInput *pilot);
void TakePresses(PressLatch *latch, PilotInput *pilot);

typedef struct MenuInput {
    int moveX, moveY;           // -1, 0 or 1, with repetition.
    bool confirm, back;
    Vector2 pointer;            // Virtual units.
    bool pointerVisible;        // False while a gamepad or the keyboard is in use.
    bool pressed, released, down;
    float wheel;
    int page;                   // -1 or 1 to turn a page: Q and E, Page Up and Page Down, or the bumpers.
    Vector2 turn;               // Turns what is on show: WASD, or the right stick.
    float zoom;                 // Comes nearer if it is positive: E and Q, the triggers, or two fingers.
    bool pinching;
    int erase;                  // Characters to delete.
    char typed[16];             // Text typed on a physical keyboard.
} MenuInput;

// What is held down on the keyboard and on the gamepad. The perfect flight fills
// them too, so that its aircraft obeys exactly what a player would press.
typedef struct HeldKeys { bool left, right, climb, dive, rudderLeft, rudderRight, faster, slower, brake, flaps, gear; } HeldKeys;
typedef struct HeldPad {
    Vector2 stick;              // Before the curve that makes it precise near the center.
    float faster, slower;       // Triggers, 0..1.
    bool rudderLeft, rudderRight, brake, flaps, gear;
} HeldPad;
typedef struct KeyAxes { Vector3 lean; HeldKeys before; } KeyAxes;     // Keys lean the stick little by little.

PilotInput PressKeys(KeyAxes *axes, const HeldKeys *held, float dt);
PilotInput PressPad(const HeldPad *held, const HeldPad *before);
void TunePilot(PilotInput *pilot, const Settings *settings);            // Sensitivity and direction of the stick.
float CurveStick(float value);
float UncurveStick(float value);    // Where the stick must be to give this value.

typedef struct FlightInput {
    PilotInput pilot;
    Vector2 look;
    bool pause, restart, camera, help;
    bool anyControl;            // Something was touched: starts the mission.
} FlightInput;

// What the on-screen controls report. Filled in by touch.c.
typedef struct TouchState {
    bool active;
    PilotInput pilot;
    Vector2 look;
    bool pause, camera, any;
} TouchState;

void UpdateInput(float dt);
InputDevice GetInputDevice(void);           // In the menus.
InputDevice GetFlightDevice(void);          // In the air.
bool IsGamepadConnected(void);
MenuInput GetMenuInput(float dt);
FlightInput GetFlightInput(const Settings *settings, const TouchState *touch, float dt);
void VibrateGamepad(float strength, float seconds);

#endif
