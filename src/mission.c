#include "mission.h"

#include <math.h>
#include <stddef.h>

#define DETECTION_TIME 3.0f     // Seconds in sight before the radar locks on.
#define HOVER_TIME 5.0f
#define STOP_TIME 1.2f
#define CLIP_PENALTY 3.0f
#define FOLLOW_TIME 8.0f
#define MOOR_TIME 3.0f

static float SurfaceHeight(const World *world, float x, float z) {
    return fmaxf(GetTerrainHeight(world, x, z), world->waterLevel);
}

static bool IsLandable(ObjectType type) {
    return type == OBJECT_RUNWAY || type == OBJECT_HELIPAD || type == OBJECT_CARRIER ||
           type == OBJECT_FRIGATE || type == OBJECT_HOSPITAL;
}

static bool FitsTask(TaskType task, ObjectType type) {
    if (task == TASK_MOOR) return type == OBJECT_MAST;
    if (task == TASK_FOLLOW) return type == OBJECT_AIRPLANE;
    return IsLandable(type);
}

static int FindPlace(const World *world, TaskType task, float x, float z) {
    int best = -1;
    float bestDistance = 1.0e12f;
    for (int i = 0; i < world->objectCount; i++) {
        const WorldObject *object = &world->objects[i];
        float dx = object->x - x, dz = object->z - z;
        float distance = dx * dx + dz * dz;
        if (FitsTask(task, object->type) && distance < bestDistance) {
            best = i;
            bestDistance = distance;
        }
    }
    return best;
}

static Vector3 LandingPoint(const WorldObject *object) {
    if (object->type == OBJECT_MAST) return ObjectToWorld(object, (Vector3){ 0.0f, MAST_HEIGHT, 0.0f });
    // Below the wake of the airplane ahead, and with room to see all of it.
    if (object->type == OBJECT_AIRPLANE) return ObjectToWorld(object, (Vector3){ 0.0f, -14.0f, 95.0f });
    // The helipad of the frigate is at its stern.
    Vector3 local = { 0.0f, GetDeckHeight(object->type), object->type == OBJECT_FRIGATE ? 48.0f : 0.0f };
    return ObjectToWorld(object, local);
}

static void PlaceTargets(Mission *mission, const World *world) {
    const LevelDef *level = mission->level;
    for (int i = 0; i < mission->taskCount; i++) {
        const Task *task = &level->tasks[i];
        mission->targetObjects[i] = -1;
        if (task->type == TASK_LAND || task->type == TASK_TOUCH || task->type == TASK_FOLLOW || task->type == TASK_MOOR) {
            int object = FindPlace(world, task->type, task->x, task->z);
            mission->targetObjects[i] = object;
            if (object >= 0) mission->targets[i] = LandingPoint(&world->objects[object]);
            continue;
        }
        float x = task->x + GetLevelPathOffset(level, task->z);
        mission->targets[i] = (Vector3){ x, SurfaceHeight(world, x, task->z) + task->height, task->z };
    }
}

void RestartMission(Mission *mission, World *world, Flight *flight, AircraftId aircraft, bool assisted) {
    const LevelDef *level = mission->level;
    int index = mission->levelIndex;
    *mission = (Mission){ .level = level, .levelIndex = index, .state = MISSION_READY, .taskCount = GetTaskCount(level) };
    ResetObjects(world);
    PlaceTargets(mission, world);

    float x = level->startX + GetLevelPathOffset(level, level->startZ);
    bool onGround = level->startHeight <= 0.0f;
    float y = SurfaceHeight(world, x, level->startZ) + level->startHeight;
    const AircraftSpec *spec = GetAircraft(aircraft);
    float yaw = level->startYaw;
    if (level->followPath) {
        // Face along the valley instead of straight north.
        float ahead = GetMapPathCenter(level->map, level->startZ - 200.0f) - GetMapPathCenter(level->map, level->startZ);
        yaw = -atan2f(ahead, 200.0f) * RAD2DEG;
    }
    float speed = spec->cruiseSpeed * 0.9f * GetThinAir(y);
    if (level->startSpeed > 0.0f) speed = fminf(speed, level->startSpeed);
    StartFlight(flight, world, aircraft, (Vector3){ x, y, level->startZ }, yaw, speed, onGround, assisted);
    flight->aerobatic = level->aerobatic;
    flight->ditching = level->ditching;
    if (level->engineFailure) {
        flight->engineFailed = true;
        flight->throttle = flight->power = 0.0f;
    }
    mission->lastPosition = mission->start = flight->position;
    mission->wasOnGround = onGround;
}

