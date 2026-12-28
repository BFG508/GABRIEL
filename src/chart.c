#include "chart.h"

#include <math.h>
#include <stddef.h>

#include "mission.h"

#define SAMPLES_X 144
#define SAMPLES_Y 60
#define SHARPNESS 5                 // Pixels per sample.
#define MAX_POINTS (MAX_TASKS + 1)
#define PATH_STEPS 12

static const Color paper = { 236, 229, 208, 255 }, chartInk = { 44, 46, 50, 255 }, course = { 200, 52, 20, 255 }, danger = { 176, 34, 40, 255 };

// The tint of each height, from the lowest to the highest ground, as on a printed chart.
typedef struct Tints { Color steps[5]; float top, contour; } Tints;
static const Tints tints[MAP_COUNT] = {
    [MAP_VALLEY] = { { { 197, 208, 164, 255 }, { 218, 217, 176, 255 }, { 226, 205, 160, 255 }, { 209, 177, 133, 255 }, { 232, 228, 220, 255 } }, 1000.0f, 100.0f },
    [MAP_ISLANDS] = { { { 226, 218, 180, 255 }, { 200, 209, 164, 255 }, { 214, 208, 162, 255 }, { 214, 188, 142, 255 }, { 196, 162, 122, 255 } }, 320.0f, 40.0f },
    [MAP_CANYON] = { { { 220, 206, 166, 255 }, { 228, 202, 156, 255 }, { 226, 184, 138, 255 }, { 218, 164, 120, 255 }, { 202, 142, 104, 255 } }, 560.0f, 75.0f },
    [MAP_ALPS] = { { { 200, 208, 176, 255 }, { 216, 210, 186, 255 }, { 212, 200, 184, 255 }, { 224, 222, 218, 255 }, { 242, 242, 240, 255 } }, 2200.0f, 200.0f },
};

static Texture2D sheet;
static int sheetLevel = -1;
// What the sheet shows. Long routes to the north lie on their side, to use the width.
static Vector2 middle;
static float metersWide;
static bool turned;
static Vector2 points[MAX_POINTS];  // The start and the objectives, in world x and z.
static int pointCount;

// --- Geometry --------------------------------------------------------------

static Vector2 ToSheet(Vector2 world) { return turned ? (Vector2){ -world.y, world.x } : world; }
static Vector2 ToWorld(Vector2 place) { return turned ? (Vector2){ place.y, -place.x } : place; }

static Vector2 Place(Rectangle area, Vector2 world) {
    Vector2 p = Vector2Subtract(ToSheet(world), middle);
    float zoom = area.width / metersWide;
    return (Vector2){ area.x + area.width * 0.5f + p.x * zoom, area.y + area.height * 0.5f + p.y * zoom };
}

static bool IsLandingSpot(ObjectType type) { return type == OBJECT_RUNWAY || type == OBJECT_HELIPAD || type == OBJECT_CARRIER || type == OBJECT_FRIGATE || type == OBJECT_HOSPITAL; }

// What a task looks for on the map, as in the mission itself.
static bool IsPlaceOf(TaskType task, ObjectType type) {
    if (task == TASK_MOOR) return type == OBJECT_MAST;
    if (task == TASK_FOLLOW) return type == OBJECT_AIRPLANE;
    return (task == TASK_LAND || task == TASK_TOUCH) && IsLandingSpot(type);
}

// Calls for every runway, pad and ship of the map and of the level.
static const WorldObject *GetSpot(const LevelDef *level, int index) {
    const WorldObject *objects = NULL;
    int count = GetMapObjects(level->map, &objects);
    if (index < count) return &objects[index];
    index -= count;
    if (index >= MAX_LEVEL_OBJECTS || (level->objects[index].x == 0.0f && level->objects[index].z == 0.0f)) return NULL;
    return &level->objects[index];
}

