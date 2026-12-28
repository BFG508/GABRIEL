// Meshes for what is drawn hundreds of times in each frame: the ground and the
// trees. Their points are packed, and one material serves them all, so the
// processor and the memory do much less work than with DrawMesh() of raylib.
#ifndef FASTMESH_H
#define FASTMESH_H

#include "raylib.h"

typedef enum PartType { PART_BYTES, PART_SIGNED_BYTES, PART_SHORTS, PART_FLOATS } PartType;

// One value of a point, and the input of the shader that receives it.
typedef struct PointPart { int slot, count; PartType type; int offset; } PointPart;
typedef struct PointLayout { int stride, partCount; PointPart parts[5]; } PointLayout;

typedef struct FastMesh {
    unsigned int array, points, indices;
    int count;                  // Points to draw, or indices when it has them.
    const PointLayout *layout;
} FastMesh;

// `indices` is a buffer from LoadIndexBuffer(), or 0. Several meshes can share it.
FastMesh LoadFastMesh(const void *points, int pointCount, const PointLayout *layout, unsigned int indices, int indexCount);
void UnloadFastMesh(FastMesh *mesh);        // The indices stay.
unsigned int LoadIndexBuffer(const unsigned short *indices, int count);
void UnloadIndexBuffer(unsigned int buffer);

// Everything between these two uses the same material, in world coordinates.
void BeginFastMeshes(Material material);
void DrawFastMesh(const FastMesh *mesh);
void EndFastMeshes(void);

#endif
