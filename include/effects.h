// Clouds, smoke, trails, fire, rain and snow: everything drawn with soft sprites.
#ifndef EFFECTS_H
#define EFFECTS_H

#include "aircraft_models.h"

typedef enum SpriteLook { SPRITE_SMOKE, SPRITE_GLOW } SpriteLook;

void LoadEffects(void);
void UnloadEffects(void);
void ClearEffects(void);

// Advances the particles and adds new ones from what the aircraft is doing.
void UpdateEffects(const World *world, const Flight *flight, const AircraftPose *pose, float dt);
void AddExplosion(Vector3 position, Vector3 velocity, bool onWater);
void AddWaterDrop(Vector3 position, Vector3 velocity);
void AddRingBurst(Vector3 center, Vector3 normal, float radius);

// All of these must run between BeginMode3D() and EndMode3D().
void DrawClouds(const World *world, Camera3D camera, float cover, int puffLimit);
void DrawParticles(Camera3D camera);
void DrawPrecipitation(const World *world, Camera3D camera, Vector3 velocity, int count);
void DrawGlow(Camera3D camera, Vector3 position, float size, Color color);
void DrawBeam(Camera3D camera, Vector3 base, float height, float width, Color color);
void DrawSpinDisc(const AircraftPose *pose, AircraftId id, float strength);
float GetCloudBase(MapId map, TimeOfDay timeOfDay);

#endif