static void FindPoints(const LevelDef *level) {
    pointCount = 0;
    points[pointCount++] = (Vector2){ level->startX + GetLevelPathOffset(level, level->startZ), level->startZ };
    for (int i = 0; i < GetTaskCount(level); i++) {
        const Task *task = &level->tasks[i];
        Vector2 at = { task->x, task->z };
        if (task->type == TASK_LAND || task->type == TASK_TOUCH || task->type == TASK_MOOR || task->type == TASK_FOLLOW) {      // Whatever is closest.
            float best = 1.0e9f;
            Vector2 wanted = at;
            const WorldObject *spot = NULL;
            for (int k = 0; (spot = GetSpot(level, k)) != NULL; k++) {
                float distance = Vector2Distance(wanted, (Vector2){ spot->x, spot->z });
                if (IsPlaceOf(task->type, spot->type) && distance < best) { best = distance; at = (Vector2){ spot->x, spot->z }; }
            }
        } else {
            at.x += GetLevelPathOffset(level, task->z);
        }
        points[pointCount++] = at;
    }
}

// A point of the leg that ends at `index`. Routes along a valley follow its bends.
static Vector2 GetLegPoint(const LevelDef *level, int index, float t) {
    Vector2 a = points[index - 1], b = points[index];
    if (!level->followPath) return Vector2Lerp(a, b, t);
    float z = Lerp(a.y, b.y, t);
    return (Vector2){ GetLevelPathOffset(level, z) + Lerp(a.x - GetLevelPathOffset(level, a.y), b.x - GetLevelPathOffset(level, b.y), t), z };
}

float GetRouteLength(int index) {
    const LevelDef *level = GetLevel(index);
    if (sheetLevel != index) FindPoints(level);
    float length = 0.0f;
    for (int i = 1; i < pointCount; i++) {
        for (int s = 0; s < PATH_STEPS; s++) length += Vector2Distance(GetLegPoint(level, i, (float)s / PATH_STEPS), GetLegPoint(level, i, (float)(s + 1) / PATH_STEPS));
    }
    if (sheetLevel != index) sheetLevel = -1;       // The points now belong to another level.
    return length;
}

static void Grow(Vector2 *low, Vector2 *high, Vector2 p, float around) {
    *low = Vector2Min(*low, (Vector2){ p.x - around, p.y - around });
    *high = Vector2Max(*high, (Vector2){ p.x + around, p.y + around });
}

static void FrameRoute(const LevelDef *level) {
    Vector2 low = points[0], high = points[0];
    for (int i = 1; i < pointCount; i++) Grow(&low, &high, points[i], 0.0f);
    for (int i = 0; i < MAX_RADARS; i++) {
        const Radar *radar = &level->radars[i];
        if (radar->radius > 0.0f) Grow(&low, &high, (Vector2){ radar->x + GetLevelPathOffset(level, radar->z), radar->z }, radar->radius * 0.7f);
    }
    turned = high.y - low.y > high.x - low.x;
    Vector2 a = ToSheet(low), b = ToSheet(high);
    Vector2 span = { fabsf(b.x - a.x), fabsf(b.y - a.y) };
    middle = Vector2Scale(Vector2Add(a, b), 0.5f);
    metersWide = fmaxf(fmaxf(span.x * 1.22f, span.y * 1.30f * CHART_ASPECT), 3200.0f);
}

// --- The printed sheet -----------------------------------------------------

static Color TintHeight(const Tints *t, float height) {
    float at = Saturate(height / t->top) * 4.0f;
    int step = (int)fminf(at, 3.0f);
    return MixColor(t->steps[step], t->steps[step + 1], at - (float)step);
}

