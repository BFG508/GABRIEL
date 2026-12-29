#include "trees.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "fastmesh.h"
#include "meshbuild.h"
#include "rlgl.h"
#include "shaders.h"
#include "terrain.h"
#include "worker.h"

#define GROVE_CELLS 10
#define GROVE_SIZE (GROVE_CELLS * TREE_CELL)
#define SIDE 48                     // Groves along each side of the table. It covers 6 km in every direction.
#define ORDERS 12                   // Groves that grow at the same time beside the game.
#define TALLEST 32.0f               // Meters. The shader has the same number.
#define FADE_LENGTH 160.0f          // Meters in which the detailed trees give way to the simple ones.

// `above` is the height over the foot of the tree. The shader lowers it, so a
// distant tree grows out of the ground little by little.
typedef struct TreePoint { Vector3 position; signed char normal[3]; unsigned char above; Color color; } TreePoint;

static const PointLayout treeLayout = { sizeof(TreePoint), 4, {
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION, 3, PART_FLOATS, offsetof(TreePoint, position) },
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL, 3, PART_SIGNED_BYTES, offsetof(TreePoint, normal) },
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD, 1, PART_BYTES, offsetof(TreePoint, above) },
    { RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR, 4, PART_BYTES, offsetof(TreePoint, color) },
} };

typedef struct Grove {
    int x, z;
    bool known, detailed;           // Whether the simple trees and the detailed ones are ready.
    float height;
    FastMesh simple, full;
} Grove;

typedef struct Order { int x, z; bool full; TreePoint *points; int count; } Order;

static Grove groves[SIDE * SIDE];
static Order orders[ORDERS];
static int orderCount;              // Above 0 while the worker has them.
static World soil;                  // The worker reads this copy.
static MeshBuilder grower;          // Only for the worker.

// --- Shapes ----------------------------------------------------------------

static void AddBlob(MeshBuilder *builder, Vector3 center, float radius, float squash, uint32_t seed, Color color) {
    // A lumpy ball with 5 x 7 points. Lower faces are darker.
    enum { RINGS = 4, SIDES = 7 };
    Vector3 points[RINGS + 1][SIDES];
    for (int r = 0; r <= RINGS; r++) {
        float polar = (float)r / (float)RINGS * PI;
        for (int s = 0; s < SIDES; s++) {
            float a = ((float)s + 0.5f * (float)(r % 2)) / (float)SIDES * 2.0f * PI;
            float bump = 0.82f + 0.36f * Hash01(r * 17 + s, (int)seed, 77U);
            points[r][s] = (Vector3){ center.x + sinf(polar) * cosf(a) * radius * bump, center.y + cosf(polar) * radius * squash * bump, center.z + sinf(polar) * sinf(a) * radius * bump };
        }
    }
    for (int r = 0; r < RINGS; r++) {
        SetPaint(builder, ShadeColor(color, 1.12f - 0.14f * (float)r), 0.0f);
        for (int s = 0; s < SIDES; s++) {
            int n = (s + 1) % SIDES;
            Vector3 p[4] = { points[r][s], points[r][n], points[r + 1][n], points[r + 1][s] }, normals[4];
            for (int k = 0; k < 4; k++) normals[k] = Vector3Normalize(Vector3Subtract(p[k], center));
            if (r > 0) AddTriangle(builder, p[0], p[1], p[2], normals[0], normals[1], normals[2]);
            if (r < RINGS - 1) AddTriangle(builder, p[0], p[2], p[3], normals[0], normals[2], normals[3]);
            if (r == 0) AddTriangle(builder, p[0], p[2], p[3], normals[0], normals[2], normals[3]);
        }
    }
}

static void AddConifer(MeshBuilder *builder, const Tree *tree, Color color, bool snowy) {
    float h = tree->height;
    Vector3 base = tree->position;
    SetPaint(builder, (Color){ 84, 62, 46, 255 }, 0.0f);
    AddTube(builder, base, (Vector3){ base.x, base.y + h * 0.3f, base.z }, h * 0.025f, h * 0.02f, 4, false);
    for (int i = 0; i < 3; i++) {
        float low = h * (0.16f + 0.25f * (float)i), high = i == 2 ? h : low + h * 0.42f, radius = h * (0.21f - 0.05f * (float)i);
        Color shade = ShadeColor(color, 0.86f + 0.14f * (float)i);
        SetPaint(builder, shade, 0.0f);
        Vector3 mid = { base.x, base.y + Lerp(low, high, 0.55f), base.z };
        AddTube(builder, (Vector3){ base.x, base.y + low, base.z }, mid, radius, radius * 0.45f, 7, false);
        if (snowy) SetPaint(builder, MixColor(shade, (Color){ 236, 240, 246, 255 }, 0.65f), 0.0f);
        AddTube(builder, mid, (Vector3){ base.x, base.y + high, base.z }, radius * 0.45f, 0.02f, 7, false);
    }
}

