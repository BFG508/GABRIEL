#include "world.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "worker.h"

#define GRID (TERRAIN_CELLS + 1)

// --- Map layouts -----------------------------------------------------------

typedef struct Island { float x, z, radius, height; } Island;

static const Island islands[] = {
    { 0.0f, 0.0f, 2000.0f, 130.0f },        { 4300.0f, -2900.0f, 1700.0f, 520.0f },
    { -3500.0f, -3300.0f, 1350.0f, 150.0f }, { -3000.0f, 3300.0f, 1250.0f, 110.0f },
    { 3000.0f, 3900.0f, 1300.0f, 140.0f },   { 300.0f, -6900.0f, 1700.0f, 610.0f },
    { 7000.0f, 1300.0f, 1200.0f, 320.0f },   { -7200.0f, -400.0f, 1300.0f, 380.0f },
};

static const WorldObject valleyObjects[] = {
    { .type = OBJECT_RUNWAY, .x = 0.0f, .z = 0.0f, .length = 2200.0f, .width = 46.0f },
    { .type = OBJECT_TOWER, .x = 150.0f, .z = 120.0f },
    { .type = OBJECT_HANGAR, .x = 170.0f, .z = -40.0f, .yaw = 90.0f },
    { .type = OBJECT_HANGAR, .x = 170.0f, .z = -100.0f, .yaw = 90.0f },
    { .type = OBJECT_HANGAR, .x = 170.0f, .z = -160.0f, .yaw = 90.0f },
    { .type = OBJECT_WINDSOCK, .x = -60.0f, .z = 700.0f },
    { .type = OBJECT_WINDSOCK, .x = -60.0f, .z = -700.0f },
    { .type = OBJECT_RADAR, .x = 230.0f, .z = 220.0f },
    { .type = OBJECT_HELIPAD, .x = 110.0f, .z = 300.0f, .width = 26.0f },
    { .type = OBJECT_HOUSE, .x = 860.0f, .z = -2300.0f, .yaw = 20.0f },
    { .type = OBJECT_HOUSE, .x = 910.0f, .z = -2340.0f, .yaw = 80.0f },
    { .type = OBJECT_HOUSE, .x = 840.0f, .z = -2380.0f, .yaw = -15.0f },
    { .type = OBJECT_HOUSE, .x = 930.0f, .z = -2270.0f, .yaw = 45.0f },
    { .type = OBJECT_HOUSE, .x = 800.0f, .z = -2320.0f, .yaw = 110.0f },
    { .type = OBJECT_HOUSE, .x = 890.0f, .z = -2430.0f, .yaw = 5.0f },
    { .type = OBJECT_HOUSE, .x = 700.0f, .z = 1700.0f, .yaw = 30.0f },
    { .type = OBJECT_HOUSE, .x = 745.0f, .z = 1735.0f, .yaw = -40.0f },
};

static const WorldObject islandObjects[] = {
    { .type = OBJECT_RUNWAY, .x = 0.0f, .z = 0.0f, .length = 1900.0f, .width = 46.0f },
    { .type = OBJECT_TOWER, .x = 130.0f, .z = 100.0f },
    { .type = OBJECT_HANGAR, .x = 150.0f, .z = -30.0f, .yaw = 90.0f },
    { .type = OBJECT_HANGAR, .x = 150.0f, .z = -90.0f, .yaw = 90.0f },
    { .type = OBJECT_WINDSOCK, .x = -55.0f, .z = 600.0f },
    { .type = OBJECT_RADAR, .x = 210.0f, .z = 180.0f },
    { .type = OBJECT_HELIPAD, .x = 105.0f, .z = 260.0f, .width = 26.0f },
    { .type = OBJECT_RUNWAY, .x = -3500.0f, .z = -3300.0f, .yaw = 25.0f, .length = 1200.0f, .width = 34.0f },
    { .type = OBJECT_RUNWAY, .x = -3000.0f, .z = 3300.0f, .yaw = -30.0f, .length = 1200.0f, .width = 34.0f },
    { .type = OBJECT_RUNWAY, .x = 3000.0f, .z = 3900.0f, .yaw = 60.0f, .length = 1200.0f, .width = 34.0f },
    { .type = OBJECT_HOUSE, .x = -3380.0f, .z = -3240.0f, .yaw = 25.0f },
    { .type = OBJECT_HOUSE, .x = -3365.0f, .z = -3290.0f, .yaw = 30.0f },
    { .type = OBJECT_HOUSE, .x = -2900.0f, .z = 3230.0f, .yaw = -30.0f },
    { .type = OBJECT_HOUSE, .x = 2960.0f, .z = 3790.0f, .yaw = 60.0f },
};