static void PrintSheet(const LevelDef *level) {
    static float samples[SAMPLES_Y + 3][SAMPLES_X + 3];
    const float cell = metersWide / (float)SAMPLES_X, water = GetMapWaterLevel(level->map);
    const Tints *tint = &tints[level->map];
    for (int j = 0; j < SAMPLES_Y + 3; j++) {
        for (int i = 0; i < SAMPLES_X + 3; i++) {
            Vector2 place = { middle.x + ((float)i - 1.0f - SAMPLES_X * 0.5f) * cell, middle.y + ((float)j - 1.0f - SAMPLES_Y * 0.5f) * cell }, at = ToWorld(place);
            samples[j][i] = GetNaturalHeight(level->map, at.x, at.y);
        }
    }
    Image image = GenImageColor(SAMPLES_X * SHARPNESS, SAMPLES_Y * SHARPNESS, paper);
    if (image.data == NULL) return;
    Color *pixels = (Color *)image.data;
    for (int y = 0; y < image.height; y++) {
        for (int x = 0; x < image.width; x++) {
            float u = (float)x / SHARPNESS + 1.0f, v = (float)y / SHARPNESS + 1.0f, h[3];
            for (int k = 0; k < 3; k++) {       // This pixel and the next ones to the right and below.
                float a = u + (k == 1 ? 1.0f / SHARPNESS : 0.0f), b = v + (k == 2 ? 1.0f / SHARPNESS : 0.0f);
                int i = (int)a, j = (int)b;
                h[k] = Lerp(Lerp(samples[j][i], samples[j][i + 1], a - (float)i), Lerp(samples[j + 1][i], samples[j + 1][i + 1], a - (float)i), b - (float)j);
            }
            bool wet = h[0] < water, coast = (h[1] < water) != wet || (h[2] < water) != wet;
            Color color;
            if (coast) color = (Color){ 82, 122, 140, 255 };
            else if (wet) color = MixColor((Color){ 176, 206, 210, 255 }, (Color){ 146, 184, 196, 255 }, Saturate((water - h[0]) / 40.0f));
            else {
                color = TintHeight(tint, h[0]);
                // Light from the top left corner, the custom on printed maps.
                float slope = ((h[1] - h[0]) + (h[2] - h[0])) * SHARPNESS / cell;
                color = ShadeColor(color, ClampF(1.0f + slope * 0.28f, 0.74f, 1.08f));
                float line = floorf(h[0] / tint->contour);
                if (floorf(h[1] / tint->contour) > line || floorf(h[2] / tint->contour) > line || floorf(h[1] / tint->contour) < line || floorf(h[2] / tint->contour) < line) color = MixColor(color, (Color){ 126, 92, 62, 255 }, 0.34f);
            }
            pixels[y * image.width + x] = color;
        }
    }
    if (sheet.id != 0) UnloadTexture(sheet);
    sheet = LoadTextureFromImage(image);
    SetTextureFilter(sheet, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(sheet, TEXTURE_WRAP_CLAMP);
    UnloadImage(image);
}

void UnloadChart(void) {
    if (sheet.id != 0) UnloadTexture(sheet);
    sheet = (Texture2D){ 0 };
    sheetLevel = -1;
}

// --- Symbols ---------------------------------------------------------------

static void DrawSpot(Rectangle area, const WorldObject *spot) {
    float yaw = spot->yaw * DEG2RAD, half = spot->type == OBJECT_RUNWAY ? spot->length * 0.5f : 0.0f;
    Vector2 along = { -sinf(yaw) * half, -cosf(yaw) * half }, at = { spot->x, spot->z };
    Vector2 a = Place(area, Vector2Subtract(at, along)), b = Place(area, Vector2Add(at, along));
    if (spot->type == OBJECT_RUNWAY) {
        DrawStroke(a, b, 6.0f, chartInk);
        DrawStroke(a, b, 1.2f, paper);
        return;
    }
    FillDot(a, 6.0f, chartInk);
    FillDot(a, 3.6f, paper);
}

static void DrawWaypoint(Vector2 at, TaskType type) {
    if (type == TASK_HOVER) {
        DrawStroke((Vector2){ at.x - 6.0f, at.y }, (Vector2){ at.x + 6.0f, at.y }, 6.0f, paper);
        DrawStroke((Vector2){ at.x, at.y - 6.0f }, (Vector2){ at.x, at.y + 6.0f }, 6.0f, paper);
        DrawStroke((Vector2){ at.x - 5.0f, at.y }, (Vector2){ at.x + 5.0f, at.y }, 3.0f, course);
        DrawStroke((Vector2){ at.x, at.y - 5.0f }, (Vector2){ at.x, at.y + 5.0f }, 3.0f, course);
        return;
    }
    if (type == TASK_CLIMB || type == TASK_SPEED) {     // No place to reach, only a direction: up, or faster.
        Vector2 d = type == TASK_CLIMB ? (Vector2){ 0.0f, -1.0f } : (Vector2){ 1.0f, 0.0f }, n = { -d.y, d.x };
        for (int pass = 0; pass < 2; pass++) {
            float size = pass == 0 ? 11.0f : 7.5f, back = size * 0.62f;
            Vector2 tip = Vector2Add(at, Vector2Scale(d, size)), base = Vector2Subtract(at, Vector2Scale(d, back));
            FillTriangle2(tip, Vector2Add(base, Vector2Scale(n, size * 0.85f)), Vector2Subtract(base, Vector2Scale(n, size * 0.85f)), pass == 0 ? paper : course);
        }
        return;
    }
    float r = type == TASK_GATE ? 3.4f : 5.2f;
    FillDot(at, r + 1.6f, course);
    if (type != TASK_LAND && type != TASK_DITCH && type != TASK_MOOR) FillDot(at, r - 0.6f, paper);
}

static void DrawStart(Vector2 at, Vector2 toward) {
    Vector2 f = Vector2Normalize(Vector2Subtract(toward, at)), n = { -f.y, f.x };
    if (Vector2Length(f) < 0.5f) { f = (Vector2){ 0.0f, -1.0f }; n = (Vector2){ 1.0f, 0.0f }; }
    #define AT(forward, side) Vector2Add(at, Vector2Add(Vector2Scale(f, (forward)), Vector2Scale(n, (side))))
    FillDot(at, 11.0f, paper);
    DrawStroke(AT(8.0f, 0.0f), AT(-7.0f, 0.0f), 2.6f, chartInk);
    DrawStroke(AT(1.5f, -8.0f), AT(1.5f, 8.0f), 2.8f, chartInk);
    DrawStroke(AT(-6.0f, -3.5f), AT(-6.0f, 3.5f), 2.2f, chartInk);
    #undef AT
}

static void DrawScale(Rectangle area) {
    // The longest round distance that fits in a quarter of the sheet.
    static const float lengths[] = { 5000.0f, 2000.0f, 1000.0f, 500.0f };
    float zoom = area.width / metersWide, length = lengths[COUNT_OF(lengths) - 1];
    for (int i = COUNT_OF(lengths) - 1; i >= 0; i--) if (lengths[i] * zoom < area.width * 0.24f) length = lengths[i];
    float width = length * zoom, x = area.x + 12.0f, y = area.y + area.height - 12.0f;
    const char *label = length >= 1000.0f ? TextFormat("%d km", (int)(length / 1000.0f)) : TextFormat("%d m", (int)length);
    FillRect((Rectangle){ area.x + 4.0f, y - 20.0f, width + 16.0f, 28.0f }, WithAlpha(paper, 0.72f));
    DrawStroke((Vector2){ x, y }, (Vector2){ x + width, y }, 2.0f, chartInk);
    DrawStroke((Vector2){ x, y - 4.0f }, (Vector2){ x, y }, 2.0f, chartInk);
    DrawStroke((Vector2){ x + width, y - 4.0f }, (Vector2){ x + width, y }, 2.0f, chartInk);
    DrawLabel(label, x + width * 0.5f, y - 17.0f, 13.0f, chartInk, WEIGHT_BOLD, ALIGN_CENTER);

    Vector2 north = turned ? (Vector2){ 1.0f, 0.0f } : (Vector2){ 0.0f, -1.0f }, side = { -north.y, north.x }, at = { area.x + area.width - 26.0f, area.y + 24.0f };
    FillDot(at, 18.0f, WithAlpha(paper, 0.72f));
    Vector2 tip = Vector2Add(at, Vector2Scale(north, 15.0f)), base = Vector2Add(at, Vector2Scale(north, 6.0f));
    FillTriangle2(tip, Vector2Add(base, Vector2Scale(side, 5.0f)), Vector2Subtract(base, Vector2Scale(side, 5.0f)), chartInk);
    Vector2 letter = Vector2Subtract(at, Vector2Scale(north, 4.0f));
    DrawLabel("N", letter.x, letter.y - 7.0f, 14.0f, chartInk, WEIGHT_BOLD, ALIGN_CENTER);
}

void DrawMissionChart(Rectangle area, int index, float progress) {
    const LevelDef *level = GetLevel(index);
    if (sheetLevel != index) {
        FindPoints(level);
        FrameRoute(level);
        PrintSheet(level);
        sheetLevel = index;
    }
    BeginClip(area);
    if (sheet.id != 0) DrawCanvasTexture(sheet, area);
    const WorldObject *spot = NULL;
    for (int i = 0; i < MAX_RADARS; i++) {
        const Radar *radar = &level->radars[i];
        if (radar->radius <= 0.0f) continue;
        Vector2 at = Place(area, (Vector2){ radar->x + GetLevelPathOffset(level, radar->z), radar->z });
        float radius = radar->radius * area.width / metersWide;
        FillDot(at, radius, WithAlpha(danger, 0.16f));
        for (int k = 0; k < 24; k++) DrawArc(at, radius, (float)k * 15.0f, (float)k * 15.0f + 8.0f, 1.6f, danger);
    }
    for (int k = 0; (spot = GetSpot(level, k)) != NULL; k++) if (IsLandingSpot(spot->type)) DrawSpot(area, spot);
    float reached = Saturate(progress) * (float)((pointCount - 1) * PATH_STEPS);      // The course draws itself.
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 1; i < pointCount; i++) {
            for (int s = 0; s < PATH_STEPS && (float)((i - 1) * PATH_STEPS + s) < reached; s++) {
                Vector2 a = Place(area, GetLegPoint(level, i, (float)s / PATH_STEPS)), b = Place(area, GetLegPoint(level, i, (float)(s + 1) / PATH_STEPS));
                DrawStroke(a, b, pass == 0 ? 5.0f : 2.4f, pass == 0 ? paper : course);
            }
        }
    }
    for (int i = pointCount - 1; i >= 1; i--) if ((float)(i * PATH_STEPS) <= reached + 0.01f) DrawWaypoint(Place(area, points[i]), level->tasks[i - 1].type);
    DrawStart(Place(area, points[0]), Place(area, GetLegPoint(level, 1, 0.1f)));
    DrawScale(area);
    EndClip();
}