static void AddTree(MeshBuilder *builder, const World *world, const Tree *tree, uint32_t seed) {
    static const Color greens[3] = { { 72, 104, 48, 255 }, { 88, 118, 52, 255 }, { 60, 92, 50, 255 } };
    Vector3 base = tree->position;
    float h = tree->height;
    Color color = ShadeColor(greens[tree->kind % 3], tree->shade);
    if (world->map == MAP_ALPS || (world->map == MAP_VALLEY && (base.y > 190.0f || tree->kind == 2))) {
        AddConifer(builder, tree, ShadeColor((Color){ 48, 82, 56, 255 }, tree->shade), world->map == MAP_ALPS);
    } else if (world->map == MAP_CANYON) {
        if (tree->kind == 0) {      // Saguaro cactus.
            SetPaint(builder, ShadeColor((Color){ 84, 112, 68, 255 }, tree->shade), 0.1f);
            AddTube(builder, base, (Vector3){ base.x, base.y + h, base.z }, 0.34f, 0.28f, 7, true);
            AddTube(builder, (Vector3){ base.x, base.y + h * 0.45f, base.z }, (Vector3){ base.x + 0.9f, base.y + h * 0.5f, base.z }, 0.2f, 0.2f, 6, false);
            AddTube(builder, (Vector3){ base.x + 0.9f, base.y + h * 0.48f, base.z }, (Vector3){ base.x + 0.9f, base.y + h * 0.82f, base.z }, 0.2f, 0.16f, 6, true);
        } else if (tree->kind == 1) {
            AddBlob(builder, (Vector3){ base.x, base.y + 0.7f, base.z }, 1.3f, 0.7f, seed, ShadeColor((Color){ 118, 116, 72, 255 }, tree->shade));
        } else {                    // Boulder.
            AddBlob(builder, (Vector3){ base.x, base.y + 0.6f, base.z }, h * 0.45f, 0.7f, seed, ShadeColor((Color){ 168, 104, 72, 255 }, tree->shade));
        }
    } else if (world->map == MAP_ISLANDS && (tree->kind != 0 || base.y < 25.0f)) {      // Palm tree.
        float lean = (Hash01((int)base.x, (int)base.z, 8U) - 0.5f) * h * 0.35f;
        Vector3 middle = { base.x + lean * 0.35f, base.y + h * 0.55f, base.z }, top = { base.x + lean, base.y + h, base.z + lean * 0.3f };
        SetPaint(builder, (Color){ 136, 112, 84, 255 }, 0.0f);
        AddTube(builder, base, middle, 0.26f, 0.20f, 5, false);
        AddTube(builder, middle, top, 0.20f, 0.16f, 5, false);
        SetPaint(builder, ShadeColor((Color){ 82, 122, 56, 255 }, tree->shade), 0.1f);
        for (int i = 0; i < 8; i++) {
            float a = (float)i / 8.0f * 2.0f * PI + lean, length = h * 0.34f;
            Vector3 d = { cosf(a), 0, sinf(a) }, side = { -d.z * 0.42f, 0, d.x * 0.42f };
            Vector3 m = { top.x + d.x * length * 0.55f, top.y + length * 0.12f, top.z + d.z * length * 0.55f };
            Vector3 tip = { top.x + d.x * length, top.y - length * 0.42f, top.z + d.z * length };
            Vector3 up = { d.x * 0.3f, 0.95f, d.z * 0.3f };
            AddTriangle(builder, top, Vector3Add(m, side), Vector3Subtract(m, side), up, up, up);
            AddTriangle(builder, tip, Vector3Add(m, side), Vector3Subtract(m, side), up, up, up);
        }
    } else {
        SetPaint(builder, (Color){ 92, 74, 58, 255 }, 0.0f);
        AddTube(builder, base, (Vector3){ base.x, base.y + h * 0.45f, base.z }, h * 0.028f, h * 0.02f, 5, false);
        AddBlob(builder, (Vector3){ base.x, base.y + h * 0.62f, base.z }, h * 0.30f, 1.15f, seed, color);
        float a = Hash01((int)base.x, (int)base.z, 9U) * 2.0f * PI;
        AddBlob(builder, (Vector3){ base.x + cosf(a) * h * 0.17f, base.y + h * 0.48f, base.z + sinf(a) * h * 0.17f }, h * 0.20f, 0.95f, seed + 5U, ShadeColor(color, 0.92f));
    }
}

