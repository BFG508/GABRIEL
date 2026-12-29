#include "terrain.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "fastmesh.h"
#include "rlgl.h"
#include "shaders.h"
#include "worker.h"

#define CHUNK_CELLS 32
#define CHUNKS (TERRAIN_CELLS / CHUNK_CELLS)
#define LEVELS_OF_DETAIL 4
#define GRID (TERRAIN_CELLS + 1)
#define DEPTH_MAP_SIZE 512
#define OPAQUE_WATER 8.0f          // Depth in meters. The water shader hides the ground from 5.
#define PLAIN_LINES 12

// A point of the ground, and where it goes in the next, simpler level of detail.
// The ground slides from one to the other, so nobody sees the change.
typedef struct GroundPoint {
    Vector3 position;
    float simpleHeight;
    short slope[2], simpleSlope[2];         // To the east and to the south. Halfway between two points is the average, which is not true for a normal.
    Color paint, simplePaint;
} GroundPoint;

static const PointLayout groundLayout = { sizeof(GroundPoint), 5, {
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION, 3, PART_FLOATS, offsetof(GroundPoint, position) },
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_TANGENT, 1, PART_FLOATS, offsetof(GroundPoint, simpleHeight) },
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL, 4, PART_SHORTS, offsetof(GroundPoint, slope) },
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR, 4, PART_BYTES, offsetof(GroundPoint, paint) },
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD2, 4, PART_BYTES, offsetof(GroundPoint, simplePaint) },
} };

typedef struct Chunk {
    GroundPoint *points[LEVELS_OF_DETAIL];  // Only until the graphics card has them.
    FastMesh meshes[LEVELS_OF_DETAIL];
    Vector3 center;
    float radius, top;
} Chunk;

static Chunk chunks[CHUNKS * CHUNKS];
static unsigned int gridIndices[LEVELS_OF_DETAIL], plainIndices;   // Every chunk joins its points in the same way.
static FastMesh outerPlain;
static Mesh waterPlane;
static Texture2D depthTexture;
static unsigned char *depthPixels;
static bool planned, built;         // Ready in memory, and ready to draw.
static int uploaded;
static float plainHeight;
static Vector4 viewPlanes[6];

// --- View volume -----------------------------------------------------------

void SetViewVolume(Matrix m) {
    Vector4 x = { m.m0, m.m4, m.m8, m.m12 }, y = { m.m1, m.m5, m.m9, m.m13 };
    Vector4 z = { m.m2, m.m6, m.m10, m.m14 }, w = { m.m3, m.m7, m.m11, m.m15 };
    viewPlanes[0] = Vector4Add(w, x);
    viewPlanes[1] = Vector4Subtract(w, x);
    viewPlanes[2] = Vector4Add(w, y);
    viewPlanes[3] = Vector4Subtract(w, y);
    viewPlanes[4] = Vector4Add(w, z);
    viewPlanes[5] = Vector4Subtract(w, z);
    for (int i = 0; i < 6; i++) {
        float length = sqrtf(viewPlanes[i].x * viewPlanes[i].x + viewPlanes[i].y * viewPlanes[i].y + viewPlanes[i].z * viewPlanes[i].z);
        viewPlanes[i] = Vector4Scale(viewPlanes[i], 1.0f / length);
    }
}

bool IsInView(Vector3 center, float radius) {
    for (int i = 0; i < 6; i++) {
        const Vector4 *p = &viewPlanes[i];
        if (p->x * center.x + p->y * center.y + p->z * center.z + p->w < -radius) return false;
    }
    return true;
}

// --- Building --------------------------------------------------------------

typedef struct VertexInfo { Vector3 normal; Color paint; } VertexInfo;

// How much sunlight gets past the mountains. Walks from the point toward the sun.
static float TraceSunlight(const World *world, float x, float y, float z, Vector3 sun) {
    float flat = sqrtf(sun.x * sun.x + sun.z * sun.z);
    if (flat < 0.05f) return 1.0f;
    float light = 1.0f, step = 90.0f;
    for (float travelled = 90.0f; travelled < 5000.0f; travelled += step, step *= 1.16f) {
        float px = x + sun.x / flat * travelled, pz = z + sun.z / flat * travelled;
        if (fabsf(px) > TERRAIN_HALF_SIZE || fabsf(pz) > TERRAIN_HALF_SIZE) break;
        float clearance = y + 6.0f + sun.y / flat * travelled - GetTerrainHeight(world, px, pz);
        light = fminf(light, 0.5f + clearance / (travelled * 0.05f + 8.0f));
        if (light <= 0.0f) return 0.0f;
    }
    return Saturate(light);
}

