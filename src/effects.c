#include "effects.h"

#include <math.h>
#include <stdlib.h>

#include "rlgl.h"
#include "shaders.h"
#include "terrain.h"

#define MAX_PARTICLES 1600
#define CLOUD_CELL 2700.0f
#define CLOUD_REACH 5
#define MAX_PUFFS 1400
#define SPRITE_SIZE 128

typedef struct Particle {
    Vector3 position, velocity;
    float age, life, startSize, endSize, drag, rise;
    Color color;
    SpriteLook look;
} Particle;

typedef struct Puff { Vector3 position; float size, distance, light; int turn; } Puff;

static Texture2D smokeTexture, glowTexture, whiteTexture;
static Particle particles[MAX_PARTICLES];
static int nextParticle;
static Puff puffs[MAX_PUFFS];
static Rng rng = { 1234U };
static float emitTimer;
static float nearFade = 14.0f;     // Sprites closer than this turn transparent, in meters.

// --- Textures --------------------------------------------------------------

static Texture2D MakeSprite(bool smoke) {
    Image image = GenImageColor(SPRITE_SIZE, SPRITE_SIZE, BLANK);
    for (int y = 0; y < SPRITE_SIZE; y++) {
        for (int x = 0; x < SPRITE_SIZE; x++) {
            float u = ((float)x + 0.5f) / SPRITE_SIZE * 2.0f - 1.0f, v = ((float)y + 0.5f) / SPRITE_SIZE * 2.0f - 1.0f;
            float d = sqrtf(u * u + v * v), alpha, light = 1.0f;
            if (smoke) {
                float lumps = Fbm2(u * 2.6f + 7.0f, v * 2.6f, 4, 501U);
                alpha = SmoothStep(1.0f, 0.15f, d + lumps * 0.55f) * SmoothStep(1.0f, 0.86f, d);
                light = 0.88f + 0.12f * Saturate(-v * 0.8f + lumps + 0.5f);
            } else {
                float core = Saturate(1.0f - d);
                alpha = core * core * core + SmoothStep(0.22f, 0.02f, d);
            }
            unsigned char shade = (unsigned char)(light * 255.0f);
            ImageDrawPixel(&image, x, y, (Color){ shade, shade, shade, (unsigned char)(Saturate(alpha) * 255.0f) });
        }
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
    return texture;
}

void LoadEffects(void) {
    smokeTexture = MakeSprite(true);
    glowTexture = MakeSprite(false);
    Image white = GenImageColor(4, 4, WHITE);
    whiteTexture = LoadTextureFromImage(white);
    UnloadImage(white);
}

void UnloadEffects(void) {
    UnloadTexture(smokeTexture);
    UnloadTexture(glowTexture);
    UnloadTexture(whiteTexture);
}

void ClearEffects(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) particles[i] = (Particle){ 0 };
    emitTimer = 0.0f;
}

// --- Sprites ---------------------------------------------------------------

static void PutCorner(Vector3 p, float u, float v) {
    rlTexCoord2f(u, v);
    rlVertex3f(p.x, p.y, p.z);
}

static void PutSprite(Vector3 center, Vector3 right, Vector3 up, Color color, int turn) {
    static const float corners[4][2] = { { 0, 0 }, { 0, 1 }, { 1, 1 }, { 1, 0 } };
    rlColor4ub(color.r, color.g, color.b, color.a);
    Vector3 p[4] = {
        Vector3Add(Vector3Subtract(center, right), up), Vector3Subtract(Vector3Subtract(center, right), up),
        Vector3Subtract(Vector3Add(center, right), up), Vector3Add(Vector3Add(center, right), up),
    };
    for (int i = 0; i < 4; i++) PutCorner(p[i], corners[(i + turn) & 3][0], corners[(i + turn) & 3][1]);
}

static void GetCameraAxes(Camera3D camera, Vector3 *right, Vector3 *up) {
    Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    *right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));
    *up = Vector3CrossProduct(*right, forward);
}