bool StartMission(Mission *mission, World *world, Flight *flight, int levelIndex, AircraftId aircraft, bool assisted) {
    const LevelDef *level = GetLevel(levelIndex);
    int objectCount = 0;
    while (objectCount < MAX_LEVEL_OBJECTS && (level->objects[objectCount].x != 0.0f || level->objects[objectCount].z != 0.0f)) objectCount++;
    if (!InitWorld(world, level->map, level->timeOfDay, level->weather, level->objects, objectCount)) return false;
    *mission = (Mission){ .level = level, .levelIndex = levelIndex };
    RestartMission(mission, world, flight, aircraft, assisted);
    return true;
}

Vector3 GetRingNormal(const Task *task) {
    float yaw = task->yaw * DEG2RAD, pitch = task->pitch * DEG2RAD;
    return (Vector3){ -sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch) };
}

bool HasTarget(const Task *task) { return task->type != TASK_CLIMB && task->type != TASK_SPEED; }

Vector3 GetNose(const Flight *flight) { return Vector3Add(flight->position, Vector3Scale(GetForward(flight), flight->spec->length * 0.5f)); }

static void CompleteTask(Mission *mission) {
    mission->events |= EVENT_TASK_DONE;
    mission->hold = 0.0f;
    mission->current++;
    if (mission->current >= mission->taskCount) {
        mission->state = MISSION_WON;
        mission->result = "Mission Complete";
        mission->events |= EVENT_WON;
    }
}

static void Lose(Mission *mission, const char *reason) {
    mission->state = MISSION_LOST;
    mission->result = reason;
    mission->events |= EVENT_LOST;
}

static void CheckRing(Mission *mission, Vector3 position) {
    const Task *task = &mission->level->tasks[mission->current];
    Vector3 center = mission->targets[mission->current];
    Vector3 normal = GetRingNormal(task);
    float before = Vector3DotProduct(Vector3Subtract(mission->lastPosition, center), normal);
    float after = Vector3DotProduct(Vector3Subtract(position, center), normal);
    if ((before < 0.0f) == (after < 0.0f)) return;
    // The path crossed the plane of the ring during this step. Find out where.
    float t = before / (before - after);
    Vector3 crossing = Vector3Lerp(mission->lastPosition, position, t);
    float distance = Vector3Distance(crossing, center);
    if (distance > task->radius * 1.08f) return;
    if (distance > task->radius * 0.93f && mission->clipCooldown <= 0.0f) {
        mission->penalty += CLIP_PENALTY;
        mission->clipCooldown = 1.0f;
        mission->events |= EVENT_CLIPPED;
    }
    CompleteTask(mission);
}

static float DistanceToLeg(Vector3 position, Vector3 from, Vector3 to) {
    Vector2 a = { from.x, from.z }, p = { position.x, position.z };
    Vector2 leg = { to.x - from.x, to.z - from.z };
    float t = Saturate(Vector2DotProduct(Vector2Subtract(p, a), leg) / fmaxf(Vector2LengthSqr(leg), 1.0f));
    return Vector2Distance(p, Vector2Add(a, Vector2Scale(leg, t)));
}

// Distance to the leg being flown or to the next one, whichever is closer.
static float DistanceToRoute(const Mission *mission, Vector3 position) {
    int i = mission->current;
    Vector3 from = i > 0 ? mission->targets[i - 1] : mission->start;
    float distance = DistanceToLeg(position, from, mission->targets[i]);
    if (i + 1 < mission->taskCount) distance = fminf(distance, DistanceToLeg(position, mission->targets[i], mission->targets[i + 1]));
    return distance;
}

static bool IsSeen(const Mission *mission, const Flight *flight) {
    const LevelDef *level = mission->level;
    float height = flight->heightAboveGround;
    if (level->ceiling > 0.0f && height > level->ceiling) return true;
    if (level->corridor > 0.0f && DistanceToRoute(mission, flight->position) > level->corridor) return true;
    for (int i = 0; i < MAX_RADARS; i++) {
        const Radar *radar = &level->radars[i];
        if (radar->radius <= 0.0f || height < 35.0f) continue;      // Very low flight hides below the radar.
        float dx = flight->position.x - radar->x, dz = flight->position.z - radar->z;
        if (dx * dx + dz * dz < radar->radius * radar->radius) return true;
    }
    return false;
}