static float HeightAt(const World *world, int i, int j) {
    i = i < 0 ? 0 : (i > TERRAIN_CELLS ? TERRAIN_CELLS : i);
    j = j < 0 ? 0 : (j > TERRAIN_CELLS ? TERRAIN_CELLS : j);
    return world->heights[j * GRID + i];
}

static VertexInfo DescribeVertex(const World *world, int i, int j, Vector3 sun) {
    float x = (float)i * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE, z = (float)j * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE;
    float height = HeightAt(world, i, j);
    VertexInfo info;
    info.normal = Vector3Normalize((Vector3){ HeightAt(world, i - 1, j) - HeightAt(world, i + 1, j), 2.0f * TERRAIN_CELL_SIZE,
                                              HeightAt(world, i, j - 1) - HeightAt(world, i, j + 1) });
    float around = 0.25f * (HeightAt(world, i - 3, j) + HeightAt(world, i + 3, j) + HeightAt(world, i, j - 3) + HeightAt(world, i, j + 3));
    float open = Saturate(0.80f + (height - around) / 160.0f);
    float woods = GetWoods(world, x, z) * SmoothStep(0.78f, 0.86f, info.normal.y) * SmoothStep(2.0f, 8.0f, height - world->waterLevel);
    if (world->map == MAP_VALLEY) woods *= 1.0f - SmoothStep(480.0f, 560.0f, height);
    if (world->map == MAP_ALPS) woods *= 1.0f - SmoothStep(900.0f, 1020.0f, height);
    float farmland = 0.0f;
    if (world->map == MAP_VALLEY) {
        float fromCenter = fabsf(x - GetMapPathCenter(MAP_VALLEY, z));
        farmland = (1.0f - SmoothStep(1500.0f, 2300.0f, fromCenter)) * SmoothStep(0.970f, 0.990f, info.normal.y) * SmoothStep(6.0f, 12.0f, height);
        // Plain grass around the airfield.
        farmland *= SmoothStep(260.0f, 420.0f, fmaxf(fabsf(x) - 40.0f, (fabsf(z) - 1200.0f)));
    }
    float light = TraceSunlight(world, x, height, z, sun);
    info.paint = (Color){ (unsigned char)(woods * 255.0f), (unsigned char)(light * 255.0f), (unsigned char)(open * 255.0f), (unsigned char)(farmland * 255.0f) };
    return info;
}

// The shader knows this 8 too.
static short PackSlope(float value) { return (short)roundf(ClampF(value / 8.0f, -1.0f, 1.0f) * 32767.0f); }

static GroundPoint MakePoint(Vector3 position, const VertexInfo *info) {
    GroundPoint point = { .position = position, .simpleHeight = position.y, .slope = { PackSlope(info->normal.x / info->normal.y), PackSlope(info->normal.z / info->normal.y) }, .paint = info->paint, .simplePaint = info->paint };
    point.simpleSlope[0] = point.slope[0];
    point.simpleSlope[1] = point.slope[1];
    return point;
}

static unsigned char Between(unsigned char a, unsigned char b) { return (unsigned char)((a + b + 1) / 2); }

static int CountPoints(int level) {
    int side = CHUNK_CELLS / (1 << level) + 1;
    return side * side + 4 * side;
}

static int CountIndices(int level) {
    int cells = CHUNK_CELLS / (1 << level);
    return (cells * cells * 2 + 4 * cells * 2) * 3;
}

