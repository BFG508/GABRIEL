// The trees, cactuses and boulders. They grow around the camera in square groves,
// beside the game: simple ones as far as the eye can see, and detailed ones close by.
#ifndef TREES_H
#define TREES_H

#include "world.h"

void PlantTrees(const World *world);        // Starts again with the ground of a new world.
void ForgetTrees(void);                     // Before the ground of the world changes.
void UnloadTrees(void);
// Orders what is missing around a point. Call it in each frame. True when nothing is missing.
// `range` is where the trees end, and `near` where the detailed ones do.
bool GrowTrees(Vector3 center, float range, float near);
// `fading` is the material for the groves that are changing between the two kinds, or NULL to change at once.
void DrawTrees(Vector3 center, float range, float near, Material material, const Material *fading);

#endif
