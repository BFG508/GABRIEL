#include "input.h"

#include <math.h>
#include <string.h>

#include "canvas.h"
#include "platform.h"

#define MAX_GAMEPADS 4
#define STICK_DEAD_ZONE 0.14f

#if !defined(FIRST_DEVICE)
    #if defined(PLATFORM_ANDROID)
        #define FIRST_DEVICE DEVICE_TOUCH
    #else
        #define FIRST_DEVICE DEVICE_KEYBOARD
    #endif
#endif

static InputDevice device = FIRST_DEVICE;
static InputDevice flightDevice = FIRST_DEVICE;
static float fingerHeld;
static int gamepad = -1;
static KeyRepeat repeatX, repeatY, repeatErase;
static int lastX, lastY;
static Vector2 lastMouse;
static bool mouseMoved;

int StepKeyRepeat(KeyRepeat *repeat, bool down, float dt) {
    if (!down) {
        *repeat = (KeyRepeat){ 0 };
        return 0;
    }
    if (repeat->held <= 0.0f) {
        repeat->held = 1.0e-6f;
        repeat->next = 0.40f;
        return 1;
    }
    int count = 0;
    repeat->held += dt;
    while (repeat->held >= repeat->next && count < 4) {
        // From 11 to 40 times per second in one second and a half.
        repeat->next += Lerp(0.090f, 0.025f, Saturate((repeat->next - 0.40f) / 1.5f));
        count++;
    }
    if (count == 4) repeat->next = repeat->held + 0.025f;
    return count;
}

InputDevice ChooseDevice(InputDevice now, bool phone, bool padConnected, DeviceUse use) {
    if (phone && use.finger) return DEVICE_TOUCH;
    if (use.pad) return DEVICE_GAMEPAD;
    if (use.key) return DEVICE_KEYBOARD;
    if (phone) return now == DEVICE_GAMEPAD && !padConnected ? DEVICE_TOUCH : now;
    return use.mouse || now == DEVICE_TOUCH || !padConnected ? DEVICE_KEYBOARD : now;
}

InputDevice ChooseFlightDevice(InputDevice now, bool phone, bool padConnected, bool padUsed, float held, InputDevice menus) {
    if (!phone) return menus;
    if (!padConnected) return DEVICE_TOUCH;
    if (padUsed) return DEVICE_GAMEPAD;
    return held > FINGER_HOLD ? DEVICE_TOUCH : now;
}

bool ShowsTouchControls(bool phone, InputDevice now) { return phone && now != DEVICE_GAMEPAD; }
bool ShowsControlHints(bool phone, InputDevice now) { return !phone || now == DEVICE_GAMEPAD; }

void HoldPresses(PressLatch *latch, const PilotInput *pilot) {
    latch->gear = latch->gear || pilot->toggleGear;
    latch->flaps = latch->flaps || pilot->toggleFlaps;
}

void TakePresses(PressLatch *latch, PilotInput *pilot) {
    pilot->toggleGear = latch->gear;
    pilot->toggleFlaps = latch->flaps;
    *latch = (PressLatch){ 0 };
}

// --- From the hands to the aircraft ----------------------------------------

// A soft curve: precise near the center, full at the edge.
float CurveStick(float value) {
    float size = Saturate((fabsf(value) - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE));
    return copysignf(size * (0.45f + 0.55f * size), value);
}

float UncurveStick(float value) {
    float wanted = Saturate(fabsf(value));
    if (wanted <= 0.0f) return 0.0f;
    float size = (sqrtf(0.45f * 0.45f + 4.0f * 0.55f * wanted) - 0.45f) / (2.0f * 0.55f);
    return copysignf(STICK_DEAD_ZONE + size * (1.0f - STICK_DEAD_ZONE), value);
}

PilotInput PressKeys(KeyAxes *axes, const HeldKeys *held, float dt) {
    float roll = (float)(held->right - held->left), pitch = (float)(held->climb - held->dive), yaw = (float)(held->rudderRight - held->rudderLeft);
    const float speed = 7.0f * dt;
    axes->lean.x = Approach(axes->lean.x, roll, roll * axes->lean.x < 0.0f || roll == 0.0f ? speed * 1.8f : speed);
    axes->lean.y = Approach(axes->lean.y, pitch, pitch * axes->lean.y < 0.0f || pitch == 0.0f ? speed * 1.8f : speed);
    axes->lean.z = Approach(axes->lean.z, yaw, speed * 1.4f);
    PilotInput pilot = { .roll = axes->lean.x, .pitch = axes->lean.y, .yaw = axes->lean.z, .throttleChange = (float)(held->faster - held->slower), .throttleSet = -1.0f,
                         .brake = held->brake, .toggleFlaps = held->flaps && !axes->before.flaps, .toggleGear = held->gear && !axes->before.gear };
    axes->before = *held;
    return pilot;
}

