#include "render.h"

#include <math.h>
#include <stddef.h>

#include "effects.h"
#include "platform.h"
#include "rlgl.h"
#include "scenery.h"
#include "shaders.h"
#include "target.h"
#include "terrain.h"
#include "trees.h"
#include "worker.h"

#define NOISE_SIZE 256
#define SHADOW_REACH 130.0f
#define SHADOW_DEPTH 2600.0f
#define FAR_PLANE 30000.0f
#define RINGS_AHEAD 5
#define TREE_SHADOW_HEIGHT 450.0f   // Higher up, the shadow of a tree is too small to see.

typedef struct QualitySettings {
    int shadowSize, shadowTaps;
    bool detail;
    float treeRange, treeDetail, groundDetail;  // Meters, meters, and a factor.
    int cloudPuffs, raindrops;
    int samples, sharpness;     // Samples of each pixel, and of a texture seen from the side.
} QualitySettings;

static const QualitySettings settings[QUALITY_COUNT] = {
    [QUALITY_LOW] = { 0, 4, false, 1300.0f, 160.0f, 0.60f, 260, 260, 0, 1 },
    [QUALITY_MEDIUM] = { 1024, 4, true, 2200.0f, 420.0f, 1.00f, 700, 500, 1, 4 },
    [QUALITY_HIGH] = { 2048, 9, true, 3400.0f, 800.0f, 1.80f, 1400, 900, 4, 8 },
    [QUALITY_ULTRA] = { 4096, 9, true, 5200.0f, 1500.0f, 3.50f, 1400, 900, 8, 16 },
};

static Quality current = QUALITY_HIGH;
static float resolution = 1.0f;     // The part of the lines in use now.
static int sceneLines;              // Height of the image, or 0 for all the lines of the screen.
static Atmosphere atmosphere;
static Texture2D noiseTexture;
static RenderTexture2D shadowTarget;
static Mesh skyMesh;
static Material litMaterial, stageMaterial, terrainMaterial, treeMaterial, fadingTreeMaterial, waterMaterial, skyMaterial, depthMaterial;
static ShaderId lit = SHADER_LIT;   // The one in use: a stage may have a better one.
static RenderTexture2D stageShadow; // A finer shadow map for the stage, while the quality has a coarser one.
static bool plainStage;             // This device cannot even keep up with one aircraft.
static bool ready, patient;
static float ringsShown, ringsClock;   // How many rings of the course have appeared, and when.

// --- Atmosphere ------------------------------------------------------------

static Vector3 DirectionFrom(float elevation, float azimuth) {
    float e = elevation * DEG2RAD, a = azimuth * DEG2RAD;
    return (Vector3){ cosf(e) * sinf(a), sinf(e), -cosf(e) * cosf(a) };
}

static Atmosphere GetAtmosphere(const World *world) {
    Atmosphere a = { .exposure = 0.80f };
    switch (world->timeOfDay) {
        case TIME_MORNING:
            a = (Atmosphere){ DirectionFrom(17.0f, 75.0f), { 3.4f, 2.45f, 1.55f }, { 0.42f, 0.52f, 0.72f }, { 0.20f, 0.17f, 0.15f }, { 0.13f, 0.27f, 0.58f }, { 0.86f, 0.74f, 0.62f }, 15000.0f, 0.45f, 0.0f, 0.0f, 0.85f, 0.15f, 0.0f };
            break;
        case TIME_SUNSET:
            a = (Atmosphere){ DirectionFrom(9.0f, 290.0f), { 3.6f, 1.75f, 0.75f }, { 0.36f, 0.36f, 0.54f }, { 0.17f, 0.12f, 0.12f }, { 0.12f, 0.17f, 0.42f }, { 0.95f, 0.50f, 0.28f }, 15000.0f, 0.55f, 0.0f, 0.0f, 0.90f, 0.75f, 0.0f };
            break;
        case TIME_NIGHT:
            a = (Atmosphere){ DirectionFrom(38.0f, 150.0f), { 0.34f, 0.42f, 0.62f }, { 0.070f, 0.095f, 0.165f }, { 0.030f, 0.035f, 0.050f }, { 0.006f, 0.012f, 0.040f }, { 0.040f, 0.060f, 0.115f }, 14000.0f, 0.25f, 1.0f, 1.0f, 1.25f, 1.0f, 0.0f };
            break;
        case TIME_STORM:
            a = (Atmosphere){ DirectionFrom(48.0f, 120.0f), { 0.55f, 0.56f, 0.60f }, { 0.34f, 0.39f, 0.46f }, { 0.13f, 0.14f, 0.14f }, { 0.14f, 0.17f, 0.22f }, { 0.34f, 0.38f, 0.43f }, 8000.0f, 1.0f, 0.0f, 0.0f, 0.95f, 0.85f, 0.0f };
            break;
        case TIME_SNOWFALL:
            a = (Atmosphere){ DirectionFrom(35.0f, 140.0f), { 0.95f, 0.96f, 1.02f }, { 0.52f, 0.58f, 0.68f }, { 0.30f, 0.32f, 0.36f }, { 0.38f, 0.45f, 0.54f }, { 0.62f, 0.67f, 0.74f }, 7500.0f, 0.95f, 0.0f, 0.0f, 0.90f, 0.55f, 0.0f };
            break;
        case TIME_NOON: case TIME_COUNT: default:
            a = (Atmosphere){ DirectionFrom(50.0f, 130.0f), { 3.1f, 2.85f, 2.45f }, { 0.46f, 0.62f, 0.86f }, { 0.26f, 0.23f, 0.18f }, { 0.09f, 0.24f, 0.60f }, { 0.56f, 0.72f, 0.90f }, 17000.0f, 0.35f, 0.0f, 0.0f, 0.78f, 0.0f, 0.0f };
            break;
    }
    if (world->map == MAP_CANYON && world->timeOfDay == TIME_NOON) a.horizonColor = (Vector3){ 0.74f, 0.74f, 0.74f };
    if (world->weather.visibility > 0.0f) a.visibility = world->weather.visibility;
    return a;
}