static void BeginSprites(Texture2D texture, bool selfLit) {
    rlDrawRenderBatchActive();
    SetUniformFloat(SHADER_SPRITE, "selfLit", selfLit ? 1.0f : 0.0f);
    SetUniformFloat(SHADER_SPRITE, "nearFade", nearFade);
    BeginShaderMode(GetGameShader(SHADER_SPRITE));
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlSetTexture(texture.id);
    rlBegin(RL_QUADS);
}

static void EndSprites(void) {
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
    EndShaderMode();
}

void DrawGlow(Camera3D camera, Vector3 position, float size, Color color) {
    Vector3 right, up;
    GetCameraAxes(camera, &right, &up);
    // Seen from far away, lamps keep a minimum size on the screen.
    size = fmaxf(size, Vector3Distance(camera.position, position) * 0.0035f);
    BeginSprites(glowTexture, true);
    PutSprite(position, Vector3Scale(right, size), Vector3Scale(up, size), color, 0);
    EndSprites();
}

void DrawBeam(Camera3D camera, Vector3 base, float height, float width, Color color) {
    Vector3 toCamera = Vector3Subtract(camera.position, base);
    Vector3 side = Vector3Scale(Vector3Normalize((Vector3){ -toCamera.z, 0.0f, toCamera.x }), width);
    Color clear = color;
    clear.a = 0;
    BeginSprites(whiteTexture, true);
    for (int i = 0; i < 2; i++) {       // Bright center line, transparent sides and top.
        Vector3 edge = i == 0 ? Vector3Add(base, side) : Vector3Subtract(base, side);
        Vector3 top = { base.x, base.y + height, base.z }, edgeTop = { edge.x, base.y + height, edge.z };
        rlColor4ub(clear.r, clear.g, clear.b, 0); PutCorner(edge, 0, 0);
        rlColor4ub(clear.r, clear.g, clear.b, 0); PutCorner(edgeTop, 0, 1);
        rlColor4ub(clear.r, clear.g, clear.b, 0); PutCorner(top, 1, 1);
        rlColor4ub(color.r, color.g, color.b, color.a); PutCorner(base, 1, 0);
    }
    EndSprites();
}

void DrawSpinDisc(const AircraftPose *pose, AircraftId id, float strength) {
    const AircraftModel *model = GetAircraftModel(id);
    if (model->discRadius <= 0.0f || strength <= 0.01f) return;
    bool rotor = IsHelicopter(id);
    Color inner = { 40, 42, 48, (unsigned char)(strength * (rotor ? 34.0f : 60.0f)) }, edge = { 200, 196, 180, (unsigned char)(strength * (rotor ? 60.0f : 90.0f)) };
    BeginSprites(whiteTexture, false);
    const int segments = 40;
    for (int i = 0; i < segments; i++) {
        float a = (float)i / (float)segments * 2.0f * PI, b = (float)(i + 1) / (float)segments * 2.0f * PI;
        for (int band = 0; band < 2; band++) {
            float r0 = model->discRadius * (band == 0 ? 0.12f : 0.94f), r1 = model->discRadius * (band == 0 ? 0.94f : 1.0f);
            Vector3 p[4];
            for (int k = 0; k < 4; k++) {
                float angle = (k == 0 || k == 3) ? a : b, r = k < 2 ? r0 : r1;
                Vector3 local = rotor ? (Vector3){ cosf(angle) * r, 0, sinf(angle) * r } : (Vector3){ cosf(angle) * r, sinf(angle) * r, 0 };
                p[k] = Vector3Transform(Vector3Add(model->discCenter, local), pose->transform);
            }
            Color color = band == 0 ? inner : edge;
            rlColor4ub(color.r, color.g, color.b, color.a);
            for (int k = 0; k < 4; k++) PutCorner(p[k], 0.5f, 0.5f);
        }
    }
    EndSprites();
}

