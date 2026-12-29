#include "platform.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// Android has its own version of this file in android/native.c, and a web page in web/native.c.
#if !defined(PLATFORM_ANDROID) && !defined(PLATFORM_WEB)

#if defined(__APPLE__)
#include <objc/message.h>
#include <objc/runtime.h>

#include "canvas.h"

// macOS speaks Objective-C. The game is in C, so it sends the messages by hand.
static id Ask(id object, const char *message) { return ((id (*)(id, SEL))objc_msgSend)(object, sel_registerName(message)); }
static void Tell(id object, const char *message, id value) { ((void (*)(id, SEL, id))objc_msgSend)(object, sel_registerName(message), value); }
static id FindClass(const char *name) { return (id)objc_getClass(name); }
#endif

void StartPlatform(void) {}
void StopPlatform(void) {}
bool IsPhone(void) { return false; }
bool IsWebPage(void) { return false; }
bool WaitForScreen(void) { return false; }
bool CanFillScreen(void) { return true; }
bool HasTiltSensor(void) { return false; }
void CalibrateTilt(void) {}
Vector2 GetTilt(void) { return (Vector2){ 0.0f, 0.0f }; }

// The flight pauses when the player goes to another window.
bool WasAppSuspended(void) {
    static bool focused;
    bool before = focused;
    focused = IsWindowFocused();
    return before && !focused;
}

void VibratePhone(int milliseconds) { (void)milliseconds; }
void ExpectScreen(bool expect) { (void)expect; }
void AnswerSystem(void) {}

#if defined(__APPLE__)
float GetPixelsPerPoint(void) { return fmaxf(GetWindowScaleDPI().y, 1.0f); }

// Behind other windows, macOS no longer makes the game wait for the screen.
bool IsWindowCovered(void) {
    const unsigned long visible = 1UL << 1;
    return (((unsigned long (*)(id, SEL))objc_msgSend)((id)GetWindowHandle(), sel_registerName("occlusionState")) & visible) == 0UL;
}
#else
float GetPixelsPerPoint(void) { return 1.0f; }
bool IsWindowCovered(void) { return IsWindowMinimized(); }
#endif

#if defined(_WIN32)
// The program has no console window. windows.h and raylib.h use the same names, so only this function is declared.
__declspec(dllimport) int __stdcall MessageBoxA(void *owner, const char *text, const char *title, unsigned int kind);
void ShowProblem(const char *text) { MessageBoxA(NULL, text, "GABRIEL", 0x10U); }
#elif defined(__APPLE__)
void ShowProblem(const char *text) {
    Ask(FindClass("NSApplication"), "sharedApplication");
    id alert = Ask(Ask(FindClass("NSAlert"), "alloc"), "init");
    Tell(alert, "setMessageText:", ((id (*)(id, SEL, const char *))objc_msgSend)(FindClass("NSString"), sel_registerName("stringWithUTF8String:"), text));
    Ask(alert, "runModal");
}
#else
void ShowProblem(const char *text) { fprintf(stderr, "GABRIEL: %s\n", text); }
#endif

int GetFastestRate(void) { return GetMonitorRefreshRate(GetCurrentMonitor()); }
void AskForScreenRate(int perSecond) { (void)perSecond; }
void CheckGamepads(void) {}

void SetScreenSync(bool on) {
    if (on) SetWindowState(FLAG_VSYNC_HINT);
    else ClearWindowState(FLAG_VSYNC_HINT);
}

#if defined(__APPLE__)
// The cameras of a laptop cover the middle of the first lines. Every Mac with them has an ARM processor.
static float GetNotchHeight(void) {
#if defined(__arm64__)
    typedef struct Edges { double top, left, bottom, right; } Edges;
    id monitor = Ask((id)GetWindowHandle(), "screen");
    SEL edges = sel_registerName("safeAreaInsets");      // Since macOS 12.
    if (monitor != NULL && class_respondsToSelector(object_getClass(monitor), edges)) return (float)((Edges (*)(id, SEL))objc_msgSend)(monitor, edges).top;
#endif
    return 0.0f;
}