static const WorldObject canyonObjects[] = {
    { .type = OBJECT_RUNWAY, .x = 3600.0f, .z = 0.0f, .length = 3000.0f, .width = 60.0f },
    { .type = OBJECT_TOWER, .x = 3760.0f, .z = 120.0f },
    { .type = OBJECT_HANGAR, .x = 3790.0f, .z = -40.0f, .yaw = 90.0f },
    { .type = OBJECT_HANGAR, .x = 3790.0f, .z = -100.0f, .yaw = 90.0f },
    { .type = OBJECT_RADAR, .x = 3860.0f, .z = 240.0f },
    { .type = OBJECT_WINDSOCK, .x = 3530.0f, .z = 900.0f },
};

static const WorldObject alpsObjects[] = {
    { .type = OBJECT_RUNWAY, .x = 0.0f, .z = 0.0f, .length = 2000.0f, .width = 46.0f },
    { .type = OBJECT_TOWER, .x = 140.0f, .z = 120.0f },
    { .type = OBJECT_HANGAR, .x = 160.0f, .z = -40.0f, .yaw = 90.0f },
    { .type = OBJECT_HANGAR, .x = 160.0f, .z = -100.0f, .yaw = 90.0f },
    { .type = OBJECT_WINDSOCK, .x = -60.0f, .z = 700.0f },
    { .type = OBJECT_HOSPITAL, .x = 190.0f, .z = 420.0f },
    { .type = OBJECT_HOUSE, .x = 300.0f, .z = 520.0f, .yaw = 15.0f },
    { .type = OBJECT_HOUSE, .x = 340.0f, .z = 470.0f, .yaw = 70.0f },
    { .type = OBJECT_HOUSE, .x = 320.0f, .z = 590.0f, .yaw = -25.0f },
    { .type = OBJECT_HOUSE, .x = 260.0f, .z = 610.0f, .yaw = 40.0f },
};

const char *GetMapName(MapId map) {
    static const char *const names[MAP_COUNT] = { "Green Valley", "Coral Islands", "Red Canyon", "White Peaks" };
    return ((int)map >= 0 && map < MAP_COUNT) ? names[map] : "Unknown";
}

float GetMapWaterLevel(MapId map) { return map == MAP_VALLEY || map == MAP_ISLANDS ? 0.0f : NO_WATER; }

float GetMapPathCenter(MapId map, float z) {
    switch (map) {
        case MAP_VALLEY: return 500.0f * sinf(z / 2600.0f);
        case MAP_CANYON: return 620.0f * sinf(z / 1500.0f) + 260.0f * sinf(z / 640.0f + 1.0f);
        case MAP_ALPS: return 650.0f * sinf(z / 2100.0f);
        default: return 0.0f;
    }
}

// --- Terrain ---------------------------------------------------------------

static float ValleyHeight(float x, float z) {
    float fromCenter = fabsf(x - GetMapPathCenter(MAP_VALLEY, z));
    float hills = 26.0f + Fbm2(x / 1500.0f, z / 1500.0f, 5, 11U) * 46.0f;
    float mountains = SmoothStep(1300.0f, 5200.0f, fromCenter);
    float height = hills + mountains * (Ridge2(x / 3000.0f, z / 3000.0f, 6, 23U) * 1250.0f);
    // A river runs west of the airfield.
    float river = fabsf(x - GetMapPathCenter(MAP_VALLEY, z) + 1000.0f + 160.0f * sinf(z / 700.0f));
    return Lerp(-7.0f, height, SmoothStep(45.0f, 420.0f, river));
}

