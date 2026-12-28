// The referee. It follows the pilot through the tasks of a level and decides
// when the mission is won or lost.
#ifndef MISSION_H
#define MISSION_H

#include "flight.h"
#include "levels.h"

typedef enum MissionState { MISSION_READY, MISSION_RUNNING, MISSION_WON, MISSION_LOST } MissionState;

typedef enum MissionEvent {
    EVENT_NONE = 0,
    EVENT_TASK_DONE = 1, EVENT_CLIPPED = 2, EVENT_WON = 4, EVENT_LOST = 8, EVENT_TOUCHDOWN = 16
} MissionEvent;

typedef struct Mission {
    const LevelDef *level;
    int levelIndex;
    MissionState state;
    Vector3 targets[MAX_TASKS];     // World positions. Ship targets move.
    int targetObjects[MAX_TASKS];   // Index of the runway, pad or ship, or -1.
    int taskCount, current;
    float time, penalty;
    float detection;                // 0..1. At 1 the radar has found you.
    bool exposed;                   // Being seen right now.
    float hold;                     // Progress of a hover, a full stop, a climb or a sprint, 0..1.
    float endTimer;                 // Seconds since the mission ended.
    Vector3 start, lastPosition;
    float clipCooldown;
    bool wasOnGround;
    const char *result;             // Why it was won or lost.
    unsigned events;                // What happened during the last step.
} Mission;

// Builds the world and places the aircraft and the targets.
bool StartMission(Mission *mission, World *world, Flight *flight, int levelIndex,
                  AircraftId aircraft, bool assisted);
// Same level again, without building the terrain a second time.
void RestartMission(Mission *mission, World *world, Flight *flight, AircraftId aircraft, bool assisted);
// Advances the world, the flight and the rules by one fixed step.
void StepMission(Mission *mission, World *world, Flight *flight, PilotInput input);

float GetMissionTime(const Mission *mission);
// 0 = gold, 1 = silver, 2 = bronze, 3 = none.
int GetMedal(const LevelDef *level, float time);
const char *GetTaskText(const Mission *mission);
float GetTimeLeft(const Mission *mission);          // Negative when there is no limit.
Vector3 GetRingNormal(const Task *task);
bool HasTarget(const Task *task);                   // False for a height or a speed, which are the same everywhere.
Vector3 GetNose(const Flight *flight);

#endif
