// GABRIEL: a flight game written in C with raylib.
#include "app.h"
#include "icon.h"
#include "pace.h"
#include "platform.h"
#include "raylib.h"
#include "target.h"

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
#if defined(PLATFORM_ANDROID)
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(0, 0, "GABRIEL");
#else
    unsigned int flags = FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIDDEN;      // Hidden until it has its shape.
#if defined(__APPLE__)
    flags |= FLAG_WINDOW_HIGHDPI;       // All the pixels of a Retina screen.
#endif
    SetConfigFlags(flags);
    InitWindow(1280, 720, "GABRIEL");
#endif
    if (!IsWindowReady()) { ShowProblem("This computer could not open a window with OpenGL 2.1. Update the driver of its graphics card and try again."); return 1; }
    if (!CanDrawOffscreen()) {
        ShowProblem("The graphics driver of this computer is too old for the game. Update it and try again.");
        CloseWindow();
        return 1;
    }
#if !defined(PLATFORM_ANDROID)
    SetWindowMinSize(480, 270);
#endif
#if !defined(PLATFORM_ANDROID) && !defined(__APPLE__)       // On a Mac the icon belongs to the program, not to its window.
    Image icon = MakeIcon(64);
    SetWindowIcon(icon);
    UnloadImage(icon);
#endif
    SetExitKey(KEY_NULL);       // Escape means "back", never "quit".
    if (InitApp()) {
        ForgetPace();
        while (!WindowShouldClose() && !ShouldAppClose()) {
            UpdateApp(BeginFrame());
            EndFrame();
        }
    }
    ShutdownApp();
    CloseWindow();
    return 0;
}