PilotInput PressPad(const HeldPad *held, const HeldPad *before) {
    return (PilotInput){ .roll = CurveStick(held->stick.x), .pitch = CurveStick(held->stick.y), .yaw = (float)(held->rudderRight - held->rudderLeft),  // Pulling the stick back climbs.
                         .throttleChange = held->faster - held->slower, .throttleSet = -1.0f, .brake = held->brake,
                         .toggleFlaps = held->flaps && !before->flaps, .toggleGear = held->gear && !before->gear };
}

void TunePilot(PilotInput *pilot, const Settings *settings) {
    pilot->roll = ClampF(pilot->roll * settings->sensitivity, -1.0f, 1.0f);
    pilot->pitch = ClampF(pilot->pitch * settings->sensitivity * (settings->invertPitch ? -1.0f : 1.0f), -1.0f, 1.0f);
    pilot->yaw = ClampF(pilot->yaw, -1.0f, 1.0f);
    pilot->throttleChange = ClampF(pilot->throttleChange, -1.0f, 1.0f);
}

// --- Gamepad ---------------------------------------------------------------

static bool Pad(int button) { return gamepad >= 0 && IsGamepadButtonDown(gamepad, button); }
static bool PadPressed(int button) { return gamepad >= 0 && IsGamepadButtonPressed(gamepad, button); }

static float PadAxis(int axis) { return gamepad < 0 || axis >= GetGamepadAxisCount(gamepad) ? 0.0f : CurveStick(GetGamepadAxisMovement(gamepad, axis)); }

// Triggers rest at -1.
static float PadTrigger(int axis, int button) {
    if (gamepad < 0) return 0.0f;
    float value = axis < GetGamepadAxisCount(gamepad) ? GetGamepadAxisMovement(gamepad, axis) : -1.0f;
    value = Saturate((value + 1.0f) * 0.5f);
    if (value < 0.08f) value = 0.0f;
    return fmaxf(value, IsGamepadButtonDown(gamepad, button) && value <= 0.0f ? 1.0f : value);
}

bool IsGamepadConnected(void) { return gamepad >= 0; }

void VibrateGamepad(float strength, float seconds) {
#if defined(PLATFORM_ANDROID)
    (void)strength;
    (void)seconds;
#else
    if (flightDevice == DEVICE_GAMEPAD && gamepad >= 0) SetGamepadVibration(gamepad, strength, strength, seconds);
#endif
}

static bool AnyPadUse(void) {
    if (gamepad < 0) return false;
    for (int b = GAMEPAD_BUTTON_LEFT_FACE_UP; b <= GAMEPAD_BUTTON_RIGHT_THUMB; b++) if (IsGamepadButtonDown(gamepad, b)) return true;
    for (int a = GAMEPAD_AXIS_LEFT_X; a <= GAMEPAD_AXIS_RIGHT_Y; a++) if (fabsf(PadAxis(a)) > 0.1f) return true;
    return false;
}

static bool AnyKeyUse(void) {
    static const int keys[] = { KEY_W, KEY_A, KEY_S, KEY_D, KEY_Q, KEY_E, KEY_F, KEY_G, KEY_B, KEY_C, KEY_R, KEY_H, KEY_P, KEY_SPACE, KEY_LEFT_SHIFT, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ENTER, KEY_BACKSPACE, KEY_TAB, KEY_PAGE_UP, KEY_PAGE_DOWN };
    for (int i = 0; i < COUNT_OF(keys); i++) if (IsKeyDown(keys[i])) return true;
    return false;
}

void UpdateInput(float dt) {
#if defined(PLATFORM_WEB)
    static bool started;            // Only the browser knows whether this is a phone.
    if (!started && IsPhone()) device = flightDevice = DEVICE_TOUCH;
    started = true;
#endif
    bool wasConnected = gamepad >= 0;
    gamepad = -1;
    for (int i = MAX_GAMEPADS - 1; i >= 0; i--) {
        if (IsGamepadAvailable(i) && GetGamepadAxisCount(i) >= 2) gamepad = i;
    }
    Vector2 mouse = GetMousePosition();
    mouseMoved = Vector2Distance(mouse, lastMouse) > 1.0f || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    lastMouse = mouse;
    DeviceUse use = { .finger = GetTouchPointCount() > 0, .pad = AnyPadUse(), .key = AnyKeyUse(), .mouse = mouseMoved };
    device = ChooseDevice(device, IsPhone(), gamepad >= 0, use);
    fingerHeld = use.finger ? fingerHeld + dt : 0.0f;
    if (gamepad >= 0 && !wasConnected) flightDevice = DEVICE_GAMEPAD;
    flightDevice = ChooseFlightDevice(flightDevice, IsPhone(), gamepad >= 0, use.pad, fingerHeld, device);
}