// Above most of the air there is no haze, and by day the sky turns black.
static float GetVisibility(float altitude) { return Lerp(atmosphere.visibility, fmaxf(atmosphere.visibility, 90000.0f), SmoothStep(4000.0f, 24000.0f, altitude)); }

static Atmosphere GetAtmosphereAt(float altitude) {
    Atmosphere a = atmosphere;
    float thin = SmoothStep(5000.0f, 24000.0f, altitude);
    a.visibility = GetVisibility(altitude);
    a.depth = thin;
    a.horizonColor = Vector3Lerp(a.horizonColor, Vector3Scale((Vector3){ 0.42f, 0.62f, 0.92f }, fminf(Vector3Length(a.sunColor) * 0.3f, 1.0f)), thin * 0.75f);
    a.zenithColor = Vector3Lerp(a.zenithColor, Vector3Scale(a.zenithColor, 0.03f), thin);
    a.cloudCover *= 1.0f - SmoothStep(7000.0f, 12000.0f, altitude);
    a.stars = fmaxf(a.stars, SmoothStep(0.55f, 1.0f, thin) * 0.8f);
    return a;
}

static Vector3 ToLinear(Color color) {
    float r = (float)color.r / 255.0f, g = (float)color.g / 255.0f, b = (float)color.b / 255.0f;
    return (Vector3){ r * r, g * g, b * b };
}

static void SetGroundPalette(MapId map) {
    typedef struct Palette { Color grassLight, grassDark, wood, rockLight, rockDark, shore, snow; float snowLine, shoreLine, strata, slopeLimit; } Palette;
    static const Palette palettes[MAP_COUNT] = {
        [MAP_VALLEY] = { { 116, 128, 72, 255 }, { 82, 104, 58, 255 }, { 52, 76, 42, 255 }, { 142, 136, 126, 255 }, { 96, 92, 88, 255 }, { 150, 138, 108, 255 }, { 238, 242, 248, 255 }, 900.0f, 4.0f, 0.0f, 0.17f },
        [MAP_ISLANDS] = { { 114, 132, 74, 255 }, { 72, 102, 56, 255 }, { 52, 88, 46, 255 }, { 134, 124, 110, 255 }, { 84, 78, 72, 255 }, { 232, 214, 172, 255 }, { 255, 255, 255, 255 }, 9000.0f, 7.0f, 0.0f, 0.20f },
        [MAP_CANYON] = { { 196, 138, 92, 255 }, { 172, 108, 72, 255 }, { 150, 110, 76, 255 }, { 206, 128, 84, 255 }, { 142, 70, 50, 255 }, { 190, 150, 110, 255 }, { 255, 255, 255, 255 }, 9000.0f, -900.0f, 0.85f, 0.08f },
        [MAP_ALPS] = { { 200, 208, 214, 255 }, { 150, 158, 150, 255 }, { 62, 80, 66, 255 }, { 124, 124, 130, 255 }, { 72, 74, 82, 255 }, { 150, 150, 150, 255 }, { 240, 244, 250, 255 }, 240.0f, -900.0f, 0.0f, 0.22f },
    };
    const Palette *p = &palettes[map];
    SetUniformVec3(SHADER_TERRAIN, "grassLight", ToLinear(p->grassLight));
    SetUniformVec3(SHADER_TERRAIN, "grassDark", ToLinear(p->grassDark));
    SetUniformVec3(SHADER_TERRAIN, "woodColor", ToLinear(p->wood));
    SetUniformVec3(SHADER_TERRAIN, "rockLight", ToLinear(p->rockLight));
    SetUniformVec3(SHADER_TERRAIN, "rockDark", ToLinear(p->rockDark));
    SetUniformVec3(SHADER_TERRAIN, "shoreColor", ToLinear(p->shore));
    SetUniformVec3(SHADER_TERRAIN, "snowColor", ToLinear(p->snow));
    SetUniformFloat(SHADER_TERRAIN, "snowLine", p->snowLine);
    SetUniformFloat(SHADER_TERRAIN, "shoreLine", p->shoreLine);
    SetUniformFloat(SHADER_TERRAIN, "strata", p->strata);
    SetUniformFloat(SHADER_TERRAIN, "slopeLimit", p->slopeLimit);
}

// --- Textures and targets --------------------------------------------------

// Noise that repeats without seams, by blending the four corners of a larger field.
static float TiledNoise(float x, float y, float cells, int octaves, uint32_t seed) {
    float u = x / NOISE_SIZE, v = y / NOISE_SIZE;
    float a = Fbm2(u * cells, v * cells, octaves, seed), b = Fbm2((u - 1.0f) * cells, v * cells, octaves, seed);
    float c = Fbm2(u * cells, (v - 1.0f) * cells, octaves, seed), d = Fbm2((u - 1.0f) * cells, (v - 1.0f) * cells, octaves, seed);
    float su = SmoothStep(0.0f, 1.0f, u), sv = SmoothStep(0.0f, 1.0f, v);
    float sum = Lerp(Lerp(a, b, su), Lerp(c, d, su), sv);
    // Blending flattens the middle. Give it back its contrast.
    float w = sqrtf((su * su + (1.0f - su) * (1.0f - su)) * (sv * sv + (1.0f - sv) * (1.0f - sv)));
    return sum / fmaxf(w, 0.1f);
}

