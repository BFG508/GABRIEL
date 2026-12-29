// The missions, described as data. A level is a list of tasks plus the rules,
// the weather and the extra objects it needs. Each one has its file in levels/.
#ifndef LEVELS_H
#define LEVELS_H

#include "aircraft.h"
#include "world.h"

#define LEVELS_PER_PAGE 25       // The mission screen turns pages.
#define MAX_LEVELS 100          // Room in the tables of times. Raise it if you need more.
#define MAX_TASKS 20
#define MAX_LEVEL_OBJECTS 8
#define MAX_RADARS 6

#define ALLOW(id) (1U << (unsigned)(id))
#define ALLOW_ALL ((1U << (unsigned)AIRCRAFT_COUNT) - 1U)
#define ALLOW_SMALL_HELICOPTERS (ALLOW(AIRCRAFT_APACHE) | ALLOW(AIRCRAFT_H145))
#define ALLOW_HELICOPTERS (ALLOW_SMALL_HELICOPTERS | ALLOW(AIRCRAFT_MI26))
#define ALLOW_AIRPLANES (ALLOW_ALL & ~ALLOW_HELICOPTERS & ~ALLOW(AIRCRAFT_HINDENBURG))
#define ALLOW_LIGHT (ALLOW(AIRCRAFT_CESSNA) | ALLOW(AIRCRAFT_EXTRA) | ALLOW(AIRCRAFT_SPITFIRE) | ALLOW(AIRCRAFT_FOKKER))
#define ALLOW_FIGHTERS (ALLOW(AIRCRAFT_F16) | ALLOW(AIRCRAFT_TYPHOON) | ALLOW(AIRCRAFT_TOMCAT) | ALLOW(AIRCRAFT_BERKUT))
#define ALLOW_SUPERSONIC (ALLOW_FIGHTERS | ALLOW(AIRCRAFT_SR71) | ALLOW(AIRCRAFT_CONCORDE) | ALLOW(AIRCRAFT_TU144))
#define ALLOW_AIRLINERS (ALLOW(AIRCRAFT_A320) | ALLOW(AIRCRAFT_JUMBO) | ALLOW(AIRCRAFT_BELUGA) | ALLOW(AIRCRAFT_MRIYA))

typedef enum LevelKind { KIND_RINGS, KIND_LANDING, KIND_RESTRICTED, KIND_RESCUE, KIND_DELIVERY, KIND_SPEED, KIND_ALTITUDE, KIND_TAKEOFF, KIND_FORMATION, KIND_FINAL } LevelKind;

typedef enum TaskType {
    TASK_NONE,
    TASK_RING,      // Fly through a ring.
    TASK_GATE,      // Pass a point of the route.
    TASK_LAND,      // Stop on the runway, pad or ship nearest to (x, z).
    TASK_HOVER,     // Hold still above a point.
    TASK_CLIMB,     // Reach a height above the sea.
    TASK_SPEED,     // Reach a speed.
    TASK_DROP,      // Pass low over a point, and the load falls on its own.
    TASK_TOUCH,     // Touch a runway with the wheels. There is no need to stop.
    TASK_DITCH,     // Stop on the water.
    TASK_FOLLOW,    // Stay close behind another aircraft.
    TASK_MOOR       // Hold the nose of an airship at the top of a mast.
} TaskType;

typedef struct Task {
    TaskType type;
    float x, height, z;     // Height above the ground or the sea.
    float radius;
    float yaw, pitch;       // Degrees. Which way a ring faces, or the best course to come down on the water.
    float speed;            // m/s. Only for TASK_SPEED.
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
    float startSpeed;                               // m/s. The most that it starts with in the air, or 0 for the usual speed.
    unsigned allowed;
    AircraftId recommended;
    bool followPath;                // x is measured from the center of the valley, canyon or pass.
    bool aerobatic;
    bool engineFailure;
    bool ditching;                  // The aircraft floats, and its wheels stay up.
    const char *load;               // What it drops or lifts, such as "Water".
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