// One square of ground. A skirt hangs from its border to hide the gaps between
// neighbors drawn with different detail.
static GroundPoint *BuildChunk(const World *world, const VertexInfo *info, int originX, int originZ, int level) {
    int step = 1 << level, side = CHUNK_CELLS / step + 1, base = side * side;
    GroundPoint *points = (GroundPoint *)malloc(sizeof(GroundPoint) * (size_t)CountPoints(level));
    if (points == NULL) return NULL;
    for (int j = 0; j < side; j++) {
        for (int i = 0; i < side; i++) {
            int gi = originX + i * step, gj = originZ + j * step;
            Vector3 position = { (float)gi * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE, world->heights[gj * GRID + gi], (float)gj * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE };
            points[j * side + i] = MakePoint(position, &info[gj * GRID + gi]);
        }
    }
    for (int j = 0; j < side && level + 1 < LEVELS_OF_DETAIL; j++) {
        for (int i = 0; i < side; i++) {
            if (i % 2 == 0 && j % 2 == 0) continue;
            // The simpler level has a straight edge here, between two of its points.
            int right = i % 2, down = j % 2;
            GroundPoint *p = &points[j * side + i];
            const GroundPoint *a = &points[(j - down) * side + i + right], *b = &points[(j + down) * side + i - right];
            p->simpleHeight = 0.5f * (a->position.y + b->position.y);
            for (int k = 0; k < 2; k++) p->simpleSlope[k] = (short)((a->slope[k] + b->slope[k]) / 2);
            p->simplePaint = (Color){ Between(a->paint.r, b->paint.r), Between(a->paint.g, b->paint.g), Between(a->paint.b, b->paint.b), Between(a->paint.a, b->paint.a) };
        }
    }
    float drop = 25.0f * (float)step;
    for (int edge = 0; edge < 4; edge++) {
        for (int k = 0; k < side; k++) {
            GroundPoint point = points[edge == 0 ? k : edge == 1 ? (side - 1) * side + k : edge == 2 ? k * side : k * side + side - 1];
            point.position.y -= drop;
            point.simpleHeight -= drop;
            points[base + edge * side + k] = point;
        }
    }
    return points;
}

static unsigned int LoadGridIndices(int level) {
    static unsigned short indices[(CHUNK_CELLS * CHUNK_CELLS * 2 + 4 * CHUNK_CELLS * 2) * 3];
    int cells = CHUNK_CELLS / (1 << level), side = cells + 1, next = 0;
    for (int j = 0; j < cells; j++) {
        for (int i = 0; i < cells; i++) {
            int a = j * side + i, b = a + 1, c = a + side, d = c + 1;
            const int quad[6] = { a, c, b, b, c, d };
            for (int k = 0; k < 6; k++) indices[next++] = (unsigned short)quad[k];
        }
    }
    for (int edge = 0; edge < 4; edge++) {
        int base = side * side + edge * side;
        for (int k = 0; k < cells; k++) {
            int top = edge == 0 ? k : edge == 1 ? cells * side + k : edge == 2 ? k * side : k * side + cells;
            int topNext = edge < 2 ? top + 1 : top + side;
            const int quad[6] = { top, base + k, topNext, topNext, base + k, base + k + 1 };
            for (int n = 0; n < 6; n++) indices[next++] = (unsigned short)quad[n];
        }
    }
    return LoadIndexBuffer(indices, next);
}

// The plain that continues beyond the map, as a frame of large squares. The air
// is worked out at their corners, so they get larger only far away.
static void LoadOuterPlain(float height) {
    static const float lines[PLAIN_LINES] = { -46000.0f, -30000.0f, -20000.0f, -14000.0f, -TERRAIN_HALF_SIZE, -TERRAIN_HALF_SIZE / 3.0f,
                                              TERRAIN_HALF_SIZE / 3.0f, TERRAIN_HALF_SIZE, 14000.0f, 20000.0f, 30000.0f, 46000.0f };
    static const VertexInfo grass = { { 0.0f, 1.0f, 0.0f }, { 40, 255, 220, 0 } };
    GroundPoint points[PLAIN_LINES * PLAIN_LINES];
    unsigned short indices[(PLAIN_LINES - 1) * (PLAIN_LINES - 1) * 6];
    int next = 0;
    for (int j = 0; j < PLAIN_LINES; j++) {
        for (int i = 0; i < PLAIN_LINES; i++) points[j * PLAIN_LINES + i] = MakePoint((Vector3){ lines[i], height, lines[j] }, &grass);
    }
    for (int j = 0; j < PLAIN_LINES - 1; j++) {
        for (int i = 0; i < PLAIN_LINES - 1; i++) {
            if (i >= 4 && i < 7 && j >= 4 && j < 7) continue;       // The map itself.
            int a = j * PLAIN_LINES + i;
            const int quad[6] = { a, a + PLAIN_LINES, a + 1, a + 1, a + PLAIN_LINES, a + PLAIN_LINES + 1 };
            for (int k = 0; k < 6; k++) indices[next++] = (unsigned short)quad[k];
        }
    }
    plainIndices = LoadIndexBuffer(indices, next);
    outerPlain = LoadFastMesh(points, COUNT_OF(points), &groundLayout, plainIndices, next);
}