// Red: broad noise. Green: another one. Blue and alpha: the slope of the red one.
static Texture2D MakeNoiseTexture(void) {
    static float heights[NOISE_SIZE][NOISE_SIZE];
    Image image = GenImageColor(NOISE_SIZE, NOISE_SIZE, BLANK);
    for (int y = 0; y < NOISE_SIZE; y++) {
        for (int x = 0; x < NOISE_SIZE; x++) heights[y][x] = TiledNoise((float)x, (float)y, 6.0f, 6, 211U);
    }
    Color *pixels = (Color *)image.data;
    for (int y = 0; y < NOISE_SIZE; y++) {
        for (int x = 0; x < NOISE_SIZE; x++) {
            float dx = heights[y][(x + NOISE_SIZE - 1) % NOISE_SIZE] - heights[y][(x + 1) % NOISE_SIZE];
            float dy = heights[(y + NOISE_SIZE - 1) % NOISE_SIZE][x] - heights[(y + 1) % NOISE_SIZE][x];
            float other = TiledNoise((float)x, (float)y, 13.0f, 4, 977U);
            pixels[y * NOISE_SIZE + x] = (Color){ (unsigned char)(Saturate(heights[y][x] * 0.9f + 0.5f) * 255.0f), (unsigned char)(Saturate(other * 0.9f + 0.5f) * 255.0f),
                                                  (unsigned char)(Saturate(dx * 3.2f + 0.5f) * 255.0f), (unsigned char)(Saturate(dy * 3.2f + 0.5f) * 255.0f) };
        }
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(texture, TEXTURE_WRAP_REPEAT);
    return texture;
}

static Material MakeMaterial(ShaderId id) {
    Material material = LoadMaterialDefault();
    material.shader = GetGameShader(id);
    material.maps[MAP_NOISE].texture = noiseTexture;
    if (shadowTarget.id != 0) material.maps[MAP_SHADOW].texture = shadowTarget.texture;
    return material;
}

static void FreeMaterial(Material *material) {
    MemFree(material->maps);        // The shader and the textures are shared.
    *material = (Material){ 0 };
}

static void FreeStage(void) {
    if (stageShadow.id != 0) UnloadRenderTexture(stageShadow);
    stageShadow = (RenderTexture2D){ 0 };
}

static void FreeQualityResources(void) {
    FreeMaterial(&litMaterial);
    FreeMaterial(&stageMaterial);
    FreeMaterial(&terrainMaterial);
    FreeMaterial(&treeMaterial);
    FreeMaterial(&fadingTreeMaterial);
    FreeMaterial(&waterMaterial);
    FreeMaterial(&skyMaterial);
    FreeMaterial(&depthMaterial);
    if (shadowTarget.id != 0) UnloadRenderTexture(shadowTarget);
    shadowTarget = (RenderTexture2D){ 0 };
    FreeStage();
    UnloadGameShaders();
}

static RenderTexture2D LoadShadowTarget(int size) {
    RenderTexture2D made = LoadRenderTexture(size, size);
    SetTextureFilter(made.texture, TEXTURE_FILTER_POINT);
    SetTextureWrap(made.texture, TEXTURE_WRAP_CLAMP);
    return made;
}

static bool LoadQualityResources(void) {
    const QualitySettings *s = &settings[current];
    bool ok = LoadGameShaders(s->shadowTaps, s->detail);
    rlTextureParameters(noiseTexture.id, RL_TEXTURE_FILTER_ANISOTROPIC, s->sharpness);
    if (s->shadowSize > 0) {
        shadowTarget = LoadShadowTarget(s->shadowSize);
    }
    litMaterial = MakeMaterial(SHADER_LIT);
    stageMaterial = MakeMaterial(GetGameShader(SHADER_STAGE).id != 0 ? SHADER_STAGE : SHADER_LIT);
    terrainMaterial = MakeMaterial(SHADER_TERRAIN);
    treeMaterial = MakeMaterial(SHADER_TREE);
    fadingTreeMaterial = MakeMaterial(SHADER_TREE_FADE);
    waterMaterial = MakeMaterial(SHADER_WATER);
    skyMaterial = MakeMaterial(SHADER_SKY);
    depthMaterial = MakeMaterial(SHADER_DEPTH);
    waterMaterial.maps[MAP_DEPTH].texture = GetWaterDepthTexture();
    return ok;
}

bool InitRenderer(Quality quality) {
    current = quality;
    rlDrawRenderBatchActive();
    noiseTexture = MakeNoiseTexture();
    skyMesh = GenMeshCube(2.0f, 2.0f, 2.0f);
    AnswerSystem();
    bool ok = LoadQualityResources();
    AnswerSystem();
    LoadAircraftModels();
    LoadScenery();
    LoadEffects();
    AnswerSystem();
    ready = true;
    return ok;
}

void ShutdownRenderer(void) {
    if (!ready) return;
    FreeQualityResources();
    UnloadEffects();
    UnloadTrees();
    UnloadScenery();
    UnloadAircraftModels();
    FreeTerrain();
    UnloadMesh(skyMesh);
    UnloadTexture(noiseTexture);
    UnloadTargets();
    ready = false;
}

static MapId paletteMap = MAP_VALLEY;
static int sceneStage;              // Of the preparation of a scene.

void SetRenderQuality(Quality quality) {
    if (quality == current || !ready) return;
    current = quality;
    FreeQualityResources();
    LoadQualityResources();
    SetGroundPalette(paletteMap);
}

Quality GetRenderQuality(void) { return current; }
void SetRenderResolution(float share) { resolution = ClampF(share, 0.4f, 1.0f); }
float GetRenderResolution(void) { return resolution; }
void SetRenderLines(int lines) { sceneLines = lines; }
void SetRenderPatience(bool on) { patient = on; }

void ClearScene(void) {
    FreeStage();
    plainStage = false;
    ForgetTrees();
    FreeTerrain();
    ClearEffects();
    sceneStage = 0;
}

void PlanScene(const World *world) { PlanTerrain(world, GetAtmosphere(world).sunDirection); }

bool FinishScene(const World *world, Vector3 start) {
    if (sceneStage == 0) {
        if (!UploadTerrain()) return false;
        atmosphere = GetAtmosphere(world);
        paletteMap = world->map;
        waterMaterial.maps[MAP_DEPTH].texture = GetWaterDepthTexture();
        PrepareScenery(world);
        PlantTrees(world);
        SetGroundPalette(world->map);
        SetUniformFloat(SHADER_WATER, "mapSize", TERRAIN_HALF_SIZE * 2.0f);
        sceneStage = 1;
        return false;
    }
    if (!IsWorkDone()) WaitTime(0.001);
    return GrowTrees(start, settings[current].treeRange, settings[current].treeDetail);
}

void PrepareScene(const World *world, Vector3 start) {
    ClearScene();
    PlanScene(world);
    while (!FinishScene(world, start)) {}
}

// --- Passes ----------------------------------------------------------------

static float GetShadowSize(void) { return fmaxf(lit == SHADER_STAGE ? (float)stageShadow.texture.width : (float)settings[current].shadowSize, 1.0f); }

static Matrix GetShadowMatrix(Vector3 focus, float reach) {
    Vector3 up = fabsf(atmosphere.sunDirection.y) > 0.95f ? (Vector3){ 0, 0, 1 } : (Vector3){ 0, 1, 0 };
    // Snap to whole texels so that edges do not crawl while flying.
    Vector3 right = Vector3Normalize(Vector3CrossProduct(up, atmosphere.sunDirection)), top = Vector3CrossProduct(atmosphere.sunDirection, right);
    float texel = 2.0f * reach / GetShadowSize();
    float r = Vector3DotProduct(focus, right), t = Vector3DotProduct(focus, top);
    focus = Vector3Add(focus, Vector3Scale(right, floorf(r / texel) * texel - r));
    focus = Vector3Add(focus, Vector3Scale(top, floorf(t / texel) * texel - t));
    Vector3 eye = Vector3Add(focus, Vector3Scale(atmosphere.sunDirection, 500.0f));
    return MatrixMultiply(MatrixLookAt(eye, focus, up), MatrixOrtho(-(double)reach, (double)reach, -(double)reach, (double)reach, 1.0, (double)SHADOW_DEPTH));
}

static void DrawDepthMesh(Mesh mesh, Matrix transform) { DrawMesh(mesh, depthMaterial, transform); }
static void DrawLitMesh(Mesh mesh, Matrix transform) { DrawMesh(mesh, lit == SHADER_STAGE ? stageMaterial : litMaterial, transform); }

// The skin shows its panels and some wear. Larger aircraft have larger panels.
float GetPanelSize(AircraftId id) { return 0.50f + 0.45f * GetAircraft(id)->bodyRadius; }

static void DrawSkin(AircraftId id, const AircraftPose *pose) {
    SetUniformFloat(lit, "panel", GetPanelSize(id));
    DrawAircraftModel(id, pose, DrawLitMesh);
    SetUniformFloat(lit, "panel", 0.0f);
}

// Only the near side of each pane, over all that can be seen through it.
static void DrawGlass(AircraftId id, const AircraftPose *pose) {
    rlDisableDepthMask();
    DrawAircraftGlass(id, pose, DrawLitMesh);
    rlEnableDepthMask();
}

static void BeginShadowMap(Matrix shadowMatrix) {
    BeginTextureMode(lit == SHADER_STAGE ? stageShadow : shadowTarget);
    ClearBackground(WHITE);
    rlDrawRenderBatchActive();
    rlSetMatrixProjection(shadowMatrix);
    rlSetMatrixModelview(MatrixIdentity());
    rlEnableDepthTest();
    rlDisableColorBlend();
    rlDisableBackfaceCulling();
    SetViewVolume(shadowMatrix);
}

static void EndShadowMap(void) {
    rlEnableBackfaceCulling();
    rlEnableColorBlend();
    rlDisableDepthTest();
    EndTextureMode();
}

static void RenderShadowMap(const SceneView *view, Matrix shadowMatrix) {
    BeginShadowMap(shadowMatrix);
    if (view->flight != NULL && !view->hideAircraft) DrawAircraftModel(view->flight->id, &view->pose, DrawDepthMesh);
    if (view->world != NULL) {
        Vector3 focus = view->flight != NULL ? view->flight->position : view->camera.target;
        DrawObjects(view->world, LAYER_SOLID, focus, 700.0f, DrawDepthMesh);
        float height = view->flight == NULL ? 0.0f : view->flight->heightAboveGround;
        if (height < TREE_SHADOW_HEIGHT) {
            SetUniformFloat(SHADER_DEPTH, "wither", SmoothStep(TREE_SHADOW_HEIGHT * 0.5f, TREE_SHADOW_HEIGHT, height));
            DrawTrees(focus, SHADOW_REACH * 1.5f, settings[current].treeDetail, depthMaterial, NULL);
            SetUniformFloat(SHADER_DEPTH, "wither", 0.0f);
        }
    }
    EndShadowMap();
}

static void DrawSky(Camera3D camera) {
    rlDisableDepthMask();
    DrawMesh(skyMesh, skyMaterial, MatrixMultiply(MatrixScale(50.0f, 50.0f, 50.0f), MatrixTranslate(camera.position.x, camera.position.y, camera.position.z)));
    rlEnableDepthMask();
}

static void SetTint(Color color) { litMaterial.maps[MATERIAL_MAP_ALBEDO].color = stageMaterial.maps[MATERIAL_MAP_ALBEDO].color = color; }

static Matrix FaceNormal(Vector3 normal, Vector3 position, float scale) {
    Vector3 reference = fabsf(normal.y) > 0.98f ? (Vector3){ 1, 0, 0 } : (Vector3){ 0, 1, 0 };
    Vector3 x = Vector3Normalize(Vector3CrossProduct(reference, normal)), y = Vector3CrossProduct(normal, x);
    return (Matrix){ x.x * scale, y.x * scale, normal.x * scale, position.x, x.y * scale, y.y * scale, normal.y * scale, position.y,
                     x.z * scale, y.z * scale, normal.z * scale, position.z, 0.0f, 0.0f, 0.0f, 1.0f };
}

static void DrawMissionRings(const SceneView *view) {
    const Mission *mission = view->mission;
    float now = view->world->time, pulse = 0.5f + 0.5f * sinf(now * 4.0f);
    // Each new ring grows in its place while the one just passed goes away.
    float wanted = (float)(mission->current + RINGS_AHEAD), passed = now - ringsClock;
    ringsClock = now;
    if (passed < 0.0f || passed > 0.5f || ringsShown > wanted || ringsShown < wanted - 2.0f) ringsShown = wanted;
    else ringsShown = fminf(ringsShown + passed * 1.6f, wanted);
    for (int i = mission->current; i < mission->taskCount; i++) {
        const Task *task = &mission->level->tasks[i];
        if (task->type != TASK_RING) continue;
        int ahead = i - mission->current;
        float grown = SmoothStep(0.0f, 1.0f, ringsShown - (float)i);
        if (ahead >= RINGS_AHEAD || grown <= 0.0f) break;
        Color color = ahead == 0 ? MixColor((Color){ 255, 184, 60, 255 }, (Color){ 255, 226, 140, 255 }, pulse) : ahead == 1 ? (Color){ 214, 206, 190, 255 } : (Color){ 150, 150, 150, 255 };
        SetTint(color);
        DrawLitMesh(GetRingMesh(), FaceNormal(GetRingNormal(task), mission->targets[i], task->radius * grown));
    }
    SetTint(WHITE);
}

static void DrawMissionMarkers(const SceneView *view) {
    const Mission *mission = view->mission;
    const LevelDef *level = mission->level;
    for (int i = 0; i < MAX_RADARS; i++) {
        const Radar *radar = &level->radars[i];
        if (radar->radius <= 0.0f) continue;
        Vector3 base = { radar->x, 0.0f, radar->z };
        base.x += GetLevelPathOffset(level, radar->z);
        base.y = fmaxf(GetTerrainHeight(view->world, base.x, base.z), view->world->waterLevel);
        Color color = MixColor((Color){ 255, 150, 90, 70 }, (Color){ 255, 50, 40, 150 }, mission->detection);
        SetTint(color);
        rlDisableBackfaceCulling();
        rlDisableDepthMask();
        DrawLitMesh(GetDomeMesh(), MatrixMultiply(MatrixScale(radar->radius, radar->radius, radar->radius), MatrixTranslate(base.x, base.y, base.z)));
        rlEnableDepthMask();
        rlEnableBackfaceCulling();
    }
    SetTint(WHITE);
    if (mission->current >= mission->taskCount) return;
    const Task *task = &level->tasks[mission->current];
    if (task->type == TASK_RING || task->type == TASK_FOLLOW || !HasTarget(task)) return;
    Vector3 target = mission->targets[mission->current];
    float distance = Vector3Distance(view->camera.position, target);
    float fade = SmoothStep(120.0f, 500.0f, distance);
    float width = fmaxf(5.0f, distance * 0.007f);
    Vector3 base = target;
    if (task->type == TASK_GATE || task->type == TASK_DROP) base.y = fmaxf(GetTerrainHeight(view->world, base.x, base.z), view->world->waterLevel);
    Color color = task->type == TASK_GATE ? (Color){ 92, 200, 232, 255 } : (Color){ 255, 206, 96, 255 };
    DrawBeam(view->camera, base, 900.0f, width, WithAlpha(color, 0.75f * fade));
}

static void DrawTraffic(const World *world, Vector3 eye, float sight, bool glass) {
    for (int i = 0; i < world->objectCount && world->traffic; i++) {
        const WorldObject *object = &world->objects[i];
        if (object->type != OBJECT_AIRPLANE || !IsInView(object->position, 60.0f)) continue;
        if (Vector3Distance(object->position, eye) > sight) continue;
        AircraftPose pose = { .transform = GetTrafficTransform(object), .power = 0.7f, .rotorAngle = world->time * 30.0f };
        if (glass) DrawGlass(AIRCRAFT_JUMBO, &pose);
        else DrawSkin(AIRCRAFT_JUMBO, &pose);
    }
}

static void DrawAircraftLights(const SceneView *view) {
    if (view->flight == NULL || view->hideAircraft || view->inCockpit) return;
    const AircraftModel *model = GetAircraftModel(view->flight->id);
    float size = 0.12f + view->flight->spec->wingSpan * 0.012f, time = view->world->time;
    float base = 0.35f + 0.65f * atmosphere.lamps;
    bool strobe = fmodf(time, 1.2f) < 0.07f || (fmodf(time, 1.2f) > 0.16f && fmodf(time, 1.2f) < 0.22f);
    DrawGlow(view->camera, Vector3Transform(model->lights[0], view->pose.transform), size * (1.4f + base), WithAlpha((Color){ 255, 60, 50, 255 }, base));
    DrawGlow(view->camera, Vector3Transform(model->lights[1], view->pose.transform), size * (1.4f + base), WithAlpha((Color){ 60, 255, 110, 255 }, base));
    if (strobe) DrawGlow(view->camera, Vector3Transform(model->lights[2], view->pose.transform), size * 5.0f, (Color){ 255, 250, 240, 255 });
}

static void Rest(void) {
    if (!patient) return;
    rlDrawRenderBatchActive();
    WaitForGraphics();
    AnswerSystem();
}

static void DrawSceneContents(const SceneView *view) {
    const QualitySettings *s = &settings[current];
    const World *world = view->world;
    Vector3 eye = view->camera.position;
    float near = (float)rlGetCullDistanceNear();
    float sight = GetVisibility(eye.y) * 1.02f;        // The haze hides everything beyond.
    // What stands in front comes first, and the ground behind it costs nothing.
    rlDisableBackfaceCulling();
    if (view->flight != NULL && !view->hideAircraft && !view->inCockpit) DrawSkin(view->flight->id, &view->pose);
    DrawTraffic(world, eye, sight, false);
    Rest();
    DrawObjects(world, LAYER_SOLID, eye, fminf(16000.0f, sight), DrawLitMesh);
    if (view->mission != NULL && view->mission->state != MISSION_WON) DrawMissionRings(view);
    SetUniformFloat(lit, "grain", 0.45f);
    SetUniformFloat(lit, "depthBias", near * 0.0040f);
    DrawObjects(world, LAYER_MARKINGS, eye, fminf(9000.0f, sight), DrawLitMesh);
    SetUniformFloat(lit, "depthBias", near * 0.0016f);
    DrawObjects(world, LAYER_PAVEMENT, eye, fminf(16000.0f, sight), DrawLitMesh);
    SetUniformFloat(lit, "grain", 0.0f);
    SetUniformFloat(lit, "depthBias", 0.0f);
    Rest();
    float trees = fminf(s->treeRange, sight);
    GrowTrees(eye, trees, s->treeDetail);
    SetUniformFloat(SHADER_TREE, "growRange", trees);
    SetUniformFloat(SHADER_TREE_FADE, "growRange", trees);
    DrawTrees(eye, trees, s->treeDetail, treeMaterial, &fadingTreeMaterial);
    Rest();
    rlEnableBackfaceCulling();
    DrawTerrain(world, terrainMaterial, eye, s->groundDetail, sight);
    Rest();
    rlDisableBackfaceCulling();
    DrawSky(view->camera);              // After the solid things, which already hide most of it.
    Rest();
    rlEnableBackfaceCulling();
    DrawWater(world, waterMaterial, eye);
    Rest();
    if (view->flight != NULL && !view->hideAircraft && !view->inCockpit) DrawGlass(view->flight->id, &view->pose);
    DrawTraffic(world, eye, sight, true);

    if (view->mission != NULL && view->mission->state != MISSION_WON) DrawMissionMarkers(view);
    Rest();
    DrawClouds(world, view->camera, world->timeOfDay == TIME_STORM || world->timeOfDay == TIME_SNOWFALL ? 0.75f : 0.42f, s->cloudPuffs);
    Rest();
    DrawParticles(view->camera);
    if (view->flight != NULL && !view->hideAircraft) {
        if (!view->inCockpit) DrawSpinDisc(&view->pose, view->flight->id, Saturate(view->flight->power * 2.0f + 0.3f));
        DrawAircraftLights(view);
    }
    DrawPrecipitation(world, view->camera, view->flight != NULL ? view->flight->velocity : Vector3Zero(), s->raindrops);
}

// The cockpit surrounds the camera, so it gets a fresh depth buffer and its own range.
static void DrawCockpit(const SceneView *view) {
    rlDrawRenderBatchActive();
    rlColorMask(false, false, false, false);
    rlClearScreenBuffers();
    rlColorMask(true, true, true, true);
    rlSetClipPlanes(0.05, 30.0);
    SetUniformFloat(lit, "shadowMode", 0.0f);
    BeginMode3D(view->camera);
    rlDisableBackfaceCulling();
    Vector3 eye = view->camera.position;
    DrawCockpitModel(view->flight, MatrixMultiply(QuaternionToMatrix(view->flight->attitude), MatrixTranslate(eye.x, eye.y, eye.z)), DrawLitMesh);
    rlEnableBackfaceCulling();
    EndMode3D();
}

// --- Frames ----------------------------------------------------------------

static void BeginScene(void) {
    int samples = settings[current].samples;
    BeginSceneTarget(sceneLines, resolution, samples < 4 && HasCheapSamples() ? 4 : samples);
}

// The hangar holds a single aircraft, so even a slow device can show it at its best.
static void PrepareStage(void) {
    if (resolution < 0.45f) plainStage = true;
    if (plainStage || GetGameShader(SHADER_STAGE).id == 0) return;
    if (stageShadow.id == 0) {
        stageShadow = LoadShadowTarget(current == QUALITY_LOW ? 1024 : 2048);
        stageMaterial.maps[MAP_SHADOW].texture = stageShadow.texture;
    }
    lit = SHADER_STAGE;
}

static void BeginStage(void) { BeginSceneTarget(sceneLines, plainStage ? resolution : fmaxf(resolution, 0.85f), plainStage ? settings[current].samples : (int)fmaxf((float)settings[current].samples, 4.0f)); }

static void SetSceneUniforms(const SceneView *view, Matrix shadowMatrix, float shadowMode) {
    FrameUniforms frame = { .cameraPosition = view->camera.position, .time = view->world != NULL ? view->world->time : 0.0f, .shadowMatrix = shadowMatrix,
                            .shadowTexel = 1.0f / GetShadowSize(), .shadowMode = shadowMode };
    if (view->flight != NULL) {
        frame.blob = (Vector4){ view->flight->position.x, view->flight->position.y, view->flight->position.z, view->flight->spec->length * 0.42f };
    }
    SetFrameUniforms(&frame);
}

void RenderScene(const SceneView *view) {
    if (!ready || view->world == NULL) return;
    bool shadows = settings[current].shadowSize > 0 && atmosphere.sunDirection.y > 0.02f;
    Vector3 focus = view->flight != NULL ? view->flight->position : view->camera.target;
    // A small aircraft needs sharp shadows, and an airship needs all of it inside.
    float size = view->flight != NULL ? fmaxf(view->flight->spec->wingSpan, view->flight->spec->length) : 20.0f;
    float reach = size < 12.0f ? 90.0f : fmaxf(SHADOW_REACH, size * 0.75f);
    Matrix shadowMatrix = GetShadowMatrix(focus, reach);
    if (shadows) RenderShadowMap(view, shadowMatrix);
    Rest();
    Atmosphere air = GetAtmosphereAt(view->camera.position.y);
    SetAtmosphere(&air);
    SetSceneUniforms(view, shadowMatrix, shadows ? 1.0f : (view->hideAircraft || view->flight == NULL ? 0.0f : 2.0f));
    SetUniformVec3(SHADER_WATER, "shallowColor", view->world->map == MAP_ISLANDS ? (Vector3){ 0.06f, 0.38f, 0.38f } : (Vector3){ 0.07f, 0.17f, 0.15f });
    SetUniformVec3(SHADER_WATER, "deepColor", view->world->map == MAP_ISLANDS ? (Vector3){ 0.006f, 0.062f, 0.130f } : (Vector3){ 0.012f, 0.055f, 0.070f });
    SetUniformFloat(SHADER_WATER, "roughness", 0.35f + Saturate(Vector3Length(view->world->weather.wind) / 16.0f) * 0.5f + view->world->weather.turbulence * 0.3f);

    BeginScene();
    ClearBackground(BLACK);
    float nearPlane = view->inCockpit ? 0.8f : (view->flight != NULL ? ClampF(view->flight->spec->cameraDistance * 0.12f, 1.2f, 3.0f) : 1.5f);
    rlSetClipPlanes((double)nearPlane, (double)(FAR_PLANE + fmaxf(view->camera.position.y, 0.0f) * 2.0f));
    BeginMode3D(view->camera);
    SetViewVolume(MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection()));
    DrawSceneContents(view);
    EndMode3D();
    if (view->inCockpit && view->flight != NULL) DrawCockpit(view);
    EndSceneTarget();
}

