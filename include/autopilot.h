// A pilot that flies any level in assisted mode. It shows the player how a
// mission is done, and the tests use it to prove that every one can be won.
#ifndef AUTOPILOT_H
#define AUTOPILOT_H

#include "mission.h"

#define AUTOPILOT_STYLES 6

typedef struct Autopilot { int phase, task, style; } Autopilot;

float GetClimbStick(const Flight *flight, float path);       // Where the stick must be to climb at this angle, in radians.
PilotInput FlyAutopilot(Autopilot *pilot, const Mission *mission, const World *world, const Flight *flight);

#endif