// From far away a tree is a few pixels tall, so a cone or two pyramids are enough.
static void AddSimpleTree(MeshBuilder *b, const World *world, const Tree *tree) {
    static const Color greens[3] = { { 72, 104, 48, 255 }, { 88, 118, 52, 255 }, { 60, 92, 50, 255 } };
    Vector3 base = tree->position;
    float h = tree->height;
    if (world->map == MAP_ALPS || (world->map == MAP_VALLEY && (base.y > 190.0f || tree->kind == 2))) {
        Color color = ShadeColor((Color){ 48, 82, 56, 255 }, tree->shade);
        SetPaint(b, world->map == MAP_ALPS ? MixColor(color, (Color){ 236, 240, 246, 255 }, 0.12f) : color, 0.0f);
        AddTube(b, (Vector3){ base.x, base.y + h * 0.14f, base.z }, (Vector3){ base.x, base.y + h * 0.58f, base.z }, h * 0.20f, h * 0.11f, 5, false);
        if (world->map == MAP_ALPS) SetPaint(b, MixColor(color, (Color){ 236, 240, 246, 255 }, 0.45f), 0.0f);
        AddTube(b, (Vector3){ base.x, base.y + h * 0.58f, base.z }, (Vector3){ base.x, base.y + h, base.z }, h * 0.11f, 0.02f, 5, false);
    } else if (world->map == MAP_CANYON) {
        Color color = tree->kind == 0 ? (Color){ 84, 112, 68, 255 } : tree->kind == 1 ? (Color){ 118, 116, 72, 255 } : (Color){ 168, 104, 72, 255 };
        SetPaint(b, ShadeColor(color, tree->shade), 0.0f);
        float radius = tree->kind == 0 ? 0.32f : tree->kind == 1 ? 1.1f : h * 0.40f, top = tree->kind == 0 ? h : radius * 1.5f;
        AddTube(b, base, (Vector3){ base.x, base.y + top, base.z }, radius, radius * 0.6f, 4, false);
    } else if (world->map == MAP_ISLANDS && (tree->kind != 0 || base.y < 25.0f)) {
        float lean = (Hash01((int)base.x, (int)base.z, 8U) - 0.5f) * h * 0.35f;
        Vector3 top = { base.x + lean, base.y + h, base.z + lean * 0.3f }, up = { 0, 1, 0 };
        SetPaint(b, (Color){ 136, 112, 84, 255 }, 0.0f);
        AddTube(b, base, top, 0.24f, 0.16f, 3, false);
        SetPaint(b, ShadeColor((Color){ 82, 122, 56, 255 }, tree->shade), 0.0f);
        for (int i = 0; i < 4; i++) {
            float a = (float)i * 0.5f * PI + lean, reach = h * 0.30f;
            Vector3 d = { cosf(a) * reach, 0, sinf(a) * reach };
            AddTriangle(b, (Vector3){ top.x, top.y + h * 0.03f, top.z }, (Vector3){ top.x + d.x - d.z * 0.5f, top.y - h * 0.07f, top.z + d.z + d.x * 0.5f }, (Vector3){ top.x + d.x + d.z * 0.5f, top.y - h * 0.07f, top.z + d.z - d.x * 0.5f }, up, up, up);
        }
    } else {
        SetPaint(b, ShadeColor(greens[tree->kind % 3], tree->shade * 0.96f), 0.0f);
        Vector3 low = { base.x, base.y + h * 0.26f, base.z }, middle = { base.x, base.y + h * 0.58f, base.z }, top = { base.x, base.y + h * 0.97f, base.z };
        AddTube(b, low, middle, h * 0.10f, h * 0.33f, 5, false);
        AddTube(b, middle, top, h * 0.33f, h * 0.06f, 5, false);
    }
}

