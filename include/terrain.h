// Draws the ground and the water of a World.
#ifndef TERRAIN_H
#define TERRAIN_H

#include "world.h"

// Works out the whole ground without drawing, so it can run beside the game. Free the previous one first.
void PlanTerrain(const World *world, Vector3 sunDirection);
// Hands a small part to the graphics card. Call it until it returns true.
bool UploadTerrain(void);
void FreeTerrain(void);
// `detail` scales the distances at which the ground gets simpler. Nothing beyond `visibility` can be seen.
void DrawTerrain(const World *world, Material material, Vector3 camera, float detail, float visibility);
// The level of detail at a distance, and how much of its shape has already turned into the next one, from 0 to 1.
float GetGroundDetail(float distance, float detail, int *level);
void DrawWater(const World *world, Material material, Vector3 camera);
Texture2D GetWaterDepthTexture(void);

// The view volume, shared by everything that skips what is off screen.
void SetViewVolume(Matrix viewProjection);
bool IsInView(Vector3 center, float radius);

#endif