// --- Clouds ----------------------------------------------------------------

float GetCloudBase(MapId map, TimeOfDay timeOfDay) {
    float base = map == MAP_ALPS ? 1900.0f : map == MAP_VALLEY ? 1500.0f : 1250.0f;
    if (timeOfDay == TIME_STORM) base -= 350.0f;
    return base;
}

static int ComparePuffs(const void *a, const void *b) {
    float da = ((const Puff *)a)->distance, db = ((const Puff *)b)->distance;
    return da < db ? 1 : (da > db ? -1 : 0);
}

void DrawClouds(const World *world, Camera3D camera, float cover, int puffLimit) {
    if (cover <= 0.0f || puffLimit <= 0) return;
    float driftX = world->time * (6.0f + world->weather.wind.x), driftZ = world->time * world->weather.wind.z;
    float base = GetCloudBase(world->map, world->timeOfDay);
    int cx = (int)floorf((camera.position.x - driftX) / CLOUD_CELL), cz = (int)floorf((camera.position.z - driftZ) / CLOUD_CELL);
    int count = 0, perCloud = puffLimit >= 800 ? 15 : 9;
    if (puffLimit > MAX_PUFFS) puffLimit = MAX_PUFFS;
    for (int ring = 0; ring <= CLOUD_REACH; ring++) {
        for (int j = -ring; j <= ring; j++) {
            for (int i = -ring; i <= ring; i++) {
                if (abs(i) != ring && abs(j) != ring) continue;
                int x = cx + i, z = cz + j;
                if (Hash01(x, z, 400U) > cover) continue;
                float scale = 0.6f + 0.9f * Hash01(x, z, 401U);
                Vector3 center = { ((float)x + 0.2f + 0.6f * Hash01(x, z, 402U)) * CLOUD_CELL + driftX, base + 500.0f * Hash01(x, z, 403U),
                                   ((float)z + 0.2f + 0.6f * Hash01(x, z, 404U)) * CLOUD_CELL + driftZ };
                if (!IsInView(center, 900.0f * scale)) continue;
                for (int p = 0; p < perCloud && count < puffLimit; p++) {
                    int id = x * 7919 + z * 104729 + p;
                    float a = Hash01(id, 1, 405U) * 2.0f * PI, r = sqrtf(Hash01(id, 2, 405U));
                    float height = Hash01(id, 3, 405U) * (1.0f - 0.65f * r);
                    Puff *puff = &puffs[count++];
                    puff->position = (Vector3){ center.x + cosf(a) * r * 560.0f * scale, center.y + height * 260.0f * scale, center.z + sinf(a) * r * 330.0f * scale };
                    puff->size = (150.0f + 130.0f * Hash01(id, 4, 405U)) * scale * (1.1f - 0.35f * r);
                    puff->light = 0.70f + 0.30f * height;
                    puff->turn = (int)(Hash01(id, 5, 405U) * 4.0f);
                    puff->distance = Vector3DistanceSqr(camera.position, puff->position);
                }
            }
        }
    }
    qsort(puffs, (size_t)count, sizeof(Puff), ComparePuffs);
    Vector3 right, up;
    GetCameraAxes(camera, &right, &up);
    float gray = world->timeOfDay == TIME_STORM ? 0.62f : 1.0f;
    BeginSprites(smokeTexture, false);
    for (int i = 0; i < count; i++) {
        const Puff *puff = &puffs[i];
        unsigned char shade = (unsigned char)(255.0f * puff->light * gray);
        float fade = SmoothStep(80.0f, 420.0f, sqrtf(puff->distance)) * SmoothStep(CLOUD_CELL * 4.9f, CLOUD_CELL * 3.8f, sqrtf(puff->distance));
        Color color = { shade, shade, shade, (unsigned char)(205.0f * fade) };
        if (color.a > 2) PutSprite(puff->position, Vector3Scale(right, puff->size), Vector3Scale(up, puff->size * 0.82f), color, puff->turn);
    }
    EndSprites();
}