static float IslandsHeight(float x, float z) {
    float height = -45.0f;
    float warpX = x + Fbm2(x / 900.0f, z / 900.0f, 3, 71U) * 420.0f;
    float warpZ = z + Fbm2(x / 900.0f + 40.0f, z / 900.0f, 3, 72U) * 420.0f;
    for (int i = 0; i < COUNT_OF(islands); i++) {
        float dx = warpX - islands[i].x, dz = warpZ - islands[i].z;
        float t = 1.0f - sqrtf(dx * dx + dz * dz) / islands[i].radius;
        if (t <= -0.35f) continue;
        float shore = SmoothStep(-0.35f, 0.22f, t) * 57.0f - 45.0f;
        float inland = powf(Saturate(t), 1.7f) * islands[i].height;
        float detail = Ridge2(x / 900.0f, z / 900.0f, 5, 73U);
        height = fmaxf(height, shore + inland * (0.55f + 0.75f * detail));
    }
    return height;
}

static float CanyonHeight(float x, float z) {
    float wall = Fbm2(x / 420.0f, z / 420.0f, 4, 31U) * 90.0f;
    float d = fabsf(x - GetMapPathCenter(MAP_CANYON, z)) + wall;
    float plateau = 330.0f + Fbm2(x / 2200.0f, z / 2200.0f, 4, 32U) * 90.0f;
    float mesas = SmoothStep(0.12f, 0.22f, Noise2(x / 1500.0f, z / 1500.0f, 35U)) * 150.0f * SmoothStep(500.0f, 900.0f, d);
    // Two terraces between the canyon floor and the plateau.
    float rise = 0.45f * SmoothStep(130.0f, 215.0f, d) + 0.55f * SmoothStep(270.0f, 370.0f, d);
    float floorHeight = 24.0f + Fbm2(x / 260.0f, z / 260.0f, 3, 33U) * 12.0f;
    return Lerp(floorHeight, plateau + mesas, rise);
}

static float AlpsHeight(float x, float z) {
    float d = fabsf(x - GetMapPathCenter(MAP_ALPS, z));
    float slope = SmoothStep(380.0f, 3400.0f, d);
    float ridges = Ridge2(x / 3400.0f, z / 3400.0f, 7, 41U);
    float foothills = 120.0f + Fbm2(x / 700.0f, z / 700.0f, 4, 42U) * 34.0f;
    return foothills + slope * (420.0f + ridges * 2300.0f);
}

float GetNaturalHeight(MapId map, float x, float z) {
    float height = 0.0f, plain = 0.0f;
    switch (map) {
        case MAP_VALLEY: height = ValleyHeight(x, z); plain = 18.0f; break;
        case MAP_ISLANDS: height = IslandsHeight(x, z); plain = -45.0f; break;
        case MAP_CANYON: height = CanyonHeight(x, z); plain = 60.0f; break;
        case MAP_ALPS: height = AlpsHeight(x, z); plain = 120.0f; break;
        case MAP_COUNT: default: break;
    }
    // The last stretch blends into a plain, which the renderer extends to the horizon.
    float edge = fmaxf(fabsf(x), fabsf(z));
    return Lerp(height, plain, SmoothStep(TERRAIN_HALF_SIZE - 2000.0f, TERRAIN_HALF_SIZE - 80.0f, edge));
}

Vector3 ObjectToWorld(const WorldObject *object, Vector3 local) {
    float c = cosf(object->heading), s = sinf(object->heading);
    return (Vector3){ object->position.x + local.x * c + local.z * s, object->position.y + local.y,
                      object->position.z - local.x * s + local.z * c };
}

Vector3 WorldToObject(const WorldObject *object, Vector3 point) {
    float c = cosf(object->heading), s = sinf(object->heading);
    float dx = point.x - object->position.x, dz = point.z - object->position.z;
    return (Vector3){ dx * c - dz * s, point.y - object->position.y, dx * s + dz * c };
}

static bool IsShip(ObjectType type) { return type == OBJECT_CARRIER || type == OBJECT_FRIGATE; }

