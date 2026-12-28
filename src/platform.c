#include "platform.h"

#include <stdio.h>
#include <stdlib.h>

// Android has its own version of this file in android/native.c.
#if !defined(PLATFORM_ANDROID)

void StartPlatform(void) {}
void StopPlatform(void) {}
bool IsPhone(void) { return false; }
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

#if defined(_WIN32)
// The program has no console window. windows.h and raylib.h use the same names, so only this function is declared.
__declspec(dllimport) int __stdcall MessageBoxA(void *owner, const char *text, const char *title, unsigned int kind);
void ShowProblem(const char *text) { MessageBoxA(NULL, text, "GABRIEL", 0x10U); }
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

void SetWindowShape(bool windowed, int lines) {
    static int linesNow = -1;
    bool full = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    if (!windowed) {
        if (full) return;
        ToggleBorderlessWindowed();
        ClearWindowState(FLAG_WINDOW_TOPMOST);      // raylib asks for it, and it would cover the other programs.
#if defined(_WIN32)
        // Windows hands the screen over to a window that covers it exactly. The driver then waits for the screen
        // whenever it likes, so the game could not go faster than it, and its own work looked as slow as the screen.
        // One line below the edge avoids it.
        SetWindowSize(GetMonitorWidth(GetCurrentMonitor()), GetMonitorHeight(GetCurrentMonitor()) + 1);
#endif
        return;
    }
    if (full) ToggleBorderlessWindowed();
    else if (lines == linesNow) return;             // The player may have changed the size with the mouse.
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
    else snprintf(folder, sizeof(folder), "%s/.local/share/GABRIEL", home != NULL ? home : ".");
#endif
    if (!DirectoryExists(folder) && MakeDirectory(folder) != 0) snprintf(folder, sizeof(folder), ".");
    return folder;
}

#else
typedef int PlatformIsAndroid;      // ISO C does not allow empty files.
#endif