// --- Stage -----------------------------------------------------------------

static const Atmosphere studio = {
    .sunDirection = { -0.42f, 0.74f, 0.52f }, .sunColor = { 2.7f, 2.55f, 2.35f }, .skyLight = { 0.44f, 0.58f, 0.82f }, .groundLight = { 0.20f, 0.18f, 0.17f },
    .zenithColor = { 0.035f, 0.105f, 0.260f }, .horizonColor = { 0.050f, 0.150f, 0.340f }, .visibility = 150.0f, .exposure = 0.85f, .lamps = 0.8f,
};

void RenderStage(const Stage *stage, const StageItem *items, int count) {
    if (!ready) return;
    PrepareStage();
    Vector3 savedSun = atmosphere.sunDirection;
    atmosphere.sunDirection = Vector3Normalize(studio.sunDirection);
    bool shadows = lit == SHADER_STAGE || settings[current].shadowSize > 0;
    Matrix shadowMatrix = GetShadowMatrix(stage->camera.target, 18.0f);
    if (shadows) {
        BeginShadowMap(shadowMatrix);
        for (int i = 0; i < count; i++) if (items[i].alpha > 0.5f && items[i].mesh.vertexCount > 0) DrawDepthMesh(items[i].mesh, items[i].transform);
        EndShadowMap();
    }
    Atmosphere light = studio;
    light.sunDirection = atmosphere.sunDirection;
    atmosphere.sunDirection = savedSun;
    SetAtmosphere(&light);
    SceneView view = { .camera = stage->camera };
    SetSceneUniforms(&view, shadowMatrix, shadows ? 1.0f : 0.0f);

    BeginStage();
    ClearBackground(BLACK);
    rlSetClipPlanes(0.5, 400.0);
    BeginMode3D(stage->camera);
    Matrix lens = rlGetMatrixProjection();      // Like a lens that slides: the perspective stays centered on the aircraft.
    lens.m8 -= stage->shift.x;
    lens.m9 -= stage->shift.y;
    rlSetMatrixProjection(lens);
    SetViewVolume(MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection()));
    SetUniformFloat(lit, "depthBias", 0.0f);
    DrawLitMesh(GetStudioFloorMesh(), MatrixScale(stage->floorScale, 1.0f, stage->floorScale));     // Nobody sees it from below.
    rlDisableBackfaceCulling();
    DrawSky(stage->camera);
    rlEnableBackfaceCulling();
    // The pieces that fade go last, over the ones that stay.
    for (int fading = 0; fading < 2; fading++) {
        // First the inside of the skin, a little deeper, so that it never shows through a thin edge.
        for (int face = 0; face < 2; face++) {
            rlSetCullFace(face == 0 ? RL_CULL_FACE_FRONT : RL_CULL_FACE_BACK);
            SetUniformFloat(lit, "depthBias", face == 0 ? -0.0030f : 0.0f);
            SetUniformFloat(lit, "lined", face == 0 ? 1.0f : 0.0f);
            SetUniformFloat(lit, "panel", face == 0 ? 0.0f : stage->panel);
            for (int i = 0; i < count; i++) {
                const StageItem *item = &items[i];
                if (item->alpha < 0.02f || (item->alpha < 0.99f) != (fading == 1) || item->mesh.vertexCount == 0) continue;
                SetTint(WithAlpha(ShadeColor(WHITE, item->light), fading == 1 ? item->alpha : 1.0f));
                if (face == 0) SetUniformVec3(lit, "lining", (Vector3){ (float)item->lining.r / 255.0f, (float)item->lining.g / 255.0f, (float)item->lining.b / 255.0f });
                DrawLitMesh(item->mesh, item->transform);
            }
        }
    }
    SetUniformFloat(lit, "panel", 0.0f);
    rlDisableDepthMask();
    for (int i = 0; i < count; i++) {
        const StageItem *item = &items[i];
        if (item->alpha < 0.02f || item->glass.vertexCount == 0) continue;
        SetTint(WithAlpha(ShadeColor(WHITE, item->light), item->alpha));
        DrawLitMesh(item->glass, item->transform);
    }
    rlEnableDepthMask();
    SetTint(WHITE);
    EndMode3D();
    EndSceneTarget();
    lit = SHADER_LIT;
}