// Half sizes of the ground that must be level around an object, or 0 for none.
static Vector2 GetFootprint(const WorldObject *object) {
    switch (object->type) {
        case OBJECT_RUNWAY: return (Vector2){ object->width * 0.5f + 60.0f, object->length * 0.5f + 90.0f };
        case OBJECT_HELIPAD: return (Vector2){ object->width * 0.5f + 12.0f, object->width * 0.5f + 12.0f };
        case OBJECT_HOSPITAL: return (Vector2){ 45.0f, 45.0f };
        case OBJECT_HANGAR: return (Vector2){ 45.0f, 45.0f };
        case OBJECT_TOWER: case OBJECT_RADAR: return (Vector2){ 25.0f, 25.0f };
        case OBJECT_HOUSE: return (Vector2){ 14.0f, 14.0f };
        case OBJECT_MAST: return (Vector2){ 90.0f, 90.0f };
        case OBJECT_CARRIER: case OBJECT_FRIGATE: case OBJECT_WINDSOCK: case OBJECT_CLIMBER:
        case OBJECT_RAFT: case OBJECT_FIRE: case OBJECT_AIRPLANE: case OBJECT_PARCEL: case OBJECT_TYPE_COUNT: default: return (Vector2){ 0.0f, 0.0f };
    }
}

static void FlattenAround(World *world, const WorldObject *object) {
    Vector2 half = GetFootprint(object);
    if (half.x <= 0.0f) return;
    bool isRunway = object->type == OBJECT_RUNWAY;
    float margin = isRunway ? 420.0f : 90.0f;
    float reach = sqrtf(half.x * half.x + half.y * half.y) + margin;
    int minX = (int)ClampF((object->x - reach + TERRAIN_HALF_SIZE) / TERRAIN_CELL_SIZE, 0.0f, TERRAIN_CELLS);
    int maxX = (int)ClampF((object->x + reach + TERRAIN_HALF_SIZE) / TERRAIN_CELL_SIZE + 1.0f, 0.0f, TERRAIN_CELLS);
    int minZ = (int)ClampF((object->z - reach + TERRAIN_HALF_SIZE) / TERRAIN_CELL_SIZE, 0.0f, TERRAIN_CELLS);
    int maxZ = (int)ClampF((object->z + reach + TERRAIN_HALF_SIZE) / TERRAIN_CELL_SIZE + 1.0f, 0.0f, TERRAIN_CELLS);
    // The ground sits a little below runways and pads so that they never flicker into each other.
    float level = object->position.y - ((isRunway || object->type == OBJECT_HELIPAD) ? 0.35f : 0.0f);
    for (int j = minZ; j <= maxZ; j++) {
        for (int i = minX; i <= maxX; i++) {
            Vector3 point = { (float)i * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE, 0.0f, (float)j * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE };
            Vector3 local = WorldToObject(object, point);
            // One extra cell keeps whole triangles flat under the edges.
            float dx = fmaxf(fabsf(local.x) - half.x - TERRAIN_CELL_SIZE, 0.0f);
            float dz = fmaxf(fabsf(local.z) - half.y - TERRAIN_CELL_SIZE, 0.0f);
            float weight = 1.0f - SmoothStep(0.0f, margin, sqrtf(dx * dx + dz * dz));
            float *height = &world->heights[j * GRID + i];
            *height = Lerp(*height, level, weight);
        }
    }
}

int GetMapObjects(MapId map, const WorldObject **objects) {
    switch (map) {
        case MAP_VALLEY: *objects = valleyObjects; return COUNT_OF(valleyObjects);
        case MAP_ISLANDS: *objects = islandObjects; return COUNT_OF(islandObjects);
        case MAP_CANYON: *objects = canyonObjects; return COUNT_OF(canyonObjects);
        case MAP_ALPS: *objects = alpsObjects; return COUNT_OF(alpsObjects);
        case MAP_COUNT: default: return 0;
    }
}

static void AddObjects(World *world, const WorldObject *objects, int count) {
    for (int i = 0; i < count && world->objectCount < MAX_WORLD_OBJECTS; i++) {
        WorldObject object = objects[i];
        object.heading = object.yaw * DEG2RAD;
        object.position = (Vector3){ object.x, 0.0f, object.z };
        object.velocity = (Vector3){ 0 };
        object.travel = 0.0f;
        world->objects[world->objectCount++] = object;
    }
}

