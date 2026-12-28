#include "fastmesh.h"

#include <stddef.h>

#include "raymath.h"
#include "rlgl.h"

static const FastMesh *lastDrawn;

static void DescribePoints(const FastMesh *mesh) {
    // The names of OpenGL for signed bytes, bytes, short integers and floats.
    static const int types[] = { [PART_BYTES] = 0x1401, [PART_SIGNED_BYTES] = 0x1400, [PART_SHORTS] = 0x1402, [PART_FLOATS] = 0x1406 };
    rlEnableVertexBuffer(mesh->points);
    for (int i = 0; i < mesh->layout->partCount; i++) {
        const PointPart *part = &mesh->layout->parts[i];
        rlSetVertexAttribute((unsigned int)part->slot, part->count, types[part->type], part->type != PART_FLOATS, mesh->layout->stride, part->offset);
        rlEnableVertexAttribute((unsigned int)part->slot);
    }
    if (mesh->indices != 0) rlEnableVertexBufferElement(mesh->indices);
}

FastMesh LoadFastMesh(const void *points, int pointCount, const PointLayout *layout, unsigned int indices, int indexCount) {
    FastMesh mesh = { .indices = indices, .count = indices != 0 ? indexCount : pointCount, .layout = layout };
    if (pointCount <= 0) return (FastMesh){ 0 };
    mesh.array = rlLoadVertexArray();       // 0 with an old driver, which gets the description again for each drawing.
    rlEnableVertexArray(mesh.array);
    mesh.points = rlLoadVertexBuffer(points, pointCount * layout->stride, false);
    DescribePoints(&mesh);
    rlDisableVertexArray();
    rlDisableVertexBuffer();
    rlDisableVertexBufferElement();
    return mesh;
}

void UnloadFastMesh(FastMesh *mesh) {
    if (mesh->array != 0) rlUnloadVertexArray(mesh->array);
    if (mesh->points != 0) rlUnloadVertexBuffer(mesh->points);
    *mesh = (FastMesh){ 0 };
}

unsigned int LoadIndexBuffer(const unsigned short *indices, int count) {
    rlDisableVertexArray();
    unsigned int buffer = rlLoadVertexBufferElement(indices, count * (int)sizeof(unsigned short), false);
    rlDisableVertexBufferElement();
    return buffer;
}

void UnloadIndexBuffer(unsigned int buffer) { if (buffer != 0) rlUnloadVertexBuffer(buffer); }

void BeginFastMeshes(Material material) {
    rlDrawRenderBatchActive();
    const int *locations = material.shader.locs;
    rlEnableShader(material.shader.id);
    if (locations[SHADER_LOC_MATRIX_MVP] != -1) rlSetUniformMatrix(locations[SHADER_LOC_MATRIX_MVP], MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection()));
    if (locations[SHADER_LOC_MATRIX_MODEL] != -1) rlSetUniformMatrix(locations[SHADER_LOC_MATRIX_MODEL], MatrixIdentity());
    for (int i = 0; i <= MATERIAL_MAP_ROUGHNESS; i++) {
        if (material.maps[i].texture.id == 0 || locations[SHADER_LOC_MAP_DIFFUSE + i] == -1) continue;
        rlActiveTextureSlot(i);
        rlEnableTexture(material.maps[i].texture.id);
        rlSetUniform(locations[SHADER_LOC_MAP_DIFFUSE + i], &i, RL_SHADER_UNIFORM_INT, 1);
    }
    rlActiveTextureSlot(0);
    lastDrawn = NULL;
}

void DrawFastMesh(const FastMesh *mesh) {
    if (mesh->count == 0) return;
    if (!rlEnableVertexArray(mesh->array)) DescribePoints(mesh);
    if (mesh->indices != 0) rlDrawVertexArrayElements(0, mesh->count, NULL);
    else rlDrawVertexArray(0, mesh->count);
    lastDrawn = mesh;
}

void EndFastMeshes(void) {
    rlDisableVertexArray();
    if (lastDrawn != NULL && lastDrawn->array == 0) {      // The next mesh may not fill these inputs.
        for (int i = 0; i < lastDrawn->layout->partCount; i++) rlDisableVertexAttribute((unsigned int)lastDrawn->layout->parts[i].slot);
    }
    lastDrawn = NULL;
    rlDisableVertexBuffer();
    rlDisableVertexBufferElement();
    for (int i = MATERIAL_MAP_ROUGHNESS; i >= 0; i--) {
        rlActiveTextureSlot(i);
        rlDisableTexture();
    }
    rlDisableShader();
}