static void PlanDepthTexture(const World *world) {
    depthPixels = (unsigned char *)MemAlloc(DEPTH_MAP_SIZE * DEPTH_MAP_SIZE);
    if (depthPixels == NULL) return;
    for (int j = 0; j < DEPTH_MAP_SIZE; j++) {
        for (int i = 0; i < DEPTH_MAP_SIZE; i++) {
            float x = (((float)i + 0.5f) / (float)DEPTH_MAP_SIZE - 0.5f) * 2.0f * TERRAIN_HALF_SIZE;
            float z = (((float)j + 0.5f) / (float)DEPTH_MAP_SIZE - 0.5f) * 2.0f * TERRAIN_HALF_SIZE;
            float height = GetTerrainHeight(world, x, z) - world->waterLevel;
            depthPixels[j * DEPTH_MAP_SIZE + i] = (unsigned char)(Saturate(height / 25.0f + 0.8f) * 255.0f);
        }
    }
}

void PlanTerrain(const World *world, Vector3 sunDirection) {
    VertexInfo *info = (VertexInfo *)malloc(sizeof(VertexInfo) * GRID * GRID);
    if (info == NULL) return;
    for (int j = 0; j < GRID; j++) {
        for (int i = 0; i < GRID; i++) info[j * GRID + i] = DescribeVertex(world, i, j, sunDirection);
        ShareTurn();
    }
    for (int cz = 0; cz < CHUNKS; cz++) {
        for (int cx = 0; cx < CHUNKS; cx++) {
            Chunk *chunk = &chunks[cz * CHUNKS + cx];
            int originX = cx * CHUNK_CELLS, originZ = cz * CHUNK_CELLS;
            float low = 1.0e9f, high = -1.0e9f;
            for (int j = 0; j <= CHUNK_CELLS; j++) {
                for (int i = 0; i <= CHUNK_CELLS; i++) {
                    float height = world->heights[(originZ + j) * GRID + originX + i];
                    low = fminf(low, height);
                    high = fmaxf(high, height);
                }
            }
            float half = CHUNK_CELLS * TERRAIN_CELL_SIZE * 0.5f;
            chunk->center = (Vector3){ (float)originX * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE + half, (low + high) * 0.5f, (float)originZ * TERRAIN_CELL_SIZE - TERRAIN_HALF_SIZE + half };
            chunk->radius = sqrtf(2.0f * half * half + (high - low) * (high - low) * 0.25f);
            chunk->top = high;
            for (int level = 0; level < LEVELS_OF_DETAIL; level++) chunk->points[level] = BuildChunk(world, info, originX, originZ, level);
            ShareTurn();
        }
    }
    free(info);
    plainHeight = world->heights[0];
    PlanDepthTexture(world);
    uploaded = 0;
    planned = true;
}

