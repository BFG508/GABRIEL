// The missions, described as data. A level is a list of tasks plus the rules,
// the weather and the extra objects it needs. Each one has its file in levels/.
#ifndef LEVELS_H
#define LEVELS_H

#include "aircraft.h"
#include "world.h"

#define MAX_LEVELS 100          // Room in the tables of times. Raise it if you need more.
#define MAX_TASKS 20
#define MAX_LEVEL_OBJECTS 8
#define MAX_RADARS 6

#define ALLOW(id) (1U << (unsigned)(id))
#define ALLOW_HELICOPTERS (ALLOW(AIRCRAFT_APACHE) | ALLOW(AIRCRAFT_H145))
#define ALLOW_ALL ((1U << (unsigned)AIRCRAFT_COUNT) - 1U)
#define ALLOW_AIRPLANES (ALLOW_ALL & ~ALLOW_HELICOPTERS)
#define ALLOW_LIGHT (ALLOW(AIRCRAFT_CESSNA) | ALLOW(AIRCRAFT_EXTRA) | ALLOW(AIRCRAFT_SPITFIRE))

typedef enum LevelKind { KIND_RINGS, KIND_LANDING, KIND_RESTRICTED, KIND_RESCUE, KIND_DELIVERY, KIND_FINAL } LevelKind;

typedef enum TaskType {
    TASK_NONE,
    TASK_RING,      // Fly through a ring.
    TASK_GATE,      // Pass a point of the route.
    TASK_LAND,      // Stop on the runway, pad or ship nearest to (x, z).
    TASK_HOVER      // Hold still above a point.
} TaskType;

typedef struct Task {
    TaskType type;
    float x, height, z;     // Height above the ground or the sea.
    float radius;
    float yaw, pitch;       // Rings only, in degrees.
} Task;

typedef struct Radar { float x, z, radius; } Radar;

typedef struct LevelDef {
    const char *key;                // Never changes: saved times are filed under it.
    const char *name;
    LevelKind kind;
    const char *briefing;
    int difficulty;                 // 1..5
    MapId map;
    TimeOfDay timeOfDay;
    Weather weather;
    float startX, startHeight, startZ, startYaw;    // startHeight 0 means parked on the ground.
    unsigned allowed;
    AircraftId recommended;
    bool followPath;                // x is measured from the center of the valley, canyon or pass.
    bool aerobatic;
    bool engineFailure;
    float corridor;                 // Half width of the allowed route in meters. 0 = free.
    float ceiling;                  // Highest allowed height above the ground. 0 = free.
    float timeLimit;                // Seconds. 0 = no limit.
    float medals[3];                // Gold, silver and bronze times in seconds.
    Radar radars[MAX_RADARS];
    WorldObject objects[MAX_LEVEL_OBJECTS];
    Task tasks[MAX_TASKS];
} LevelDef;

int GetLevelCount(void);
const LevelDef *GetLevel(int index);        // 0..GetLevelCount() - 1
const char *GetLevelKindName(LevelKind kind);
int GetTaskCount(const LevelDef *level);
int FindLevel(const char *key);             // -1 when no level has that key.
float GetLevelPathOffset(const LevelDef *level, float z);   // To add to every x of the level.

#endif