// --- Particles -------------------------------------------------------------

static void AddParticle(Particle particle) {
    particles[nextParticle] = particle;
    nextParticle = (nextParticle + 1) % MAX_PARTICLES;
}

static Vector3 RandomVector(float size) { return (Vector3){ RngRange(&rng, -size, size), RngRange(&rng, -size, size), RngRange(&rng, -size, size) }; }

void AddExplosion(Vector3 position, Vector3 velocity, bool onWater) {
    Vector3 carried = Vector3Scale(velocity, 0.12f);
    if (onWater) {
        for (int i = 0; i < 90; i++) {
            float a = RngFloat(&rng) * 2.0f * PI, out = RngRange(&rng, 1.0f, 11.0f);
            AddParticle((Particle){ .position = position, .velocity = { cosf(a) * out + carried.x, RngRange(&rng, 6.0f, 27.0f), sinf(a) * out + carried.z }, .life = RngRange(&rng, 1.6f, 3.4f),
                                    .startSize = 1.0f, .endSize = RngRange(&rng, 4.0f, 9.0f), .drag = 0.5f, .rise = -9.0f, .color = { 236, 244, 248, 170 } });
        }
        return;
    }
    for (int i = 0; i < 46; i++) {
        AddParticle((Particle){ .position = Vector3Add(position, RandomVector(2.0f)), .velocity = Vector3Add(carried, Vector3Add(RandomVector(13.0f), (Vector3){ 0, 9, 0 })), .life = RngRange(&rng, 0.6f, 1.5f),
                                .startSize = 2.0f, .endSize = RngRange(&rng, 6.0f, 12.0f), .drag = 1.6f, .rise = 4.0f, .color = i % 2 == 0 ? (Color){ 255, 150, 60, 220 } : (Color){ 255, 214, 120, 220 }, .look = SPRITE_GLOW });
    }
    for (int i = 0; i < 70; i++) {
        unsigned char shade = (unsigned char)RngRange(&rng, 40.0f, 92.0f);
        AddParticle((Particle){ .position = Vector3Add(position, RandomVector(3.0f)), .velocity = Vector3Add(carried, Vector3Add(RandomVector(8.0f), (Vector3){ 0, 7, 0 })), .life = RngRange(&rng, 3.0f, 8.0f),
                                .startSize = 3.0f, .endSize = RngRange(&rng, 14.0f, 26.0f), .drag = 0.9f, .rise = 3.5f, .color = { shade, shade, shade, 190 } });
    }
}

void AddWaterDrop(Vector3 position, Vector3 velocity) {
    for (int i = 0; i < 110; i++) {
        float late = RngFloat(&rng);
        Vector3 start = Vector3Add(position, Vector3Scale(velocity, -0.5f * late));
        AddParticle((Particle){ .position = Vector3Add(start, (Vector3){ RngRange(&rng, -1.5f, 1.5f), -3.0f, RngRange(&rng, -1.5f, 1.5f) }),
                                .velocity = Vector3Add(Vector3Scale(velocity, 0.75f), Vector3Add(RandomVector(3.0f), (Vector3){ 0, -6.0f, 0 })), .life = RngRange(&rng, 2.0f, 4.0f),
                                .startSize = 1.0f, .endSize = RngRange(&rng, 5.0f, 11.0f), .drag = 0.7f, .rise = -11.0f, .color = { 214, 232, 244, 150 } });
    }
}