InputDevice GetInputDevice(void) { return device; }
InputDevice GetFlightDevice(void) { return flightDevice; }

// --- Menus -----------------------------------------------------------------

MenuInput GetMenuInput(float dt) {
    static bool pointerVisible;
    MenuInput input = { 0 };
    float stickX = PadAxis(GAMEPAD_AXIS_LEFT_X), stickY = PadAxis(GAMEPAD_AXIS_LEFT_Y);
    int x = (IsKeyDown(KEY_RIGHT) || Pad(GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || stickX > 0.4f) - (IsKeyDown(KEY_LEFT) || Pad(GAMEPAD_BUTTON_LEFT_FACE_LEFT) || stickX < -0.4f);
    int y = (IsKeyDown(KEY_DOWN) || Pad(GAMEPAD_BUTTON_LEFT_FACE_DOWN) || stickY > 0.4f) - (IsKeyDown(KEY_UP) || Pad(GAMEPAD_BUTTON_LEFT_FACE_UP) || stickY < -0.4f);
    if (x != lastX) repeatX = (KeyRepeat){ 0 };
    if (y != lastY) repeatY = (KeyRepeat){ 0 };
    lastX = x;
    lastY = y;
    input.moveX = StepKeyRepeat(&repeatX, x != 0, dt) > 0 ? x : 0;
    input.moveY = StepKeyRepeat(&repeatY, y != 0, dt) > 0 ? y : 0;
    input.confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || PadPressed(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
    input.back = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK) || PadPressed(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
    input.erase = StepKeyRepeat(&repeatErase, IsKeyDown(KEY_BACKSPACE) || IsKeyDown(KEY_DELETE) || Pad(GAMEPAD_BUTTON_RIGHT_FACE_LEFT), dt);

    input.pointer = ScreenToCanvas(GetMousePosition());
    input.pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    input.released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    input.down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    input.wheel = GetMouseWheelMove();
    input.page = (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_PAGE_DOWN) || PadPressed(GAMEPAD_BUTTON_RIGHT_TRIGGER_1)) - (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_PAGE_UP) || PadPressed(GAMEPAD_BUTTON_LEFT_TRIGGER_1));
    input.turn = (Vector2){ (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) + PadAxis(GAMEPAD_AXIS_RIGHT_X), (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)) + PadAxis(GAMEPAD_AXIS_RIGHT_Y) };
    input.zoom = ((float)(IsKeyDown(KEY_E) - IsKeyDown(KEY_Q)) + PadTrigger(GAMEPAD_AXIS_RIGHT_TRIGGER, GAMEPAD_BUTTON_RIGHT_TRIGGER_2) - PadTrigger(GAMEPAD_AXIS_LEFT_TRIGGER, GAMEPAD_BUTTON_LEFT_TRIGGER_2)) * 1.6f * dt;
    // Two fingers: what grows between them grows on the screen.
    static float spread;
    input.pinching = GetTouchPointCount() >= 2;
    float apart = input.pinching ? Vector2Distance(GetTouchPosition(0), GetTouchPosition(1)) : 0.0f;
    if (apart > 1.0f && spread > 1.0f) input.zoom += logf(apart / spread);
    spread = apart;
    if (mouseMoved) pointerVisible = true;
    if (x != 0 || y != 0 || device == DEVICE_GAMEPAD) pointerVisible = false;
    // A finger points at nothing once it is lifted.
    if (device == DEVICE_TOUCH && !input.down && !input.released) pointerVisible = false;
    input.pointerVisible = pointerVisible;

    int count = 0;
#if defined(PLATFORM_ANDROID)
    // Android gives no text events, so letters and digits are read as keys.
    for (int key = GetKeyPressed(); key > 0; key = GetKeyPressed()) {
        if (((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == ' ' || key == '-' || key == '.') && count < (int)sizeof(input.typed) - 1) input.typed[count++] = (char)key;
    }
#else
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
        if (c >= ' ' && c <= '~' && count < (int)sizeof(input.typed) - 1) input.typed[count++] = (char)c;
    }
