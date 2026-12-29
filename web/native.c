// The window, the hands and the clock of the game inside a web page. The
// functions that begin with Web are in web/browser.js.
//
// This file replaces raylib's rcore.c in the build and includes it unchanged.
// raylib has its own version for browsers, which goes through the functions of
// GLFW: it loses quick taps, and it reads the controls one image late.
#include <emscripten.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Without its name, raylib leaves the place of the platform empty for this file.
#undef PLATFORM_WEB
#define WaitTime WaitTimeWithoutRest
#include "rcore.c"
#undef WaitTime
void WaitTime(double seconds);
#define PLATFORM_WEB

#include "canvas.h"
#include "core.h"
#include "platform.h"
#include "sound.h"
#include "worker.h"

#define GRAVITY_ON_EARTH 9.81f
#define TILT_ROLL_RANGE 0.50f       // Radians for the full deflection.
#define TILT_PITCH_RANGE 0.38f
#define LONGEST_TURN 0.012          // Seconds of loading before the browser gets its turn.
#define PAD_AXES 6
#define PAD_BUTTONS 17

enum { EVENT_KEY = 1, EVENT_LETTER, EVENT_POINT, EVENT_WHEEL, EVENT_FOCUS, EVENT_FULL };

extern int WebOpen(void);
extern float WebGetSharpness(void);
extern int WebIsPhone(void);
extern int WebTakeSize(float *size);
extern int WebTakeEvent(float *data);
extern void WebSetCursor(int visible);
extern int WebCanFill(void);
extern void WebFill(int full);
extern void WebFillOnTouch(void);
extern void WebShowProblem(const char *text);
extern void WebShowGame(void);
extern void WebWaitForScreen(void);
extern float WebGetPeriod(void);
extern void WebRest(int milliseconds);
extern int WebReadPad(int index, float *data);
extern void WebShakePad(int index, float weak, float strong, float milliseconds);
extern void WebVibrate(int milliseconds);
extern int WebReadTilt(float *data);
extern void WebLoadSaves(void);
extern int WebKeepSave(const char *path);

static bool suspended, drawn, shown;
static float neutralPitch;
static double turnStarted;
static unsigned int shownFrame;     // The last image that was complete.
static float waiting[6];            // An event that belongs to the next image.
static int waitingKind;

// --- Window ----------------------------------------------------------------

static void FitWindow(void) {
    float size[6];
    if (!WebTakeSize(size)) return;
    CORE.Window.display.width = CORE.Window.screen.width = CORE.Window.render.width = CORE.Window.currentFbo.width = (unsigned int)size[0];
    CORE.Window.display.height = CORE.Window.screen.height = CORE.Window.render.height = CORE.Window.currentFbo.height = (unsigned int)size[1];
    CORE.Window.renderOffset = (Point){ 0, 0 };
    if (CORE.Window.ready) SetupViewport((int)size[0], (int)size[1]);
    // The same margin on both sides, because a phone can be turned around.
    float side = fmaxf(size[2], size[4]);
    SetCanvasInsets(side, size[3], side, size[5]);
}

// The page has already looked for WebGL 2 before it started the game.
int InitPlatform(void) {
    if (!WebOpen()) return -1;
    FitWindow();
    CORE.Window.ready = true;
    CORE.Window.flags &= ~(unsigned int)FLAG_WINDOW_HIDDEN;
    rlLoadExtensions(NULL);         // WebGL 2 always has the ones that the game uses.
    RLGL.ExtSupported.maxAnisotropyLevel = WebGetSharpness();
    InitTimer();
    CORE.Storage.basePath = "/";
    WebLoadSaves();                 // The game reads them before anything else.
    return 0;
}

void ClosePlatform(void) {}
bool WindowShouldClose(void) { return false; }          // Closing the page ends the game.
double GetTime(void) { return emscripten_get_now() * 0.001; }

// The browser shows what is on the canvas as soon as it gets its turn.
void SwapScreenBuffer(void) {
    shownFrame = CORE.Time.frameCounter;
    drawn = true;
}

void ToggleBorderlessWindowed(void) {
    CORE.Window.flags ^= FLAG_BORDERLESS_WINDOWED_MODE;
    WebFill(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE));
}

void ShowCursor(void) { CORE.Input.Mouse.cursorHidden = false; WebSetCursor(1); }
void HideCursor(void) { CORE.Input.Mouse.cursorHidden = true; WebSetCursor(0); }
void EnableCursor(void) { ShowCursor(); }
void DisableCursor(void) { HideCursor(); }