// --- Growing beside the game -----------------------------------------------

static void GrowGrove(Order *order) {
    ResetBuilder(&grower);
    float feet[GROVE_CELLS * GROVE_CELLS];
    int ends[GROVE_CELLS * GROVE_CELLS], trees = 0;
    for (int j = 0; j < GROVE_CELLS; j++) {
        for (int i = 0; i < GROVE_CELLS; i++) {
            Tree tree;
            int cellX = order->x * GROVE_CELLS + i, cellZ = order->z * GROVE_CELLS + j;
            if (!GetTree(&soil, cellX, cellZ, &tree)) continue;
            if (order->full) AddTree(&grower, &soil, &tree, (uint32_t)(cellX * 31 + cellZ));
            else AddSimpleTree(&grower, &soil, &tree);
            feet[trees] = tree.position.y;
            ends[trees++] = grower.count;
        }
    }
    order->count = 0;
    order->points = grower.count > 0 ? (TreePoint *)malloc(sizeof(TreePoint) * (size_t)grower.count) : NULL;
    if (order->points == NULL) return;
    order->count = grower.count;
    for (int i = 0, tree = 0; i < grower.count; i++) {
        while (i >= ends[tree]) tree++;
        const float *p = &grower.positions[i * 3], *n = &grower.normals[i * 3];
        const unsigned char *c = &grower.colors[i * 4];
        TreePoint *point = &order->points[i];
        point->position = (Vector3){ p[0], p[1], p[2] };
        for (int k = 0; k < 3; k++) point->normal[k] = (signed char)roundf(ClampF(n[k], -1.0f, 1.0f) * 127.0f);
        point->above = (unsigned char)roundf(Saturate((p[1] - feet[tree]) / TALLEST) * 255.0f);
        point->color = (Color){ c[0], c[1], c[2], 255 };
    }
}

static void GrowOrders(void) {
    for (int i = 0; i < orderCount; i++) {
        GrowGrove(&orders[i]);
        ShareTurn();
    }
}

static Grove *GetSlot(int x, int z) { return &groves[((z % SIDE + SIDE) % SIDE) * SIDE + (x % SIDE + SIDE) % SIDE]; }

static Grove *FindGrove(int x, int z) {
    Grove *grove = GetSlot(x, z);
    return grove->known && grove->x == x && grove->z == z ? grove : NULL;
}

static void ClearGrove(Grove *grove) {
    UnloadFastMesh(&grove->simple);
    UnloadFastMesh(&grove->full);
    *grove = (Grove){ 0 };
}

// Hands what the worker has grown to the graphics card.
static void TakeOrders(void) {
    for (int i = 0; i < orderCount; i++) {
        Order *order = &orders[i];
        Grove *grove = GetSlot(order->x, order->z);
        if (!order->full) {
            ClearGrove(grove);
            float x = ((float)order->x + 0.5f) * GROVE_SIZE, z = ((float)order->z + 0.5f) * GROVE_SIZE;
            *grove = (Grove){ .x = order->x, .z = order->z, .known = true, .height = GetTerrainHeight(&soil, x, z) };
            grove->simple = LoadFastMesh(order->points, order->count, &treeLayout, 0, 0);
        } else if (grove->known && grove->x == order->x && grove->z == order->z) {
            grove->full = LoadFastMesh(order->points, order->count, &treeLayout, 0, 0);
            grove->detailed = true;
        }
        free(order->points);
        *order = (Order){ 0 };
    }
    orderCount = 0;
}

void ForgetTrees(void) {
    if (orderCount > 0) {
        FinishWork();
        for (int i = 0; i < orderCount; i++) free(orders[i].points);
        orderCount = 0;
    }
    for (int i = 0; i < SIDE * SIDE; i++) ClearGrove(&groves[i]);
}

void PlantTrees(const World *world) {
    ForgetTrees();
    soil = *world;
}

void UnloadTrees(void) {
    ForgetTrees();
    FreeBuilder(&grower);
}

// Calls a function for every grove around a point, from near to far, until it returns false.
typedef bool (*GroveVisitor)(int x, int z, float distance, void *data);