// The menu bar and the Dock stay above a window of any size until the program hides them.
static void FitFullScreen(bool full) {
    const unsigned long hideDock = 1UL << 1, hideMenuBar = 1UL << 3;
    id program = Ask(FindClass("NSApplication"), "sharedApplication");
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(program, sel_registerName("setPresentationOptions:"), full ? hideDock | hideMenuBar : 0UL);
    SetCanvasInsets(0.0f, full ? GetNotchHeight() : 0.0f, 0.0f, 0.0f);
}
#elif defined(_WIN32)
// Windows hands the screen over to a window that covers it exactly. The driver then waits for the screen
// whenever it likes, so the game could not go faster than it, and its own work looked as slow as the screen.
// One line below the edge avoids it.
static void FitFullScreen(bool full) {
    if (full) SetWindowSize(GetMonitorWidth(GetCurrentMonitor()), GetMonitorHeight(GetCurrentMonitor()) + 1);
}
#else
static void FitFullScreen(bool full) { (void)full; }
#endif

void SetWindowShape(bool windowed, int lines) {
    static int linesNow = -1;
    bool full = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    if (!windowed) {
        if (full) return;
        ToggleBorderlessWindowed();
        ClearWindowState(FLAG_WINDOW_TOPMOST);      // raylib asks for it, and it would cover the other programs.
        FitFullScreen(true);
        return;
    }
    if (full) {
        FitFullScreen(false);
        ToggleBorderlessWindowed();
    } else if (lines == linesNow) return;             // The player may have changed the size with the mouse.
    linesNow = lines;
    int monitor = GetCurrentMonitor(), wide = GetMonitorWidth(monitor), high = GetMonitorHeight(monitor);
    if (wide <= 0 || high <= 0) return;
    // From small netbooks to 8K. The title bar and the task bar need some room.
    bool small = wide < 1360 || high < 780;
    int width = small ? wide * 94 / 100 : wide * 2 / 3, height = small ? high * 88 / 100 : high * 2 / 3;
    if (width > height * 16 / 9) width = height * 16 / 9;
    if (height > width * 3 / 4) height = width * 3 / 4;
    if (lines > 0) { height = lines < high ? lines : high; width = height * 16 / 9 < wide ? height * 16 / 9 : wide; }
    Vector2 corner = GetMonitorPosition(monitor);
    SetWindowSize(width, height);
    SetWindowPosition((int)corner.x + (wide - width) / 2, (int)corner.y + (high - height) / 2);
}

float GetRefreshPeriod(void) {
    int rate = GetMonitorRefreshRate(GetCurrentMonitor());
    return rate >= 30 ? 1.0f / (float)rate : 0.0f;
}

const char *GetSaveFolder(void) {
    static char folder[448];
#if defined(_WIN32)
    const char *base = getenv("APPDATA");
    snprintf(folder, sizeof(folder), "%s/GABRIEL", base != NULL ? base : ".");
#else
    const char *data = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    if (data != NULL && data[0] != '\0') snprintf(folder, sizeof(folder), "%s/GABRIEL", data);
#if defined(__APPLE__)
    else snprintf(folder, sizeof(folder), "%s/Library/Application Support/GABRIEL", home != NULL ? home : ".");
#else
    else snprintf(folder, sizeof(folder), "%s/.local/share/GABRIEL", home != NULL ? home : ".");
#endif
#endif
    if (!DirectoryExists(folder) && MakeDirectory(folder) != 0) snprintf(folder, sizeof(folder), ".");
    return folder;
}

bool KeepSave(const char *path) { (void)path; return true; }

#else
typedef int PlatformIsElsewhere;      // ISO C does not allow empty files.
#endif