#endif
    return input;
}

// --- Flight ----------------------------------------------------------------

FlightInput GetFlightInput(const Settings *settings, const TouchState *touch, float dt) {
    static KeyAxes axes;
    static HeldPad before;
    FlightInput input = { 0 };
    HeldKeys keys = { .left = IsKeyDown(KEY_A), .right = IsKeyDown(KEY_D), .climb = IsKeyDown(KEY_SPACE), .dive = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT),
                      .rudderLeft = IsKeyDown(KEY_Q), .rudderRight = IsKeyDown(KEY_E), .faster = IsKeyDown(KEY_W), .slower = IsKeyDown(KEY_S), .brake = IsKeyDown(KEY_B),
                      .flaps = IsKeyDown(KEY_F), .gear = IsKeyDown(KEY_G) };
    HeldPad pad = { .rudderLeft = Pad(GAMEPAD_BUTTON_LEFT_TRIGGER_1), .rudderRight = Pad(GAMEPAD_BUTTON_RIGHT_TRIGGER_1), .brake = Pad(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT),
                    .faster = PadTrigger(GAMEPAD_AXIS_RIGHT_TRIGGER, GAMEPAD_BUTTON_RIGHT_TRIGGER_2), .slower = PadTrigger(GAMEPAD_AXIS_LEFT_TRIGGER, GAMEPAD_BUTTON_LEFT_TRIGGER_2),
                    .flaps = Pad(GAMEPAD_BUTTON_RIGHT_FACE_LEFT), .gear = Pad(GAMEPAD_BUTTON_RIGHT_FACE_UP) };
    if (gamepad >= 0 && GetGamepadAxisCount(gamepad) >= 2) pad.stick = (Vector2){ GetGamepadAxisMovement(gamepad, GAMEPAD_AXIS_LEFT_X), GetGamepadAxisMovement(gamepad, GAMEPAD_AXIS_LEFT_Y) };
    PilotInput *pilot = &input.pilot, other = PressPad(&pad, &before);
    before = pad;
    *pilot = PressKeys(&axes, &keys, dt);
    pilot->roll += other.roll;
    pilot->pitch += other.pitch;
    pilot->yaw += other.yaw;
    pilot->throttleChange += other.throttleChange;
    pilot->brake = pilot->brake || other.brake;
    pilot->toggleFlaps = pilot->toggleFlaps || other.toggleFlaps;
    pilot->toggleGear = pilot->toggleGear || other.toggleGear;

    input.look = (Vector2){ (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) + PadAxis(GAMEPAD_AXIS_RIGHT_X), (float)(IsKeyDown(KEY_UP) - IsKeyDown(KEY_DOWN)) - PadAxis(GAMEPAD_AXIS_RIGHT_Y) };
    input.camera = IsKeyPressed(KEY_C) || PadPressed(GAMEPAD_BUTTON_LEFT_FACE_UP);
    input.pause = IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK) || PadPressed(GAMEPAD_BUTTON_MIDDLE_RIGHT);
    input.restart = IsKeyPressed(KEY_R) || PadPressed(GAMEPAD_BUTTON_MIDDLE_LEFT);
    input.help = IsKeyPressed(KEY_H);

    if (touch != NULL && touch->active) {
        pilot->roll += touch->pilot.roll;
        pilot->pitch += touch->pilot.pitch;
        pilot->yaw += touch->pilot.yaw;
        if (touch->pilot.throttleSet >= 0.0f) pilot->throttleSet = touch->pilot.throttleSet;
        pilot->brake = pilot->brake || touch->pilot.brake;
        pilot->toggleGear = pilot->toggleGear || touch->pilot.toggleGear;
        pilot->toggleFlaps = pilot->toggleFlaps || touch->pilot.toggleFlaps;
        input.look = Vector2Add(input.look, touch->look);
        input.camera = input.camera || touch->camera;
        input.pause = input.pause || touch->pause;
    }

    TunePilot(pilot, settings);
    input.look = Vector2Clamp(input.look, (Vector2){ -1.0f, -1.0f }, (Vector2){ 1.0f, 1.0f });
    input.anyControl = fabsf(pilot->roll) + fabsf(pilot->pitch) + fabsf(pilot->yaw) + fabsf(pilot->throttleChange) > 0.2f || (touch != NULL && touch->any) ||
                       IsKeyPressed(KEY_ENTER) || PadPressed(GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    return input;
}