void SetMousePosition(int x, int y) { CORE.Input.Mouse.currentPosition = CORE.Input.Mouse.previousPosition = (Vector2){ (float)x, (float)y }; }

// A page has no window of its own to move, resize or decorate.
void SetWindowState(unsigned int flags) { (void)flags; }
void ClearWindowState(unsigned int flags) { (void)flags; }
void SetWindowIcon(Image image) { (void)image; }
void SetWindowMinSize(int width, int height) { (void)width; (void)height; }
void SetWindowPosition(int x, int y) { (void)x; (void)y; }
void SetWindowSize(int width, int height) { (void)width; (void)height; }
int GetCurrentMonitor(void) { return 0; }
int GetMonitorWidth(int monitor) { (void)monitor; return GetRenderWidth(); }
int GetMonitorHeight(int monitor) { (void)monitor; return GetRenderHeight(); }
int GetMonitorRefreshRate(int monitor) { (void)monitor; return GetFastestRate(); }
Vector2 GetMonitorPosition(int monitor) { (void)monitor; return (Vector2){ 0.0f, 0.0f }; }
Vector2 GetWindowScaleDPI(void) { return (Vector2){ 1.0f, 1.0f }; }

// --- Hands -----------------------------------------------------------------

static void MoveFinger(int id, int down, Vector2 at) {
    int count = CORE.Input.Touch.pointCount, i = 0;
    while (i < count && CORE.Input.Touch.pointId[i] != id) i++;
    if (i == count) {
        if (down != 1 || count == MAX_TOUCH_POINTS) return;
        CORE.Input.Touch.pointId[CORE.Input.Touch.pointCount++] = id;
    }
    CORE.Input.Touch.position[i] = at;
    if (down == 0) {
        count = --CORE.Input.Touch.pointCount;
        for (; i < count; i++) {
            CORE.Input.Touch.pointId[i] = CORE.Input.Touch.pointId[i + 1];
            CORE.Input.Touch.position[i] = CORE.Input.Touch.position[i + 1];
        }
    }
    for (int k = 0; k < MAX_TOUCH_POINTS; k++) CORE.Input.Touch.currentTouchState[k] = k < CORE.Input.Touch.pointCount;
    // The first finger is also the mouse of the menus, as on Android.
    if (down == 0 && CORE.Input.Touch.pointCount == 0) CORE.Input.Mouse.currentPosition = at;
    if (CORE.Input.Touch.pointCount > 0) CORE.Input.Mouse.currentPosition = CORE.Input.Touch.position[0];
    CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_LEFT] = CORE.Input.Touch.pointCount > 0;
}

// Another window may keep the notice of a key that goes up.
static void ReleaseEverything(void) {
    memset(CORE.Input.Keyboard.currentKeyState, 0, sizeof(CORE.Input.Keyboard.currentKeyState));
    memset(CORE.Input.Mouse.currentButtonState, 0, sizeof(CORE.Input.Mouse.currentButtonState));
    memset(CORE.Input.Touch.currentTouchState, 0, sizeof(CORE.Input.Touch.currentTouchState));
    CORE.Input.Touch.pointCount = 0;
}