void AddRingBurst(Vector3 center, Vector3 normal, float radius) {
    Vector3 side = Vector3Normalize(Vector3CrossProduct(normal, fabsf(normal.y) > 0.9f ? (Vector3){ 1, 0, 0 } : (Vector3){ 0, 1, 0 }));
    Vector3 up = Vector3CrossProduct(side, normal);
    for (int i = 0; i < 60; i++) {
        float a = (float)i / 60.0f * 2.0f * PI;
        Vector3 out = Vector3Add(Vector3Scale(side, cosf(a)), Vector3Scale(up, sinf(a)));
        AddParticle((Particle){ .position = Vector3Add(center, Vector3Scale(out, radius)), .velocity = Vector3Scale(out, RngRange(&rng, 6.0f, 22.0f)), .life = RngRange(&rng, 0.5f, 1.1f),
                                .startSize = radius * 0.07f, .endSize = radius * 0.015f, .drag = 1.5f, .color = { 255, 206, 96, 255 }, .look = SPRITE_GLOW });
    }
}

static void EmitFromAircraft(const World *world, const Flight *flight, const AircraftPose *pose) {
    const AircraftModel *model = GetAircraftModel(flight->id);
    const AircraftSpec *spec = flight->spec;
    float height = flight->heightAboveGround;
    // Condensation trails high up, wingtip vapor in hard turns.
    bool trail = spec->engine == ENGINE_JET && flight->altitude > 1800.0f && flight->power > 0.3f;
    for (int i = 0; trail && i < model->exhaustCount; i++) {
        AddParticle((Particle){ .position = Vector3Transform(model->exhausts[i], pose->transform), .velocity = Vector3Scale(flight->velocity, 0.02f), .life = 9.0f,
                                .startSize = 0.7f, .endSize = 6.0f, .drag = 1.0f, .color = { 250, 250, 255, 120 } });
    }
    if (flight->gLoad > (spec->maxG > 5.0f ? 4.5f : 3.0f) && flight->airspeed > 60.0f) {
        for (int i = 0; i < 2; i++) {
            AddParticle((Particle){ .position = Vector3Transform(model->lights[i], pose->transform), .life = 0.9f, .startSize = 0.25f, .endSize = 1.1f, .drag = 1.0f, .color = { 250, 250, 255, 120 } });
        }
    }
    // A failed engine smokes.
    if (flight->engineFailed) {
        Vector3 nose = Vector3Add(flight->position, Vector3Scale(GetForward(flight), spec->length * 0.3f));
        AddParticle((Particle){ .position = nose, .velocity = Vector3Scale(flight->velocity, 0.5f), .life = 2.6f, .startSize = 0.5f, .endSize = 4.5f, .drag = 1.2f, .rise = 1.0f, .color = { 70, 70, 74, 150 } });
    }
    bool water = flight->ground.surface == SURFACE_WATER;
    // Rotor wash lifts dust, snow or spray in a widening circle.
    if (spec->engine == ENGINE_ROTOR && height < 16.0f && flight->power > 0.25f) {
        bool paved = flight->ground.surface == SURFACE_DECK || flight->ground.surface == SURFACE_RUNWAY;
        Color color = water ? (Color){ 226, 238, 244, 130 } : world->map == MAP_ALPS ? (Color){ 240, 244, 250, 120 } : (Color){ 176, 150, 118, 110 };
        for (int i = 0; i < 2 && !paved; i++) {
            float a = RngFloat(&rng) * 2.0f * PI, r = GetAircraftModel(flight->id)->discRadius * 0.8f;
            AddParticle((Particle){ .position = { flight->position.x + cosf(a) * r, flight->ground.height + 0.4f, flight->position.z + sinf(a) * r }, .velocity = { cosf(a) * 14.0f, 1.0f, sinf(a) * 14.0f },
                                    .life = 1.7f, .startSize = 0.8f, .endSize = 4.5f, .drag = 1.3f, .color = color });
        }
    }
    // Tires smoke at touchdown and while braking hard.
    if (flight->onGround && spec->engine != ENGINE_ROTOR && flight->brakesOn && GetGroundSpeed(flight) > 14.0f) {
        for (int i = 1; i < 3; i++) {
            AddParticle((Particle){ .position = Vector3Transform(model->wheels[i], pose->transform), .velocity = { 0, 0.6f, 0 }, .life = 1.1f, .startSize = 0.3f, .endSize = 2.0f, .drag = 1.0f, .color = { 210, 208, 204, 90 } });
        }
    }
    // Low and fast over the sea.
    if (water && height < 14.0f && flight->airspeed > 45.0f && spec->engine != ENGINE_ROTOR) {
        AddParticle((Particle){ .position = { flight->position.x + RngRange(&rng, -3.0f, 3.0f), flight->ground.height + 0.3f, flight->position.z + RngRange(&rng, -3.0f, 3.0f) }, .velocity = { 0, 3.0f, 0 },
                                .life = 1.4f, .startSize = 0.6f, .endSize = 4.0f, .drag = 0.8f, .rise = -3.0f, .color = { 236, 244, 248, 110 } });
    }
}