void RenderShowroom(AircraftId id, float angle, float time, Vector2 center, float zoom) {
    if (!ready) return;
    PrepareStage();
    const AircraftSpec *spec = GetAircraft(id);
    const AircraftModel *model = GetAircraftModel(id);
    float size = fmaxf(spec->wingSpan, spec->length);
    if (IsHelicopter(id)) size = fmaxf(spec->length, model->discRadius * 2.0f) * (id == AIRCRAFT_MI26 ? 0.95f : 1.25f);
    float scale = 12.0f / size;     // Every aircraft fills the stage equally.
    float lowest = fminf(model->wheels[0].y, model->wheels[1].y);

    Flight still = { .id = id, .spec = spec };
    SceneView view = { .flight = &still, .inCockpit = false };
    view.pose = (AircraftPose){ .gear = 1.0f, .rotorAngle = time * 1.2f };
    // Tail-draggers rest nose up.
    float lean = atan2f(model->wheels[0].y - model->wheels[1].y, fabsf(model->wheels[0].z - model->wheels[1].z)) * (model->wheels[0].z > 0.0f ? 1.0f : -1.0f);
    Matrix rest = MatrixMultiply(MatrixTranslate(0.0f, -lowest, 0.0f), MatrixRotateX(lean));
    if (fabsf(lean) > 0.02f) {
        Vector3 a = Vector3Transform(model->wheels[0], rest), b = Vector3Transform(model->wheels[1], rest);
        rest = MatrixMultiply(rest, MatrixTranslate(0.0f, -fminf(a.y, b.y), 0.0f));
    }
    view.pose.transform = MatrixMultiply(MatrixMultiply(rest, MatrixScale(scale, scale, scale)), MatrixRotateY(angle));

    float aspect = (float)GetRenderWidth() / (float)GetRenderHeight();
    zoom *= fminf(aspect / 1.3f, 1.0f);     // A tall window has less room at the sides.
    float distance = 17.5f / zoom;
    view.camera = (Camera3D){ .position = { 0.0f, 4.6f / zoom, distance }, .target = { 0.0f, 1.6f, 0.0f }, .up = { 0, 1, 0 }, .fovy = 42.0f, .projection = CAMERA_PERSPECTIVE };
    // Shift the view so that the aircraft lands on the wanted spot of the screen.
    float tall = 2.0f * distance * tanf(21.0f * DEG2RAD);
    Vector3 shift = { (0.5f - center.x) * tall * aspect, (center.y - 0.5f) * tall, 0.0f };
    view.camera.position = Vector3Add(view.camera.position, shift);
    view.camera.target = Vector3Add(view.camera.target, shift);

    Vector3 savedSun = atmosphere.sunDirection;
    atmosphere.sunDirection = Vector3Normalize(studio.sunDirection);
    bool shadows = lit == SHADER_STAGE || settings[current].shadowSize > 0;
    Matrix shadowMatrix = GetShadowMatrix((Vector3){ 0, 1, 0 }, 16.0f);
    if (shadows) RenderShadowMap(&view, shadowMatrix);
    Atmosphere stage = studio;
    stage.sunDirection = atmosphere.sunDirection;
    atmosphere.sunDirection = savedSun;
    SetAtmosphere(&stage);
    SetSceneUniforms(&view, shadowMatrix, shadows ? 1.0f : 0.0f);

    BeginStage();
    ClearBackground(BLACK);
    rlSetClipPlanes(0.5, 400.0);
    BeginMode3D(view.camera);
    SetViewVolume(MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection()));
    rlDisableBackfaceCulling();
    SetUniformFloat(lit, "depthBias", 0.0f);
    DrawLitMesh(GetStudioFloorMesh(), MatrixIdentity());
    DrawSkin(id, &view.pose);
    DrawSky(view.camera);
    rlEnableBackfaceCulling();
    DrawGlass(id, &view.pose);
    EndMode3D();
    EndSceneTarget();
    lit = SHADER_LIT;
}