// A key or a button changes once in each image at most, so that the game sees
// even the quickest tap. Returns false if the event has to wait.
static bool TakeEvent(int kind, const float *data) {
    static const int buttons[] = { MOUSE_BUTTON_LEFT, MOUSE_BUTTON_MIDDLE, MOUSE_BUTTON_RIGHT };       // The order of the browsers.
    switch (kind) {
        case EVENT_KEY: {
            int key = (int)data[1];
            char down = data[0] > 0.5f;
            if (CORE.Input.Keyboard.currentKeyState[key] != CORE.Input.Keyboard.previousKeyState[key] && CORE.Input.Keyboard.currentKeyState[key] != down) return false;
            CORE.Input.Keyboard.currentKeyState[key] = down;
            if (down && CORE.Input.Keyboard.keyPressedQueueCount < MAX_KEY_PRESSED_QUEUE) CORE.Input.Keyboard.keyPressedQueue[CORE.Input.Keyboard.keyPressedQueueCount++] = key;
        } break;
        case EVENT_LETTER:
            if (CORE.Input.Keyboard.charPressedQueueCount < MAX_CHAR_PRESSED_QUEUE) CORE.Input.Keyboard.charPressedQueue[CORE.Input.Keyboard.charPressedQueueCount++] = (int)data[0];
            break;
        case EVENT_POINT: {
            int down = (int)data[0], id = (int)data[1], button = (int)data[4];
            Vector2 at = { data[2], data[3] };
            const char *now = CORE.Input.Mouse.currentButtonState, *before = CORE.Input.Mouse.previousButtonState;
            if (id >= 0) {
                if (down != 2 && now[MOUSE_BUTTON_LEFT] != before[MOUSE_BUTTON_LEFT]) return false;
                MoveFinger(id, down, at);
                break;
            }
            if (down != 2 && button >= 0 && button < COUNT_OF(buttons)) {
                if (now[buttons[button]] != before[buttons[button]]) return false;
                CORE.Input.Mouse.currentButtonState[buttons[button]] = down == 1;
            }
            CORE.Input.Mouse.currentPosition = at;
        } break;
        case EVENT_WHEEL: CORE.Input.Mouse.currentWheelMove.y += data[0]; break;
        case EVENT_FOCUS:
            if (data[0] > 0.5f) { CORE.Window.flags &= ~(unsigned int)FLAG_WINDOW_UNFOCUSED; break; }
            CORE.Window.flags |= FLAG_WINDOW_UNFOCUSED;
            suspended = true;
            ReleaseEverything();
            break;
        case EVENT_FULL:
            if (data[0] > 0.5f) CORE.Window.flags |= FLAG_BORDERLESS_WINDOWED_MODE;
            else CORE.Window.flags &= ~(unsigned int)FLAG_BORDERLESS_WINDOWED_MODE;
            if (data[1] < 0.5f) suspended = true;       // The player pressed Escape, and the browser kept it.
            break;
        default: break;
    }
    return true;
}

static void ReadPads(void) {
    static const int buttons[PAD_BUTTONS] = {
        GAMEPAD_BUTTON_RIGHT_FACE_DOWN, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, GAMEPAD_BUTTON_RIGHT_FACE_LEFT, GAMEPAD_BUTTON_RIGHT_FACE_UP,
        GAMEPAD_BUTTON_LEFT_TRIGGER_1, GAMEPAD_BUTTON_RIGHT_TRIGGER_1, GAMEPAD_BUTTON_LEFT_TRIGGER_2, GAMEPAD_BUTTON_RIGHT_TRIGGER_2,
        GAMEPAD_BUTTON_MIDDLE_LEFT, GAMEPAD_BUTTON_MIDDLE_RIGHT, GAMEPAD_BUTTON_LEFT_THUMB, GAMEPAD_BUTTON_RIGHT_THUMB,
        GAMEPAD_BUTTON_LEFT_FACE_UP, GAMEPAD_BUTTON_LEFT_FACE_DOWN, GAMEPAD_BUTTON_LEFT_FACE_LEFT, GAMEPAD_BUTTON_LEFT_FACE_RIGHT, GAMEPAD_BUTTON_MIDDLE,
    };
    for (int i = 0; i < MAX_GAMEPADS; i++) {
        float data[PAD_AXES + PAD_BUTTONS] = { 0 };
        data[GAMEPAD_AXIS_LEFT_TRIGGER] = data[GAMEPAD_AXIS_RIGHT_TRIGGER] = -1.0f;
        CORE.Input.Gamepad.ready[i] = WebReadPad(i, data) != 0;
        CORE.Input.Gamepad.axisCount[i] = CORE.Input.Gamepad.ready[i] ? PAD_AXES : 0;
        memcpy(CORE.Input.Gamepad.axisState[i], data, sizeof(float) * PAD_AXES);
        memcpy(CORE.Input.Gamepad.previousButtonState[i], CORE.Input.Gamepad.currentButtonState[i], MAX_GAMEPAD_BUTTONS);
        for (int b = 0; b < PAD_BUTTONS; b++) CORE.Input.Gamepad.currentButtonState[i][buttons[b]] = data[PAD_AXES + b] > 0.5f;
    }
}