bool InitWorld(World *world, MapId map, TimeOfDay timeOfDay, Weather weather,
               const WorldObject *extraObjects, int extraCount) {
    float *heights = world->heights;
    if (heights == NULL) heights = (float *)malloc(sizeof(float) * GRID * GRID);
    if (heights == NULL) return false;
    *world = (World){ .map = map, .timeOfDay = timeOfDay, .weather = weather, .heights = heights };
    world->waterLevel = GetMapWaterLevel(map);

    for (int j = 0; j < GRID; j++) {
        for (int i = 0; i < GRID; i++) {
            heights[j * GRID + i] = GetNaturalHeight(map, (float)i * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE,
                                                  (float)j * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE);
        }
        ShareTurn();
    }

    const WorldObject *mapObjects = NULL;
    int mapCount = GetMapObjects(map, &mapObjects);
    AddObjects(world, mapObjects, mapCount);
    AddObjects(world, extraObjects, extraCount);

    // Level the ground under runways first, then let the smaller objects settle on it.
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < world->objectCount; i++) {
            WorldObject *object = &world->objects[i];
            if ((object->type == OBJECT_RUNWAY) != (pass == 0)) continue;
            if (IsShip(object->type) || object->type == OBJECT_RAFT) {
                object->position.y = fmaxf(world->waterLevel, 0.0f);
                continue;
            }
            if (object->type == OBJECT_AIRPLANE) {
                object->position.y = object->height;
                world->traffic = true;
                continue;
            }
            object->position.y = GetTerrainHeight(world, object->x, object->z);
            if (map == MAP_ISLANDS) object->position.y = fmaxf(object->position.y, 6.0f);
            FlattenAround(world, object);
        }
    }
    UpdateWorld(world, 0.0f);
    return true;
}

void FreeWorld(World *world) {
    free(world->heights);
    *world = (World){ 0 };
}

void ResetObjects(World *world) {
    while (world->objectCount > 0 && world->objects[world->objectCount - 1].type == OBJECT_PARCEL) world->objectCount--;
    for (int i = 0; i < world->objectCount; i++) {
        world->objects[i].travel = 0.0f;
        world->objects[i].over = false;
    }
    world->time = 0.0f;
    UpdateWorld(world, 0.0f);
}

void DropLoad(World *world, Vector3 position, Vector3 velocity) {
    bool water = false;
    for (int i = 0; i < world->objectCount; i++) {
        WorldObject *object = &world->objects[i];
        if (object->type != OBJECT_FIRE || Vector3Distance(object->position, position) > 200.0f) continue;
        object->over = water = true;
    }
    if (water || world->objectCount >= MAX_WORLD_OBJECTS) return;
    position.y -= 3.0f;
    world->objects[world->objectCount++] = (WorldObject){ .type = OBJECT_PARCEL, .motion = MOTION_FALL, .position = position, .velocity = velocity };
}

static void Fall(const World *world, WorldObject *parcel, float dt) {
    // The parachute stops it soon, and then it goes down with the wind.
    Vector3 wanted = { world->weather.wind.x, -7.0f, world->weather.wind.z };
    parcel->velocity = Vector3Lerp(wanted, parcel->velocity, expf(-1.6f * dt));
    parcel->position = Vector3Add(parcel->position, Vector3Scale(parcel->velocity, dt));
    float ground = fmaxf(GetTerrainHeight(world, parcel->position.x, parcel->position.z), world->waterLevel);
    if (parcel->position.y > ground) return;
    parcel->position.y = ground;
    parcel->velocity = (Vector3){ 0 };
    parcel->motion = MOTION_NONE;
}

void UpdateWorld(World *world, float dt) {
    world->time += dt;
    for (int i = 0; i < world->objectCount; i++) {
        WorldObject *object = &world->objects[i];
        if (object->motion == MOTION_NONE) continue;
        if (object->motion == MOTION_FALL) { Fall(world, object, dt); continue; }
        float gained = object->speedGain * world->time;
        float speed = fabsf(object->speed) + ClampF(gained, 0.0f, fabsf(object->speed));
        float direction = object->speed < 0.0f ? -1.0f : 1.0f;
        object->travel += speed * dt;
        float yaw = object->yaw * DEG2RAD;
        if (object->motion == MOTION_STRAIGHT) {
            Vector3 forward = { -sinf(yaw), 0.0f, -cosf(yaw) };
            object->velocity = Vector3Scale(forward, speed * direction);
            object->position.x = object->x + forward.x * object->travel * direction;
            object->position.z = object->z + forward.z * object->travel * direction;
        } else {
            // The ship starts at (x, z) and circles around a center on its left (positive) or right side.
            float turned = object->travel / object->circleRadius * direction;
            float heading = yaw + turned;
            Vector3 left = { -cosf(yaw), 0.0f, sinf(yaw) };
            Vector3 center = { object->x + left.x * object->circleRadius * direction, 0.0f,
                               object->z + left.z * object->circleRadius * direction };
            object->heading = heading;
            object->position.x = center.x + cosf(heading) * object->circleRadius * direction;
            object->position.z = center.z - sinf(heading) * object->circleRadius * direction;
            object->velocity = (Vector3){ -sinf(heading) * speed, 0.0f, -cosf(heading) * speed };
        }
    }
}

