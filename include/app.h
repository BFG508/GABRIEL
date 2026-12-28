// The game as a whole: which screen is open and what happens between them.
#ifndef APP_H
#define APP_H

#include <stdbool.h>

bool InitApp(void);
void UpdateApp(float dt);       // Reads input, advances the simulation and draws one frame.
bool ShouldAppClose(void);
void ShutdownApp(void);

#if defined(GABRIEL_TOOLS)
// For tools that take pictures of the screens. "demo" is a perfect flight, and
// then the last number is the InputDevice instead of the aircraft.
void OpenAppScreen(const char *name, int level, int aircraft);
#endif

#endif
