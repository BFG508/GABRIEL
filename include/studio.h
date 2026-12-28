// The logo of Zoriox Entertainment, the studio that makes the game.
#ifndef STUDIO_H
#define STUDIO_H

#define STUDIO_SECONDS 2.8f     // The logo stays at least this long, also when everything is ready before.
#define STUDIO_ENTRY 0.9f       // The part of that time that it takes to appear.

// Paints the whole screen with the logo, `time` seconds after it began to appear.
void DrawStudio(float time);

#endif