// Heights are read from the same triangles that the renderer draws.
float GetTerrainHeight(const World *world, float x, float z) {
    float gx = ClampF((x + TERRAIN_HALF_SIZE) / TERRAIN_CELL_SIZE, 0.0f, TERRAIN_CELLS - 0.001f);
    float gz = ClampF((z + TERRAIN_HALF_SIZE) / TERRAIN_CELL_SIZE, 0.0f, TERRAIN_CELLS - 0.001f);
    int i = (int)gx, j = (int)gz;
    float fx = gx - (float)i, fz = gz - (float)j;
    const float *row = &world->heights[j * GRID + i];
    float h00 = row[0], h10 = row[1], h01 = row[GRID], h11 = row[GRID + 1];
    if (fx + fz <= 1.0f) return h00 + (h10 - h00) * fx + (h01 - h00) * fz;
    return h11 + (h01 - h11) * (1.0f - fx) + (h10 - h11) * (1.0f - fz);
}

Vector3 GetTerrainNormal(const World *world, float x, float z) {
    float e = TERRAIN_CELL_SIZE * 0.5f;
    float dx = GetTerrainHeight(world, x - e, z) - GetTerrainHeight(world, x + e, z);
    float dz = GetTerrainHeight(world, x, z - e) - GetTerrainHeight(world, x, z + e);
    return Vector3Normalize((Vector3){ dx, 2.0f * e, dz });
}

float GetDeckHeight(ObjectType type) {
    if (type == OBJECT_CARRIER) return 18.0f;
    if (type == OBJECT_FRIGATE) return 7.0f;
    if (type == OBJECT_HOSPITAL) return 16.0f;
    return 0.0f;
}

static bool IsOnDeck(const WorldObject *object, Vector3 local) {
    switch (object->type) {
        case OBJECT_RUNWAY: return fabsf(local.x) <= object->width * 0.5f && fabsf(local.z) <= object->length * 0.5f;
        case OBJECT_HELIPAD: return local.x * local.x + local.z * local.z <= object->width * object->width * 0.25f;
        case OBJECT_CARRIER: return fabsf(local.x) <= 36.0f && fabsf(local.z) <= 160.0f;
        case OBJECT_FRIGATE: return fabsf(local.x) <= 9.5f && local.z >= 30.0f && local.z <= 66.0f;
        case OBJECT_HOSPITAL: return fabsf(local.x) <= 14.0f && fabsf(local.z) <= 14.0f;
        case OBJECT_TOWER: case OBJECT_HANGAR: case OBJECT_WINDSOCK: case OBJECT_RADAR: case OBJECT_HOUSE:
        case OBJECT_CLIMBER: case OBJECT_RAFT: case OBJECT_FIRE: case OBJECT_MAST: case OBJECT_AIRPLANE: case OBJECT_PARCEL: case OBJECT_TYPE_COUNT: default: return false;
    }
}

GroundInfo GetGround(const World *world, float x, float y, float z) {
    GroundInfo ground = { .height = GetTerrainHeight(world, x, z), .normal = GetTerrainNormal(world, x, z),
                          .surface = SURFACE_TERRAIN, .object = -1 };
    if (ground.height < world->waterLevel) {
        ground.height = world->waterLevel;
        ground.normal = (Vector3){ 0.0f, 1.0f, 0.0f };
        ground.surface = SURFACE_WATER;
    }
    for (int i = 0; i < world->objectCount; i++) {
        const WorldObject *object = &world->objects[i];
        Vector3 local = WorldToObject(object, (Vector3){ x, y, z });
        if (!IsOnDeck(object, local)) continue;
        float deck = object->position.y + GetDeckHeight(object->type);
        // A deck only counts from above. From below or the side it is an obstacle.
        if (y < deck - 3.0f || deck < ground.height) continue;
        ground.height = deck;
        ground.normal = (Vector3){ 0.0f, 1.0f, 0.0f };
        ground.velocity = object->velocity;
        ground.surface = object->type == OBJECT_RUNWAY ? SURFACE_RUNWAY : SURFACE_DECK;
        ground.object = i;
    }
    return ground;
}

