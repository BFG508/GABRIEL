#include "levels.h"

#include <string.h>

// Short names for the files of the missions.
#define FIT_SMALL (ALLOW_LIGHT | ALLOW_HELICOPTERS)
#define ALLOW_LARGE (ALLOW_AIRLINERS | ALLOW(AIRCRAFT_B2) | ALLOW(AIRCRAFT_CONCORDE) | ALLOW(AIRCRAFT_TU144))
#define RING(px, h, pz, r, ry) { .type = TASK_RING, .x = (px), .height = (h), .z = (pz), .radius = (r), .yaw = (ry) }
#define RING_TILTED(px, h, pz, r, ry, rp) { .type = TASK_RING, .x = (px), .height = (h), .z = (pz), .radius = (r), .yaw = (ry), .pitch = (rp) }
#define GATE(px, h, pz) { .type = TASK_GATE, .x = (px), .height = (h), .z = (pz), .radius = 130.0f }
#define LAND(px, pz) { .type = TASK_LAND, .x = (px), .z = (pz) }
#define HOVER(px, pz) { .type = TASK_HOVER, .x = (px), .z = (pz), .height = 14.0f, .radius = 16.0f }
#define CLIMB(px, h, pz) { .type = TASK_CLIMB, .x = (px), .height = (h), .z = (pz), .radius = 1.0f }
#define SPEED(px, pz, v) { .type = TASK_SPEED, .x = (px), .height = 1.0f, .z = (pz), .radius = 1.0f, .speed = (v) }
#define DROP(px, pz) { .type = TASK_DROP, .x = (px), .z = (pz), .height = 90.0f, .radius = 60.0f }
#define TOUCH(px, pz) { .type = TASK_TOUCH, .x = (px), .z = (pz), .height = 1.0f, .radius = 1.0f }
#define DITCH(px, pz, ry) { .type = TASK_DITCH, .x = (px), .z = (pz), .height = 1.0f, .radius = 1.0f, .yaw = (ry) }
#define FOLLOW(px, pz) { .type = TASK_FOLLOW, .x = (px), .z = (pz), .height = 1.0f, .radius = 60.0f }
#define MOOR(px, pz) { .type = TASK_MOOR, .x = (px), .z = (pz), .height = 1.0f, .radius = 15.0f }

// Each file of the folder levels/ is one mission.
static const LevelDef levels[] = {
#include "../levels/all.h"
};

// The compiler stops here when there are more missions than MAX_LEVELS.
typedef char LevelsFit[COUNT_OF(levels) <= MAX_LEVELS ? 1 : -1];

int GetLevelCount(void) { return COUNT_OF(levels); }

const LevelDef *GetLevel(int index) {
    if (index < 0 || index >= COUNT_OF(levels)) index = 0;
    return &levels[index];
}

const char *GetLevelKindName(LevelKind kind) {
    switch (kind) {
        case KIND_RINGS: return "Rings";
        case KIND_LANDING: return "Landing";
        case KIND_RESTRICTED: return "Restricted";
        case KIND_RESCUE: return "Rescue";
        case KIND_DELIVERY: return "Delivery";
        case KIND_SPEED: return "Speed";
        case KIND_ALTITUDE: return "Altitude";
        case KIND_TAKEOFF: return "Takeoff";
        case KIND_FORMATION: return "Formation";
        case KIND_FINAL: default: return "Final";
    }
}

int GetTaskCount(const LevelDef *level) {
    int count = 0;
    while (count < MAX_TASKS && level->tasks[count].type != TASK_NONE) count++;
    return count;
}

int FindLevel(const char *key) {
    for (int i = 0; i < COUNT_OF(levels); i++) if (strcmp(levels[i].key, key) == 0) return i;
    return -1;
}

float GetLevelPathOffset(const LevelDef *level, float z) { return level->followPath ? GetMapPathCenter(level->map, z) : 0.0f; }
