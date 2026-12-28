// Everything built on the ground: runways, ships, buildings and the mission
// markers.
#ifndef SCENERY_H
#define SCENERY_H

#include "mission.h"

typedef void (*DrawMeshFunction)(Mesh mesh, Matrix transform);

void LoadScenery(void);
void UnloadScenery(void);
// Builds the runways of a world.
void PrepareScenery(const World *world);

typedef enum SceneryLayer { LAYER_SOLID, LAYER_MARKINGS, LAYER_PAVEMENT } SceneryLayer;
void DrawObjects(const World *world, SceneryLayer layer, Vector3 camera, float range, DrawMeshFunction draw);

// Where another aircraft flies. The renderer draws it with a model of the game.
Matrix GetTrafficTransform(const WorldObject *airplane);

Mesh GetRingMesh(void);         // Radius 1, facing +Z.
Mesh GetDomeMesh(void);         // Radius 1, flat side down.
Mesh GetStudioFloorMesh(void);

#endif