// --- Obstacles -------------------------------------------------------------

typedef struct ObstacleBox { ObjectType type; Vector3 low, high; } ObstacleBox;

static const ObstacleBox obstacleBoxes[] = {
    { OBJECT_CARRIER, { -30.0f, -4.0f, -160.0f }, { 30.0f, 16.0f, 160.0f } },
    { OBJECT_CARRIER, { 24.0f, 16.0f, -8.0f }, { 35.0f, 44.0f, 34.0f } },
    { OBJECT_FRIGATE, { -9.0f, -4.0f, -68.0f }, { 9.0f, 5.5f, 68.0f } },
    { OBJECT_FRIGATE, { -7.5f, 5.0f, -34.0f }, { 7.5f, 17.0f, 26.0f } },
    { OBJECT_FRIGATE, { -2.0f, 17.0f, -14.0f }, { 2.0f, 31.0f, -8.0f } },
    { OBJECT_HOSPITAL, { -16.0f, 0.0f, -16.0f }, { 16.0f, 14.5f, 16.0f } },
    { OBJECT_TOWER, { -5.0f, 0.0f, -5.0f }, { 5.0f, 33.0f, 5.0f } },
    { OBJECT_HANGAR, { -21.0f, 0.0f, -19.0f }, { 21.0f, 13.0f, 19.0f } },
    { OBJECT_RADAR, { -5.0f, 0.0f, -5.0f }, { 5.0f, 19.0f, 5.0f } },
    { OBJECT_HOUSE, { -6.0f, 0.0f, -5.0f }, { 6.0f, 8.5f, 5.0f } },
    { OBJECT_WINDSOCK, { -0.4f, 0.0f, -0.4f }, { 0.4f, 7.0f, 0.4f } },
    { OBJECT_MAST, { -4.0f, 0.0f, -4.0f }, { 4.0f, MAST_HEIGHT - 14.0f, 4.0f } },      // The nose rests on the rest of it.
    { OBJECT_AIRPLANE, { -4.0f, -4.0f, -34.0f }, { 4.0f, 6.0f, 34.0f } },
    { OBJECT_AIRPLANE, { -29.0f, -2.0f, -8.0f }, { 29.0f, 1.0f, 12.0f } },
};

static bool SphereHitsBox(Vector3 center, float radius, Vector3 low, Vector3 high) {
    float dx = center.x - ClampF(center.x, low.x, high.x);
    float dy = center.y - ClampF(center.y, low.y, high.y);
    float dz = center.z - ClampF(center.z, low.z, high.z);
    return dx * dx + dy * dy + dz * dz < radius * radius;
}

bool HitsObstacle(const World *world, Vector3 center, float radius) {
    for (int i = 0; i < world->objectCount; i++) {
        const WorldObject *object = &world->objects[i];
        if (fabsf(center.x - object->position.x) > 200.0f || fabsf(center.z - object->position.z) > 200.0f) continue;
        Vector3 local = WorldToObject(object, center);
        for (int b = 0; b < COUNT_OF(obstacleBoxes); b++) {
            if (obstacleBoxes[b].type == object->type &&
                SphereHitsBox(local, radius, obstacleBoxes[b].low, obstacleBoxes[b].high)) return true;
        }
    }
    int cellX = (int)floorf(center.x / TREE_CELL), cellZ = (int)floorf(center.z / TREE_CELL);
    for (int dz = -1; dz <= 1; dz++) {
        for (int dx = -1; dx <= 1; dx++) {
            Tree tree;
            if (!GetTree(world, cellX + dx, cellZ + dz, &tree)) continue;
            float x = center.x - tree.position.x, z = center.z - tree.position.z;
            float reach = radius + tree.height * 0.12f;
            if (x * x + z * z < reach * reach && center.y - radius < tree.position.y + tree.height * 0.9f) return true;
        }
    }
    return false;
}

