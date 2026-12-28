// The world without any drawing: terrain heights, placed objects, wind and
// collision queries. It runs without a window, so tests can use it directly.
#ifndef WORLD_H
#define WORLD_H

#include "core.h"

#define TERRAIN_CELLS 512
#define TERRAIN_CELL_SIZE 40.0f
#define TERRAIN_HALF_SIZE (TERRAIN_CELLS * TERRAIN_CELL_SIZE * 0.5f)
#define MAX_WORLD_OBJECTS 64
#define NO_WATER (-1000.0f)
#define TREE_CELL 26.0f
#define MAST_HEIGHT 54.0f       // From the ground to the ring that holds the nose.

typedef enum MapId { MAP_VALLEY, MAP_ISLANDS, MAP_CANYON, MAP_ALPS, MAP_COUNT } MapId;

typedef enum TimeOfDay { TIME_NOON, TIME_MORNING, TIME_SUNSET, TIME_NIGHT, TIME_STORM, TIME_SNOWFALL, TIME_COUNT } TimeOfDay;

typedef enum Surface { SURFACE_TERRAIN, SURFACE_RUNWAY, SURFACE_DECK, SURFACE_WATER } Surface;

typedef enum ObjectType {
    OBJECT_RUNWAY,      // length x width, flush with the ground
    OBJECT_HELIPAD,     // round pad, `width` is its diameter
    OBJECT_CARRIER, OBJECT_FRIGATE,
    OBJECT_HOSPITAL,    // rooftop helipad
    OBJECT_TOWER, OBJECT_HANGAR, OBJECT_WINDSOCK, OBJECT_RADAR, OBJECT_HOUSE,
    OBJECT_CLIMBER,     // a person waiting for rescue
    OBJECT_RAFT,        // the same at sea
    OBJECT_FIRE,        // burning ground
    OBJECT_MAST,        // where an airship ties its nose
    OBJECT_AIRPLANE,    // another aircraft in the air, at `height`. With a `length`, it is a tanker with a boom of those meters.
    OBJECT_PARCEL,      // falls with a parachute. DropLoad() adds it
    OBJECT_TYPE_COUNT
} ObjectType;

typedef enum Motion { MOTION_NONE, MOTION_STRAIGHT, MOTION_CIRCLE, MOTION_FALL } Motion;

typedef struct WorldObject {
    ObjectType type;
    float x, z;                 // Where the object starts, in meters.
    float yaw;                  // Degrees. 0 faces -Z, positive turns left.
    float length, width;
    float height;               // Above the sea. Only for what flies.
    Motion motion;
    float speed;                // m/s. On circles, a negative value turns the other way.
    float speedGain;            // m/s gained every second, up to twice the initial speed.
    float circleRadius;
    // Filled in by the world:
    Vector3 position;
    Vector3 velocity;
    float heading;              // Current yaw in radians.
    float travel;               // Distance sailed so far.
    bool over;                  // The fire is out, or the person is safe.
} WorldObject;

typedef struct Weather {
    Vector3 wind;               // m/s
    float gusts;                // m/s added on top of the wind
    float turbulence;           // 0..1
    float visibility;           // meters, 0 = the default of the time of day
} Weather;

typedef struct World {
    MapId map;
    TimeOfDay timeOfDay;
    Weather weather;
    float waterLevel;
    float *heights;             // (TERRAIN_CELLS + 1) squared
    WorldObject objects[MAX_WORLD_OBJECTS];
    int objectCount;
    bool traffic;               // Something else flies here.
    float time;
} World;

typedef struct GroundInfo {
    float height;
    Vector3 normal;
    Vector3 velocity;           // Of the surface itself: a moving deck carries the aircraft.
    Surface surface;
    int object;                 // Index of the deck or runway, or -1.
} GroundInfo;

typedef struct Tree { Vector3 position; float height; int kind; float shade; } Tree;

bool InitWorld(World *world, MapId map, TimeOfDay timeOfDay, Weather weather,
               const WorldObject *extraObjects, int extraCount);
void FreeWorld(World *world);
void UpdateWorld(World *world, float dt);
// Puts every object back where it started.
void ResetObjects(World *world);
// Water puts out the fires below. Anything else goes down with a parachute.
void DropLoad(World *world, Vector3 position, Vector3 velocity);

const char *GetMapName(MapId map);
// Center line (x) of the valley, canyon or pass at a given z. Levels use it to
// place routes that follow the landscape.
float GetMapPathCenter(MapId map, float z);
float GetMapWaterLevel(MapId map);
// The landscape before runways are leveled, straight from its formulas. Charts use it.
float GetNaturalHeight(MapId map, float x, float z);
int GetMapObjects(MapId map, const WorldObject **objects);

float GetTerrainHeight(const World *world, float x, float z);
Vector3 GetTerrainNormal(const World *world, float x, float z);
// Highest walkable or landable surface under a point at altitude `y`.
GroundInfo GetGround(const World *world, float x, float y, float z);
// True when a sphere touches a building, a ship or a tree.
bool HitsObstacle(const World *world, Vector3 center, float radius);
Vector3 GetWind(const World *world, Vector3 position);
// Looks up the tree that grows in one TREE_CELL-sized square, if there is one.
bool GetTree(const World *world, int cellX, int cellZ, Tree *tree);
// How dense the woods are at a point, 0..1.
float GetWoods(const World *world, float x, float z);
float GetDeckHeight(ObjectType type);
Vector3 ObjectToWorld(const WorldObject *object, Vector3 local);
Vector3 WorldToObject(const WorldObject *object, Vector3 point);

#endif