// Fills up while the pilot does it right, and goes down at half the speed.
static void Hold(Mission *mission, bool right, float seconds, float dt) {
    mission->hold = Saturate(mission->hold + (right ? dt : -dt * 0.5f) / seconds);
    if (mission->hold >= 1.0f) CompleteTask(mission);
}

static void StepTask(Mission *mission, const Flight *flight, float dt) {
    const Task *task = &mission->level->tasks[mission->current];
    Vector3 target = mission->targets[mission->current];
    switch (task->type) {
        case TASK_RING: CheckRing(mission, flight->position); break;
        case TASK_GATE: {
            float dx = flight->position.x - target.x, dz = flight->position.z - target.z;
            if (dx * dx + dz * dz < task->radius * task->radius) CompleteTask(mission);
        } break;
        case TASK_LAND: {
            bool there = flight->onGround && flight->ground.object == mission->targetObjects[mission->current];
            bool stopped = there && GetGroundSpeed(flight) < 1.5f;
            mission->hold = stopped ? mission->hold + dt / STOP_TIME : 0.0f;
            if (mission->hold >= 1.0f) CompleteTask(mission);
        } break;
        case TASK_HOVER: {
            float dx = flight->position.x - target.x, dz = flight->position.z - target.z;
            float height = flight->position.y - (target.y - task->height);
            bool steady = dx * dx + dz * dz < task->radius * task->radius && height > 2.0f && height < 32.0f &&
                          Vector3Length(flight->velocity) < 3.5f;
            Hold(mission, steady, HOVER_TIME, dt);
        } break;
        case TASK_CLIMB:
            mission->hold = Saturate(flight->altitude / task->height);
            if (mission->hold >= 1.0f) CompleteTask(mission);
            break;
        case TASK_SPEED:
            mission->hold = Saturate(flight->airspeed / task->speed);
            if (mission->hold >= 1.0f) CompleteTask(mission);
            break;
        case TASK_DROP: {
            float dx = flight->position.x - target.x, dz = flight->position.z - target.z;
            if (dx * dx + dz * dz < task->radius * task->radius && flight->position.y < target.y) CompleteTask(mission);
        } break;
        case TASK_TOUCH:
            if (flight->onGround && flight->ground.object == mission->targetObjects[mission->current]) CompleteTask(mission);
            break;
        case TASK_DITCH: {
            bool stopped = flight->onGround && flight->ground.surface == SURFACE_WATER && GetGroundSpeed(flight) < 1.5f;
            mission->hold = stopped ? mission->hold + dt / STOP_TIME : 0.0f;
            if (mission->hold >= 1.0f) CompleteTask(mission);
        } break;
        case TASK_FOLLOW: Hold(mission, Vector3Distance(flight->position, target) < task->radius, FOLLOW_TIME, dt); break;
        case TASK_MOOR: {
            Vector3 nose = GetNose(flight);
            float dx = nose.x - target.x, dz = nose.z - target.z;
            bool near = dx * dx + dz * dz < task->radius * task->radius && fabsf(nose.y - target.y) < 10.0f;
            Hold(mission, near && Vector3Length(flight->velocity) < 3.0f, MOOR_TIME, dt);
        } break;
        case TASK_NONE: default: break;
    }
}