// Trees gather in woods and leave clearings between them.
float GetWoods(const World *world, float x, float z) {
    if (world->map == MAP_CANYON) return 0.0f;
    return SmoothStep(0.02f, 0.28f, Fbm2(x / 650.0f, z / 650.0f, 3, 61U));
}

bool GetTree(const World *world, int cellX, int cellZ, Tree *tree) {
    static const float density[MAP_COUNT] = { 0.95f, 0.75f, 0.10f, 0.95f };
    uint32_t seed = 900U + (uint32_t)world->map;
    float chance = Hash01(cellX, cellZ, seed);
    if (chance > density[world->map]) return false;
    float x = ((float)cellX + 0.15f + 0.7f * Hash01(cellX, cellZ, seed + 1U)) * TREE_CELL;
    float z = ((float)cellZ + 0.15f + 0.7f * Hash01(cellX, cellZ, seed + 2U)) * TREE_CELL;
    if (fabsf(x) > TERRAIN_HALF_SIZE - 200.0f || fabsf(z) > TERRAIN_HALF_SIZE - 200.0f) return false;
    if (chance > density[world->map] * (world->map == MAP_CANYON ? 1.0f : GetWoods(world, x, z))) return false;

    float ground = GetTerrainHeight(world, x, z);
    if (ground < world->waterLevel + 3.0f) return false;
    if (world->map == MAP_VALLEY && ground > 520.0f) return false;
    if (world->map == MAP_ALPS && ground > 980.0f) return false;
    if (GetTerrainNormal(world, x, z).y < 0.80f) return false;

    for (int i = 0; i < world->objectCount; i++) {
        const WorldObject *object = &world->objects[i];
        Vector2 half = GetFootprint(object);
        if (half.x <= 0.0f) continue;
        Vector3 local = WorldToObject(object, (Vector3){ x, 0.0f, z });
        float extra = object->type == OBJECT_RUNWAY ? 120.0f : 14.0f;
        // Approach paths stay clear at both runway ends.
        float extraLength = object->type == OBJECT_RUNWAY ? 500.0f : extra;
        if (fabsf(local.x) < half.x + extra && fabsf(local.z) < half.y + extraLength) return false;
    }
    tree->position = (Vector3){ x, ground - 0.4f, z };
    tree->height = 8.0f + 9.0f * Hash01(cellX, cellZ, seed + 3U);
    if (world->map == MAP_CANYON) tree->height *= 0.35f;
    if (world->map == MAP_ALPS) tree->height *= 1.25f;
    tree->kind = (int)(Hash01(cellX, cellZ, seed + 4U) * 3.0f);
    tree->shade = 0.82f + 0.36f * Hash01(cellX, cellZ, seed + 5U);
    return true;
}

// --- Wind ------------------------------------------------------------------

Vector3 GetWind(const World *world, Vector3 position) {
    const Weather *weather = &world->weather;
    float t = world->time;
    float above = position.y - fmaxf(GetTerrainHeight(world, position.x, position.z), world->waterLevel);
    float shear = 0.45f + 0.55f * Saturate(above / 60.0f);  // Wind is weaker near the ground.
    Vector3 wind = Vector3Scale(weather->wind, shear);
    if (weather->gusts > 0.0f) {
        float gust = Saturate(Noise2(t * 0.23f, position.x / 900.0f, 81U) * 1.4f);
        Vector3 direction = Vector3Normalize(weather->wind);
        wind = Vector3Add(wind, Vector3Scale(direction, gust * weather->gusts * shear));
    }
    if (weather->turbulence > 0.0f) {
        float strength = weather->turbulence * 5.0f * Saturate(above / 25.0f);
        wind.x += Noise2(t * 0.9f + position.x / 160.0f, position.z / 160.0f, 82U) * strength;
        wind.y += Noise2(t * 0.8f + position.x / 140.0f, position.z / 140.0f, 83U) * strength * 0.7f;
        wind.z += Noise2(t * 0.9f + position.x / 160.0f, position.z / 160.0f, 84U) * strength;
    }
    return wind;
}
