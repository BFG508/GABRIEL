// GABRIEL: a flight game written in C with raylib.
#include "app.h"
#include "icon.h"
#include "pace.h"
#include "platform.h"
#include "raylib.h"
#include "target.h"

#define NO_WINDOW "This computer could not open a window with OpenGL 2.1. Update the driver of its graphics card and try again."

#if !defined(PLATFORM_ANDROID) && !defined(PLATFORM_WEB)
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Without a driver for OpenGL, raylib 5.5 asks for the place of a window that does not exist, and the program
// breaks before InitWindow() returns. GLFW gives the reason just before, so the game ends there with a message.
static void WatchOpening(int level, const char *text, va_list args) {
    (void)level;        // Only warnings and worse arrive.
    char line[512];
    va_list copy;
    va_copy(copy, args);
    vsnprintf(line, sizeof line, text, copy);
    va_end(copy);
    printf("WARNING: %s\n", line);
    fflush(stdout);
    if (strncmp(text, "GLFW: Error: %i", 15) != 0) return;
    int error = va_arg(args, int);
    if (error != 0x10006 && error != 0x10007 && error != 0x10009) return;       // No OpenGL, an old one, or no format for the window.
    ShowProblem(NO_WINDOW);
    exit(1);
}
#endif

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
#if defined(PLATFORM_WEB)
    InitWindow(1280, 720, "GABRIEL");
#else
    SetTraceLogCallback(WatchOpening);
    InitWindow(1280, 720, "GABRIEL");
    SetTraceLogCallback(NULL);
#endif
#endif
    if (!IsWindowReady()) { ShowProblem(NO_WINDOW); return 1; }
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