static void VisitGroves(Vector3 center, float range, GroveVisitor visit, void *data) {
    int reach = (int)(range / GROVE_SIZE) + 1, cx = (int)floorf(center.x / GROVE_SIZE), cz = (int)floorf(center.z / GROVE_SIZE);
    if (reach > SIDE / 2 - 1) reach = SIDE / 2 - 1;
    for (int ring = 0; ring <= reach; ring++) {
        for (int dz = -ring; dz <= ring; dz++) {
            for (int dx = -ring; dx <= ring; dx += abs(dz) == ring || ring == 0 ? 1 : 2 * ring) {
                float x = ((float)(cx + dx) + 0.5f) * GROVE_SIZE - center.x, z = ((float)(cz + dz) + 0.5f) * GROVE_SIZE - center.z;
                float distance = sqrtf(x * x + z * z);
                if (distance <= range + GROVE_SIZE * 0.71f && !visit(cx + dx, cz + dz, distance, data)) return;
            }
        }
    }
}

typedef struct Need { float near; bool full; } Need;

static bool OrderGrove(int x, int z, float distance, void *data) {
    const Need *need = (const Need *)data;
    Grove *grove = FindGrove(x, z);
    if (need->full && grove != NULL && grove->detailed && distance > need->near + 2.5f * GROVE_SIZE) {
        UnloadFastMesh(&grove->full);
        grove->detailed = false;
    }
    bool wanted = need->full ? grove != NULL && !grove->detailed && distance < need->near + GROVE_SIZE : grove == NULL;
    if (wanted) orders[orderCount++] = (Order){ .x = x, .z = z, .full = need->full };
    return orderCount < ORDERS;
}

bool GrowTrees(Vector3 center, float range, float near) {
    if (!IsWorkDone()) return false;
    TakeOrders();
    Need simple = { near, false }, full = { near, true };
    VisitGroves(center, near + GROVE_SIZE, OrderGrove, &simple);        // What is close comes first.
    if (orderCount == 0) {
        VisitGroves(center, near + 4.0f * GROVE_SIZE, OrderGrove, &full);
        if (orderCount < ORDERS) VisitGroves(center, range, OrderGrove, &simple);
    }
    if (orderCount == 0) return true;
    StartWork(GrowOrders);
    return false;
}

// --- Drawing ---------------------------------------------------------------

typedef struct Fading { const Grove *grove; float share; } Fading;
typedef struct View { float near; bool fades; Fading fading[96]; int fadingCount; } View;

static bool DrawGrove(int x, int z, float distance, void *data) {
    View *view = (View *)data;
    const Grove *grove = FindGrove(x, z);
    if (grove == NULL || grove->simple.count == 0) return true;
    if (!IsInView((Vector3){ ((float)x + 0.5f) * GROVE_SIZE, grove->height, ((float)z + 0.5f) * GROVE_SIZE }, GROVE_SIZE * 1.1f)) return true;
    float share = grove->detailed ? Saturate((distance - view->near) / FADE_LENGTH) : 1.0f;
    if (view->fades && share > 0.0f && share < 1.0f && view->fadingCount < COUNT_OF(view->fading)) view->fading[view->fadingCount++] = (Fading){ grove, share };
    else DrawFastMesh(share < 0.5f ? &grove->full : &grove->simple);
    return true;
}

void DrawTrees(Vector3 center, float range, float near, Material material, const Material *fading) {
    static View view;
    view.near = near;
    view.fades = fading != NULL;
    view.fadingCount = 0;
    BeginFastMeshes(material);
    VisitGroves(center, range, DrawGrove, &view);
    EndFastMeshes();
    if (fading == NULL || view.fadingCount == 0) return;
    // Both kinds of tree share the pixels, each one in its part of a fine pattern.
    BeginFastMeshes(*fading);
    for (int i = 0; i < view.fadingCount; i++) {
        SetUniformVec2(SHADER_TREE_FADE, "keep", (Vector2){ view.fading[i].share, 1.0f });
        DrawFastMesh(&view.fading[i].grove->full);
        SetUniformVec2(SHADER_TREE_FADE, "keep", (Vector2){ 0.0f, view.fading[i].share });
        DrawFastMesh(&view.fading[i].grove->simple);
    }
    EndFastMeshes();
}