void PollInputEvents(void) {
    FitWindow();
    FeedSound();
    CORE.Input.Keyboard.keyPressedQueueCount = CORE.Input.Keyboard.charPressedQueueCount = 0;
    memcpy(CORE.Input.Keyboard.previousKeyState, CORE.Input.Keyboard.currentKeyState, sizeof(CORE.Input.Keyboard.currentKeyState));
    memcpy(CORE.Input.Mouse.previousButtonState, CORE.Input.Mouse.currentButtonState, sizeof(CORE.Input.Mouse.currentButtonState));
    memcpy(CORE.Input.Touch.previousTouchState, CORE.Input.Touch.currentTouchState, sizeof(CORE.Input.Touch.currentTouchState));
    CORE.Input.Mouse.previousPosition = CORE.Input.Mouse.currentPosition;
    CORE.Input.Mouse.previousWheelMove = CORE.Input.Mouse.currentWheelMove;
    CORE.Input.Mouse.currentWheelMove = (Vector2){ 0.0f, 0.0f };
    ReadPads();
    for (;;) {
        if (waitingKind == 0) waitingKind = WebTakeEvent(waiting);
        if (waitingKind == 0 || !TakeEvent(waitingKind, waiting)) return;
        waitingKind = 0;
    }
}

void SetGamepadVibration(int gamepad, float leftMotor, float rightMotor, float duration) { WebShakePad(gamepad, rightMotor, leftMotor, duration * 1000.0f); }

// --- platform.h ------------------------------------------------------------

void WaitTime(double seconds) {
    if (seconds > 0.0) WebRest((int)(seconds * 1000.0));
}

// The page keeps its logo over the canvas until the game starts to follow the
// screen. Before that, the canvas also has the scenes that measure this device.
bool WaitForScreen(void) {
    if (drawn && !shown) WebShowGame();
    shown = drawn;
    WebWaitForScreen();
    turnStarted = GetTime();
    return true;
}

// An image without finishing must not reach the screen, so then nobody else gets the turn.
void AnswerSystem(void) {
    FeedSound();
    HelpWork(0.004f);
    if (CORE.Time.frameCounter != shownFrame || GetTime() - turnStarted < LONGEST_TURN) return;
    WebRest(0);
    turnStarted = GetTime();
}

void StartPlatform(void) {
    for (int i = 0; i < 12; i++) WaitForScreen();       // Learns the rhythm of the screen.
}

void StopPlatform(void) {}
bool IsWebPage(void) { return true; }
bool IsPhone(void) { return WebIsPhone() != 0; }
bool CanFillScreen(void) { return WebCanFill() != 0; }
void ExpectScreen(bool expect) { (void)expect; }
void AskForScreenRate(int perSecond) { (void)perSecond; }
void SetScreenSync(bool on) { (void)on; }
float GetPixelsPerPoint(void) { return 1.0f; }
bool IsWindowCovered(void) { return false; }            // The browser stops a page that nobody sees.
void CheckGamepads(void) {}
void VibratePhone(int milliseconds) { WebVibrate(milliseconds); }
void ShowProblem(const char *text) { WebShowProblem(text); }
float GetRefreshPeriod(void) { return WebGetPeriod(); }

int GetFastestRate(void) {
    float period = WebGetPeriod();
    return period > 0.0f ? (int)roundf(1.0f / period) : 0;
}

// A browser only fills the screen when the player touches something. On a
// computer the page waits for the setting, and F11 belongs to the browser.
void SetWindowShape(bool windowed, int lines) {
    static bool asked;
    (void)lines;
    if (!asked && !windowed) WebFillOnTouch();
    asked = true;
}

bool WasAppSuspended(void) {
    bool result = suspended;
    suspended = false;
    return result;
}

static Vector3 GetScreenGravity(void) {
    float data[3] = { 0.0f, 0.0f, 0.0f };
    WebReadTilt(data);
    return (Vector3){ data[0], data[1], data[2] };
}

static float GetPitchAngle(void) {
    Vector3 g = GetScreenGravity();
    return atan2f(g.y, g.z);
}

bool HasTiltSensor(void) { return Vector3Length(GetScreenGravity()) > 1.0f; }
void CalibrateTilt(void) { neutralPitch = GetPitchAngle(); }

Vector2 GetTilt(void) {
    if (!HasTiltSensor()) return (Vector2){ 0.0f, 0.0f };
    float roll = asinf(ClampF(-GetScreenGravity().x / GRAVITY_ON_EARTH, -1.0f, 1.0f)), pitch = WrapAngle(GetPitchAngle() - neutralPitch);
    return (Vector2){ ClampF(roll / TILT_ROLL_RANGE, -1.0f, 1.0f), ClampF(pitch / TILT_PITCH_RANGE, -1.0f, 1.0f) };
}

const char *GetSaveFolder(void) { return "/GABRIEL"; }
bool KeepSave(const char *path) { return WebKeepSave(path) != 0; }