void StepMission(Mission *mission, World *world, Flight *flight, PilotInput input) {
    const float dt = FLIGHT_STEP;
    mission->events = EVENT_NONE;
    if (mission->state == MISSION_READY) {
        bool touched = input.pitch != 0.0f || input.roll != 0.0f || input.yaw != 0.0f || input.throttleChange != 0.0f;
        if (!touched) return;
        mission->state = MISSION_RUNNING;
    }
    UpdateWorld(world, dt);
    for (int i = mission->current; i < mission->taskCount; i++) {
        if (mission->targetObjects[i] >= 0) mission->targets[i] = LandingPoint(&world->objects[mission->targetObjects[i]]);
    }

    if (mission->state == MISSION_LOST) {
        // Nobody can fly on after a failed mission.
        mission->endTimer += dt;
        if (flight->crash == CRASH_NONE) StepFlight(flight, world, (PilotInput){ .throttleSet = -1.0f }, dt);
        return;
    }
    StepFlight(flight, world, input, dt);
    if (flight->onGround && !mission->wasOnGround) mission->events |= EVENT_TOUCHDOWN;
    mission->wasOnGround = flight->onGround;

    if (mission->state == MISSION_WON) {
        mission->endTimer += dt;
        return;
    }
    mission->time += dt;
    mission->clipCooldown -= dt;
    if (flight->crash != CRASH_NONE) {
        Lose(mission, GetCrashText(flight->crash));
        return;
    }
    if (mission->level->timeLimit > 0.0f && GetMissionTime(mission) > mission->level->timeLimit) {
        Lose(mission, "Out of Time");
        return;
    }
    mission->exposed = IsSeen(mission, flight);
    mission->detection = Saturate(mission->detection + (mission->exposed ? dt : -dt * 0.4f) / DETECTION_TIME);
    if (mission->detection >= 1.0f) {
        Lose(mission, "The Radar Found You");
        return;
    }
    int task = mission->current;
    StepTask(mission, flight, dt);
    mission->lastPosition = flight->position;
    if (mission->current == task) return;
    if (mission->level->tasks[task].type == TASK_DROP) DropLoad(world, flight->position, flight->velocity);
    if (mission->level->tasks[task].type == TASK_HOVER && mission->targetObjects[task] >= 0) world->objects[mission->targetObjects[task]].over = true;
}

float GetMissionTime(const Mission *mission) { return mission->time + mission->penalty; }

float GetTimeLeft(const Mission *mission) {
    if (mission->level->timeLimit <= 0.0f) return -1.0f;
    return fmaxf(mission->level->timeLimit - GetMissionTime(mission), 0.0f);
}

int GetMedal(const LevelDef *level, float time) {
    for (int i = 0; i < 3; i++) {
        if (time <= level->medals[i]) return i;
    }
    return 3;
}

const char *GetTaskText(const Mission *mission) {
    if (mission->current >= mission->taskCount) return "Mission Complete";
    switch (mission->level->tasks[mission->current].type) {
        case TASK_RING: return TextFormat("Fly Through Ring %d of %d", mission->current + 1, mission->taskCount);
        case TASK_GATE: return TextFormat("Follow the Route: %d of %d", mission->current + 1, mission->taskCount);
        case TASK_HOVER: return TextFormat("Hover Over the %s", mission->level->load != NULL ? mission->level->load : "Climber");
        case TASK_CLIMB: return TextFormat("Climb to %d m", (int)mission->level->tasks[mission->current].height);
        case TASK_SPEED: return TextFormat("Fly at %d km/h", (int)ceilf(mission->level->tasks[mission->current].speed * 3.6f));
        case TASK_DROP: return TextFormat("Fly Low and Drop the %s: %d of %d", mission->level->load != NULL ? mission->level->load : "Parcel", mission->current + 1, mission->taskCount);
        case TASK_TOUCH: return TextFormat("Touch the Runway and Go: %d of %d", mission->current + 1, mission->taskCount);
        case TASK_DITCH: return "Come Down on the Water";
        case TASK_FOLLOW: return "Stay Close Behind It";
        case TASK_MOOR: return "Hold the Nose at the Mast";
        case TASK_LAND: {
            switch (mission->level->kind) {
                case KIND_DELIVERY: {
                    int parcels = 0, number = 0;
                    for (int i = 0; i < mission->taskCount; i++) {
                        if (mission->level->tasks[i].type != TASK_LAND) continue;
                        parcels++;
                        if (i <= mission->current) number++;
                    }
                    return parcels > 1 ? TextFormat("Deliver Parcel %d of %d", number, parcels) : "Deliver the Load";
                }
                case KIND_RESCUE: return "Land With the Survivors";
                case KIND_RINGS: case KIND_LANDING: case KIND_RESTRICTED: case KIND_SPEED: case KIND_ALTITUDE: case KIND_TAKEOFF: case KIND_FORMATION: case KIND_FINAL: default: return "Land and Stop";
            }
        }
        case TASK_NONE: default: return "";
    }
}