// --- Progress --------------------------------------------------------------

int GetFirstShown(int last, int count) {
    int end = (int)Clamp((float)last + 1.0f, (float)PROGRESS_LEVELS, (float)count);
    return end > PROGRESS_LEVELS ? end - PROGRESS_LEVELS : 0;
}

void DrawProgressRoute(float x, float y, float width, const Profile *profile) {
    static const float heights[5] = { 0.0f, -7.0f, -3.0f, 6.0f, 3.0f };
    const Color medals[3] = { COLOR_GOLD, COLOR_SILVER, COLOR_BRONZE };
    Vector2 previous = { 0 };
    bool foundNext = false;
    int begin = GetFirstShown(profile->lastLevel, GetLevelCount()), count = (int)fminf((float)GetLevelCount(), (float)PROGRESS_LEVELS);
    float step = (width - 12.0f) / (float)(count > 1 ? count - 1 : 1);
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < count; i++) {
            Vector2 at = { x + 6.0f + step * (float)i, y + heights[(begin + i) % 5] };
            float best = GetBestOfBoth(profile, begin + i);
            if (pass == 0) {
                if (i > 0) DrawStroke(previous, at, 1.6f, WithAlpha(COLOR_IVORY, 0.45f));
                previous = at;
            } else if (best > 0.0f) {
                int medal = GetMedal(GetLevel(begin + i), best);
                FillDot(at, 5.0f, medal < 3 ? medals[medal] : COLOR_IVORY);
            } else {
                bool first = !foundNext;
                foundNext = true;
                FillDot(at, first ? 6.0f : 3.4f, first ? COLOR_ACCENT : COLOR_IVORY);
                FillDot(at, first ? 3.0f : 1.8f, COLOR_INK);
            }
        }
    }
}