bool UploadTerrain(void) {
    if (!planned) return true;
    if (uploaded < CHUNKS * CHUNKS) {
        for (int level = 0; uploaded == 0 && level < LEVELS_OF_DETAIL; level++) gridIndices[level] = LoadGridIndices(level);
        Chunk *chunk = &chunks[uploaded++];
        for (int level = 0; level < LEVELS_OF_DETAIL; level++) {
            if (chunk->points[level] != NULL) chunk->meshes[level] = LoadFastMesh(chunk->points[level], CountPoints(level), &groundLayout, gridIndices[level], CountIndices(level));
            free(chunk->points[level]);
            chunk->points[level] = NULL;
        }
        return false;
    }
    LoadOuterPlain(plainHeight);
    waterPlane = GenMeshPlane(92000.0f, 92000.0f, 24, 24);
    if (depthPixels != NULL) {
        depthTexture = LoadTextureFromImage((Image){ depthPixels, DEPTH_MAP_SIZE, DEPTH_MAP_SIZE, 1, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE });
        SetTextureFilter(depthTexture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(depthTexture, TEXTURE_WRAP_CLAMP);
        MemFree(depthPixels);
        depthPixels = NULL;
    }
    planned = false;
    built = true;
    return true;
}

void FreeTerrain(void) {
    if (!built && !planned) return;
    for (int i = 0; i < CHUNKS * CHUNKS; i++) {
        for (int level = 0; level < LEVELS_OF_DETAIL; level++) {
            free(chunks[i].points[level]);
            UnloadFastMesh(&chunks[i].meshes[level]);
        }
        chunks[i] = (Chunk){ 0 };
    }
    for (int level = 0; level < LEVELS_OF_DETAIL; level++) {
        UnloadIndexBuffer(gridIndices[level]);
        gridIndices[level] = 0;
    }
    UnloadFastMesh(&outerPlain);
    UnloadIndexBuffer(plainIndices);
    plainIndices = 0;
    if (built) UnloadMesh(waterPlane);
    if (built) UnloadTexture(depthTexture);
    MemFree(depthPixels);
    depthPixels = NULL;
    built = planned = false;
}

// --- Drawing ---------------------------------------------------------------

typedef struct VisibleChunk { const Chunk *chunk; float distance; } VisibleChunk;

static int CompareChunks(const void *a, const void *b) {
    float x = ((const VisibleChunk *)a)->distance, y = ((const VisibleChunk *)b)->distance;
    return (x > y) - (x < y);
}

float GetGroundDetail(float distance, float detail, int *level) {
    static const float ends[LEVELS_OF_DETAIL - 1] = { 1700.0f, 4200.0f, 8500.0f };
    float from = 0.0f;
    for (*level = 0; *level < LEVELS_OF_DETAIL - 1; (*level)++) {
        float to = ends[*level] * detail;
        // The first third keeps its shape, and the rest slides toward the next level.
        if (distance < to) return Saturate((distance - from) / (to - from) * 1.5f - 0.5f);
        from = to;
    }
    return 0.0f;
}

void DrawTerrain(const World *world, Material material, Vector3 camera, float detail, float visibility) {
    if (!built) return;
    static VisibleChunk visible[CHUNKS * CHUNKS];
    int count = 0;
    float seabed = world->waterLevel - OPAQUE_WATER;        // Nobody can see the ground below this.
    for (int i = 0; i < CHUNKS * CHUNKS; i++) {
        const Chunk *chunk = &chunks[i];
        if (chunk->top < seabed || !IsInView(chunk->center, chunk->radius)) continue;
        float distance = fmaxf(Vector3Distance(camera, chunk->center) - chunk->radius, 0.0f);
        if (distance < visibility) visible[count++] = (VisibleChunk){ chunk, distance };        // The haze hides the rest.
    }
    // From near to far: the hills in front save the work of painting what they hide.
    qsort(visible, (size_t)count, sizeof(VisibleChunk), CompareChunks);
    BeginFastMeshes(material);
    float shown = -1.0f;
    for (int i = 0; i < count; i++) {
        int level = 0;
        float slide = GetGroundDetail(visible[i].distance, detail, &level);
        if (fabsf(slide - shown) > 0.0005f) SetUniformFloat(SHADER_TERRAIN, "slide", shown = slide);
        DrawFastMesh(&visible[i].chunk->meshes[level]);
    }
    if (plainHeight >= seabed) DrawFastMesh(&outerPlain);
    EndFastMeshes();
}

void DrawWater(const World *world, Material material, Vector3 camera) {
    if (!built || world->waterLevel <= NO_WATER) return;
    (void)camera;
    DrawMesh(waterPlane, material, MatrixTranslate(0.0f, world->waterLevel, 0.0f));
}

Texture2D GetWaterDepthTexture(void) { return depthTexture; }