// What happens on the ground: signal smoke next to people in trouble, and fires.
static void EmitFromObject(const WorldObject *object, Vector3 aircraft) {
    float chance = RngFloat(&rng);
    if (object->type == OBJECT_CLIMBER || object->type == OBJECT_RAFT) {
        if (chance > 0.35f || object->over) return;
        bool raft = object->type == OBJECT_RAFT;
        AddParticle((Particle){ .position = ObjectToWorld(object, raft ? (Vector3){ 1.9f, 0.7f, 1.2f } : (Vector3){ -2.6f, 0.3f, 1.4f }), .velocity = { RngRange(&rng, -0.3f, 0.3f), 3.0f, RngRange(&rng, -0.3f, 0.3f) },
                                .life = 6.0f, .startSize = 0.4f, .endSize = 4.5f, .drag = 0.3f, .color = { 255, 120, 60, 170 } });
    }
    if (object->type != OBJECT_FIRE || Vector3Distance(object->position, aircraft) > 6000.0f) return;
    float a = RngFloat(&rng) * 2.0f * PI, r = sqrtf(RngFloat(&rng)) * 22.0f;
    Vector3 place = { object->position.x + cosf(a) * r, object->position.y + 1.0f, object->position.z + sinf(a) * r };
    if (object->over) {     // Steam.
        if (chance < 0.12f) AddParticle((Particle){ .position = place, .velocity = { 0, 4.0f, 0 }, .life = 6.0f, .startSize = 2.0f, .endSize = 11.0f, .drag = 0.3f, .color = { 232, 234, 238, 110 } });
        return;
    }
    if (chance < 0.75f) {
        AddParticle((Particle){ .position = place, .velocity = { RngRange(&rng, -1.0f, 1.0f), RngRange(&rng, 5.0f, 9.0f), RngRange(&rng, -1.0f, 1.0f) }, .life = RngRange(&rng, 0.7f, 1.5f),
                                .startSize = RngRange(&rng, 16.0f, 28.0f), .endSize = 5.0f, .drag = 0.4f, .rise = 3.0f, .color = chance < 0.3f ? (Color){ 255, 206, 110, 230 } : (Color){ 255, 128, 40, 220 }, .look = SPRITE_GLOW });
    }
    if (chance > 0.82f) {
        unsigned char shade = (unsigned char)RngRange(&rng, 46.0f, 84.0f);
        AddParticle((Particle){ .position = Vector3Add(place, (Vector3){ 0, 6.0f, 0 }), .velocity = { 0, RngRange(&rng, 8.0f, 13.0f), 0 }, .life = RngRange(&rng, 7.0f, 11.0f),
                                .startSize = 9.0f, .endSize = RngRange(&rng, 34.0f, 55.0f), .drag = 0.10f, .color = { shade, shade, shade, 205 } });
    }
}

void UpdateEffects(const World *world, const Flight *flight, const AircraftPose *pose, float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &particles[i];
        if (p->life <= 0.0f) continue;
        p->age += dt;
        if (p->age >= p->life) { p->life = 0.0f; continue; }
        p->velocity = Vector3Scale(p->velocity, expf(-p->drag * dt));
        p->velocity.y += p->rise * dt;
        p->velocity.x += world->weather.wind.x * 0.25f * dt;
        p->velocity.z += world->weather.wind.z * 0.25f * dt;
        p->position = Vector3Add(p->position, Vector3Scale(p->velocity, dt));
    }
    emitTimer += dt;
    if (emitTimer > 0.2f) emitTimer = 0.2f;
    while (emitTimer > 1.0f / 40.0f) {
        emitTimer -= 1.0f / 40.0f;
        if (flight != NULL && flight->crash == CRASH_NONE) EmitFromAircraft(world, flight, pose);
        Vector3 near = flight != NULL ? flight->position : Vector3Zero();
        for (int i = 0; i < world->objectCount; i++) EmitFromObject(&world->objects[i], near);
    }
}

void DrawParticles(Camera3D camera) {
    Vector3 right, up;
    GetCameraAxes(camera, &right, &up);
    for (int look = 0; look < 2; look++) {
        BeginSprites(look == SPRITE_SMOKE ? smokeTexture : glowTexture, look == SPRITE_GLOW);
        for (int i = 0; i < MAX_PARTICLES; i++) {
            const Particle *p = &particles[(nextParticle + i) % MAX_PARTICLES];
            if (p->life <= 0.0f || (int)p->look != look) continue;
            float t = p->age / p->life, size = Lerp(p->startSize, p->endSize, sqrtf(t));
            if (!IsInView(p->position, size)) continue;
            PutSprite(p->position, Vector3Scale(right, size), Vector3Scale(up, size), WithAlpha(p->color, Saturate(t * 12.0f) * (1.0f - t)), i & 3);
        }
        EndSprites();
    }
}

void DrawPrecipitation(const World *world, Camera3D camera, Vector3 velocity, int count) {
    bool snow = world->timeOfDay == TIME_SNOWFALL;
    if (!snow && world->timeOfDay != TIME_STORM) return;
    const float box = snow ? 46.0f : 38.0f;
    Vector3 wind = world->weather.wind;
    Vector3 fall = { wind.x, snow ? -2.2f : -13.0f, wind.z };
    Vector3 streak = Vector3Scale(Vector3Subtract(fall, velocity), snow ? 0.010f : 0.020f);
    streak = Vector3ClampValue(streak, 0.10f, 2.4f);
    Vector3 view = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    Vector3 side = Vector3Scale(Vector3Normalize(Vector3CrossProduct(streak, view)), snow ? 0.075f : 0.016f);
    nearFade = 3.0f;
    BeginSprites(snow ? glowTexture : whiteTexture, false);
    for (int i = 0; i < count; i++) {
        Vector3 p = { Hash01(i, 1, 601U) * box + fall.x * world->time, Hash01(i, 2, 601U) * box + fall.y * world->time, Hash01(i, 3, 601U) * box + fall.z * world->time };
        if (snow) p.x += sinf(world->time * 1.3f + (float)i) * 0.7f;
        // Wrap every drop into a box that travels with the camera.
        p.x = camera.position.x + (p.x - camera.position.x) - floorf((p.x - camera.position.x) / box + 0.5f) * box;
        p.y = camera.position.y + (p.y - camera.position.y) - floorf((p.y - camera.position.y) / box + 0.5f) * box;
        p.z = camera.position.z + (p.z - camera.position.z) - floorf((p.z - camera.position.z) / box + 0.5f) * box;
        Color color = snow ? (Color){ 255, 255, 255, 230 } : (Color){ 215, 228, 240, 120 };
        PutSprite(p, side, Vector3Scale(streak, 0.5f), color, 0);
    }
    EndSprites();
    nearFade = 14.0f;
}
