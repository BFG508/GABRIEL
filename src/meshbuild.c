#include "meshbuild.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "canvas.h"

void ResetBuilder(MeshBuilder *builder) {
    builder->count = 0;
    builder->transform = MatrixIdentity();
    builder->paint = (Paint){ .color = WHITE, .gloss = 0.2f };
    builder->openEnds = false;
    builder->slices = 0;
    builder->kind = SHAPE_OTHER;
    builder->shape = builder->shapeCount = 0;
}

void FreeBuilder(MeshBuilder *builder) {
    free(builder->positions);
    free(builder->normals);
    free(builder->surface);
    free(builder->colors);
    free(builder->kinds);
    free(builder->shapes);
    *builder = (MeshBuilder){ 0 };
}

static bool Reserve(MeshBuilder *builder, int extra) {
    int needed = builder->count + extra;
    if (needed <= builder->capacity) return true;
    int capacity = builder->capacity > 0 ? builder->capacity : 1024;
    while (capacity < needed) capacity *= 2;
    size_t size = (size_t)capacity;
    float *positions = (float *)realloc(builder->positions, size * 3 * sizeof(float));
    if (positions != NULL) builder->positions = positions;
    float *normals = (float *)realloc(builder->normals, size * 3 * sizeof(float));
    if (normals != NULL) builder->normals = normals;
    float *surface = (float *)realloc(builder->surface, size * 2 * sizeof(float));
    if (surface != NULL) builder->surface = surface;
    unsigned char *colors = (unsigned char *)realloc(builder->colors, size * 4);
    if (colors != NULL) builder->colors = colors;
    unsigned char *kinds = (unsigned char *)realloc(builder->kinds, size / 3 + 1);
    if (kinds != NULL) builder->kinds = kinds;
    unsigned short *shapes = (unsigned short *)realloc(builder->shapes, (size / 3 + 1) * sizeof(unsigned short));
    if (shapes != NULL) builder->shapes = shapes;
    if (positions == NULL || normals == NULL || surface == NULL || colors == NULL || kinds == NULL || shapes == NULL) return false;
    builder->capacity = capacity;
    return true;
}

static void *CopyForMesh(const void *source, size_t size) {
    void *copy = MemAlloc((unsigned int)size);      // raylib frees it in UnloadMesh().
    if (copy != NULL) memcpy(copy, source, size);
    return copy;
}

static Mesh CopyMesh(const MeshBuilder *builder) {
    Mesh mesh = { 0 };
    if (builder->count > 0) {
        size_t count = (size_t)builder->count;
        mesh.vertexCount = builder->count;
        mesh.triangleCount = builder->count / 3;
        mesh.vertices = (float *)CopyForMesh(builder->positions, count * 3 * sizeof(float));
        mesh.normals = (float *)CopyForMesh(builder->normals, count * 3 * sizeof(float));
        mesh.texcoords = (float *)CopyForMesh(builder->surface, count * 2 * sizeof(float));
        mesh.colors = (unsigned char *)CopyForMesh(builder->colors, count * 4);
    }
    return mesh;
}

Mesh TakeMesh(MeshBuilder *builder) {
    Mesh mesh = CopyMesh(builder);
    ResetBuilder(builder);
    return mesh;
}

void FreeMeshCopy(Mesh *mesh) {
    MemFree(mesh->vertices);
    MemFree(mesh->normals);
    MemFree(mesh->texcoords);
    MemFree(mesh->colors);
    mesh->vertices = mesh->normals = mesh->texcoords = NULL;
    mesh->colors = NULL;
}

void SendMesh(Mesh *mesh) {
    if (mesh->vertexCount <= 0) return;
    UploadMesh(mesh, false);
    FreeMeshCopy(mesh);
}

void AppendMesh(MeshBuilder *builder, Mesh mesh, Vector3 place, ShapeKind kind) {
    if (mesh.vertexCount <= 0 || !Reserve(builder, mesh.vertexCount)) return;
    size_t count = (size_t)mesh.vertexCount;
    int at = builder->count;
    for (int i = 0; i < mesh.vertexCount; i++) {
        builder->positions[(at + i) * 3] = mesh.vertices[i * 3] + place.x;
        builder->positions[(at + i) * 3 + 1] = mesh.vertices[i * 3 + 1] + place.y;
        builder->positions[(at + i) * 3 + 2] = mesh.vertices[i * 3 + 2] + place.z;
    }
    memcpy(&builder->normals[at * 3], mesh.normals, count * 3 * sizeof(float));
    memcpy(&builder->surface[at * 2], mesh.texcoords, count * 2 * sizeof(float));
    memcpy(&builder->colors[at * 4], mesh.colors, count * 4);
    memset(&builder->kinds[at / 3], (int)kind, count / 3);
    memset(&builder->shapes[at / 3], 0, count / 3 * sizeof(unsigned short));
    builder->count += mesh.vertexCount;
}

Mesh UploadBuilder(MeshBuilder *builder) {
    Mesh mesh = TakeMesh(builder);
    SendMesh(&mesh);
    return mesh;
}

static void CopyVertices(MeshBuilder *to, int at, const MeshBuilder *from, int first, int count) {
    size_t size = (size_t)count;
    memmove(&to->positions[at * 3], &from->positions[first * 3], size * 3 * sizeof(float));
    memmove(&to->normals[at * 3], &from->normals[first * 3], size * 3 * sizeof(float));
    memmove(&to->surface[at * 2], &from->surface[first * 2], size * 2 * sizeof(float));
    memmove(&to->colors[at * 4], &from->colors[first * 4], size * 4);
    memmove(&to->kinds[at / 3], &from->kinds[first / 3], size / 3);     // Always whole triangles.
    memmove(&to->shapes[at / 3], &from->shapes[first / 3], size / 3 * sizeof(unsigned short));
}

void CopyTriangle(MeshBuilder *to, const MeshBuilder *from, int triangle) {
    if (!Reserve(to, 3)) return;
    CopyVertices(to, to->count, from, triangle * 3, 3);
    to->count += 3;
}

Mesh TakeGlass(MeshBuilder *builder) {
    MeshBuilder panes = { 0 };
    int kept = 0;
    for (int i = 0; i + 2 < builder->count; i += 3) {
        if (builder->colors[i * 4 + 3] < 255 && Reserve(&panes, 3)) {
            CopyVertices(&panes, panes.count, builder, i, 3);
            panes.count += 3;
        } else {
            CopyVertices(builder, kept, builder, i, 3);
            kept += 3;
        }
    }
    builder->count = kept;
    Mesh mesh = CopyMesh(&panes);
    FreeBuilder(&panes);
    return mesh;
}

void SetPaint(MeshBuilder *builder, Color color, float gloss) { builder->paint = (Paint){ color, gloss, 0.0f }; }
void SetGlow(MeshBuilder *builder, Color color, float glow) { builder->paint = (Paint){ color, 0.0f, glow }; }

static Vector3 TransformNormal(Vector3 n, Matrix m) {
    Vector3 result = { m.m0 * n.x + m.m4 * n.y + m.m8 * n.z, m.m1 * n.x + m.m5 * n.y + m.m9 * n.z,
                       m.m2 * n.x + m.m6 * n.y + m.m10 * n.z };
    return Vector3Normalize(result);
}

static void PushVertex(MeshBuilder *builder, Vector3 position, Vector3 normal) {
    int i = builder->count++;
    memcpy(&builder->positions[i * 3], &position, sizeof(Vector3));
    memcpy(&builder->normals[i * 3], &normal, sizeof(Vector3));
    builder->surface[i * 2] = builder->paint.gloss;
    builder->surface[i * 2 + 1] = builder->paint.glow;
    memcpy(&builder->colors[i * 4], &builder->paint.color, 4);
}

// The normals say which side is outside, so callers never worry about winding.
void AddTriangle(MeshBuilder *builder, Vector3 a, Vector3 b, Vector3 c, Vector3 na, Vector3 nb, Vector3 nc) {
    if (builder->paint.color.a == 0 || !Reserve(builder, 3)) return;
    a = Vector3Transform(a, builder->transform);
    b = Vector3Transform(b, builder->transform);
    c = Vector3Transform(c, builder->transform);
    na = TransformNormal(na, builder->transform);
    nb = TransformNormal(nb, builder->transform);
    nc = TransformNormal(nc, builder->transform);
    Vector3 face = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
    if (Vector3LengthSqr(face) < 1.0e-12f) return;
    builder->kinds[builder->count / 3] = builder->kind;
    builder->shapes[builder->count / 3] = builder->shape;
    PushVertex(builder, a, na);
    if (Vector3DotProduct(face, Vector3Add(na, Vector3Add(nb, nc))) >= 0.0f) {
        PushVertex(builder, b, nb);
        PushVertex(builder, c, nc);
    } else {
        PushVertex(builder, c, nc);
        PushVertex(builder, b, nb);
    }
}

void AddQuad(MeshBuilder *builder, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 outward) {
    Vector3 normal = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(c, a), Vector3Subtract(d, b)));
    if (Vector3DotProduct(normal, outward) < 0.0f) normal = Vector3Negate(normal);
    AddTriangle(builder, a, b, c, normal, normal, normal);
    AddTriangle(builder, a, c, d, normal, normal, normal);
}

// The triangles between these two belong together, and a rule of the hangar never parts them.
static bool OpenShape(MeshBuilder *builder) {
    if (builder->shape != 0) return false;
    builder->shape = builder->shapeCount = (unsigned short)(builder->shapeCount < 65535 ? builder->shapeCount + 1 : 1);
    return true;
}

static void CloseShape(MeshBuilder *builder, bool opened) { if (opened) builder->shape = 0; }

void AddTurnedBox(MeshBuilder *builder, Vector3 center, Vector3 size, float yaw) {
    bool opened = OpenShape(builder);
    static const Vector3 normals[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    Matrix turn = MatrixRotateY(yaw * DEG2RAD);
    Vector3 half = Vector3Scale(size, 0.5f);
    for (int i = 0; i < 6; i++) {
        Vector3 n = normals[i];
        Vector3 u = { n.y, n.z, n.x }, v = Vector3CrossProduct(n, u);
        Vector3 corners[4];
        for (int k = 0; k < 4; k++) {
            float su = (k == 1 || k == 2) ? 1.0f : -1.0f, sv = k >= 2 ? 1.0f : -1.0f;
            Vector3 p = Vector3Add(n, Vector3Add(Vector3Scale(u, su), Vector3Scale(v, sv)));
            corners[k] = Vector3Add(center, Vector3Transform(Vector3Multiply(p, half), turn));
        }
        AddQuad(builder, corners[0], corners[1], corners[2], corners[3], Vector3Transform(n, turn));
    }
    CloseShape(builder, opened);
}

void AddBox(MeshBuilder *builder, Vector3 center, Vector3 size) { AddTurnedBox(builder, center, size, 0.0f); }

static void GetPerpendicular(Vector3 axis, Vector3 *u, Vector3 *v) {
    Vector3 helper = fabsf(axis.y) < 0.9f ? (Vector3){ 0, 1, 0 } : (Vector3){ 1, 0, 0 };
    *u = Vector3Normalize(Vector3CrossProduct(helper, axis));
    *v = Vector3CrossProduct(axis, *u);
}

static Vector3 AroundAxis(Vector3 u, Vector3 v, float angle) {
    return Vector3Add(Vector3Scale(u, cosf(angle)), Vector3Scale(v, sinf(angle)));
}

void AddDisc(MeshBuilder *builder, Vector3 center, Vector3 normal, float radius, int segments) {
    bool opened = OpenShape(builder);
    Vector3 u, v;
    normal = Vector3Normalize(normal);
    GetPerpendicular(normal, &u, &v);
    for (int i = 0; i < segments; i++) {
        float a0 = (float)i / (float)segments * 2.0f * PI, a1 = (float)(i + 1) / (float)segments * 2.0f * PI;
        AddTriangle(builder, center, Vector3Add(center, Vector3Scale(AroundAxis(u, v, a0), radius)),
                    Vector3Add(center, Vector3Scale(AroundAxis(u, v, a1), radius)), normal, normal, normal);
    }
    CloseShape(builder, opened);
}

void AddTube(MeshBuilder *builder, Vector3 from, Vector3 to, float radiusFrom, float radiusTo, int segments, bool caps) {
    bool opened = OpenShape(builder);
    Vector3 axis = Vector3Normalize(Vector3Subtract(to, from));
    float length = Vector3Distance(from, to);
    Vector3 u, v;
    GetPerpendicular(axis, &u, &v);
    Vector3 lean = Vector3Scale(axis, (radiusFrom - radiusTo) / fmaxf(length, 0.0001f));
    for (int i = 0; i < segments; i++) {
        Vector3 d0 = AroundAxis(u, v, (float)i / (float)segments * 2.0f * PI);
        Vector3 d1 = AroundAxis(u, v, (float)(i + 1) / (float)segments * 2.0f * PI);
        Vector3 n0 = Vector3Normalize(Vector3Add(d0, lean)), n1 = Vector3Normalize(Vector3Add(d1, lean));
        Vector3 a = Vector3Add(from, Vector3Scale(d0, radiusFrom)), b = Vector3Add(from, Vector3Scale(d1, radiusFrom));
        Vector3 c = Vector3Add(to, Vector3Scale(d1, radiusTo)), d = Vector3Add(to, Vector3Scale(d0, radiusTo));
        AddTriangle(builder, a, b, c, n0, n1, n1);
        AddTriangle(builder, a, c, d, n0, n1, n0);
    }
    if (caps) {
        if (radiusFrom > 0.001f) AddDisc(builder, from, Vector3Negate(axis), radiusFrom, segments);
        if (radiusTo > 0.001f) AddDisc(builder, to, axis, radiusTo, segments);
    }
    CloseShape(builder, opened);
}

void AddDuct(MeshBuilder *builder, Vector3 from, Vector3 to, float radiusFrom, float radiusTo, int segments) {
    bool opened = OpenShape(builder);
    Vector3 axis = Vector3Normalize(Vector3Subtract(to, from)), u, v;
    GetPerpendicular(axis, &u, &v);
    for (int i = 0; i < segments; i++) {
        Vector3 d0 = AroundAxis(u, v, (float)i / (float)segments * 2.0f * PI), d1 = AroundAxis(u, v, (float)(i + 1) / (float)segments * 2.0f * PI);
        Vector3 n0 = Vector3Negate(d0), n1 = Vector3Negate(d1);
        Vector3 a = Vector3Add(from, Vector3Scale(d0, radiusFrom)), b = Vector3Add(from, Vector3Scale(d1, radiusFrom));
        Vector3 c = Vector3Add(to, Vector3Scale(d1, radiusTo)), d = Vector3Add(to, Vector3Scale(d0, radiusTo));
        AddTriangle(builder, a, b, c, n0, n1, n1);
        AddTriangle(builder, a, c, d, n0, n1, n0);
    }
    CloseShape(builder, opened);
}

void AddEllipsoid(MeshBuilder *builder, Vector3 center, Vector3 radii, int rings, int segments) {
    bool opened = OpenShape(builder);
    for (int j = 0; j < rings; j++) {
        float t0 = (float)j / (float)rings * PI, t1 = (float)(j + 1) / (float)rings * PI;
        for (int i = 0; i < segments; i++) {
            float p0 = (float)i / (float)segments * 2.0f * PI, p1 = (float)(i + 1) / (float)segments * 2.0f * PI;
            Vector3 unit[4] = {
                { sinf(t0) * cosf(p0), cosf(t0), sinf(t0) * sinf(p0) }, { sinf(t0) * cosf(p1), cosf(t0), sinf(t0) * sinf(p1) },
                { sinf(t1) * cosf(p1), cosf(t1), sinf(t1) * sinf(p1) }, { sinf(t1) * cosf(p0), cosf(t1), sinf(t1) * sinf(p0) },
            };
            Vector3 p[4], n[4];
            for (int k = 0; k < 4; k++) {
                p[k] = Vector3Add(center, Vector3Multiply(unit[k], radii));
                n[k] = Vector3Normalize((Vector3){ unit[k].x / radii.x, unit[k].y / radii.y, unit[k].z / radii.z });
            }
            AddTriangle(builder, p[0], p[1], p[2], n[0], n[1], n[2]);
            AddTriangle(builder, p[0], p[2], p[3], n[0], n[2], n[3]);
        }
    }
    CloseShape(builder, opened);
}

void AddRing(MeshBuilder *builder, Vector3 center, Vector3 axis, float radius, float thickness, int segments, int sides) {
    bool opened = OpenShape(builder);
    Vector3 u, v;
    axis = Vector3Normalize(axis);
    GetPerpendicular(axis, &u, &v);
    for (int i = 0; i < segments; i++) {
        Vector3 out[2] = { AroundAxis(u, v, (float)i / (float)segments * 2.0f * PI), AroundAxis(u, v, (float)(i + 1) / (float)segments * 2.0f * PI) };
        for (int j = 0; j < sides; j++) {
            Vector3 p[4], n[4];
            for (int k = 0; k < 4; k++) {
                Vector3 outward = out[(k == 1 || k == 2) ? 1 : 0];
                float angle = (float)(j + (k >= 2 ? 1 : 0)) / (float)sides * 2.0f * PI;
                n[k] = Vector3Add(Vector3Scale(outward, cosf(angle)), Vector3Scale(axis, sinf(angle)));
                p[k] = Vector3Add(center, Vector3Add(Vector3Scale(outward, radius), Vector3Scale(n[k], thickness)));
            }
            AddTriangle(builder, p[0], p[1], p[2], n[0], n[1], n[2]);
            AddTriangle(builder, p[0], p[2], p[3], n[0], n[2], n[3]);
        }
    }
    CloseShape(builder, opened);
}

// --- Kinds -----------------------------------------------------------------

// Everything on a hull has its number. Returns the kind that was in use before.
static unsigned char MarkHull(MeshBuilder *builder, const Section *sections, int count) {
    unsigned char before = builder->kind;
    ShapeLog *log = builder->log;
    if (log == NULL || before != SHAPE_OTHER) return before;
    int index = 0;
    while (index < log->hullCount && log->hulls[index].sections != sections) index++;
    if (index >= MAX_LOG_HULLS) return before;
    if (index == log->hullCount) {
        log->hulls[index].sections = sections;
        log->hulls[index].count = count;
        log->hullCount++;
    }
    builder->kind = (unsigned char)(SHAPE_HULL + index);
    return before;
}

static unsigned char MarkWing(MeshBuilder *builder) {
    unsigned char before = builder->kind;
    if (before == SHAPE_OTHER) builder->kind = SHAPE_WING;
    return before;
}

// The vertex between two others of the same triangle, in every value.
static void MixVertices(MeshBuilder *builder, int to, const float *a, const float *b, float t) {
    float value[12];
    for (int i = 0; i < 12; i++) value[i] = Lerp(a[i], b[i], t);
    memcpy(&builder->positions[to * 3], value, 3 * sizeof(float));
    memcpy(&builder->normals[to * 3], &value[3], 3 * sizeof(float));
    memcpy(&builder->surface[to * 2], &value[6], 2 * sizeof(float));
    for (int i = 0; i < 4; i++) builder->colors[to * 4 + i] = (unsigned char)ClampF(value[8 + i] + 0.5f, 0.0f, 255.0f);
}

void CutHulls(MeshBuilder *builder, float z) {
    int triangles = builder->count / 3;
    for (int t = 0; t < triangles; t++) {
        if (builder->kinds[t] < SHAPE_HULL) continue;
        float corner[3][12], side[3];
        int below = 0;
        for (int k = 0; k < 3; k++) {
            int v = t * 3 + k;
            memcpy(corner[k], &builder->positions[v * 3], 3 * sizeof(float));
            memcpy(&corner[k][3], &builder->normals[v * 3], 3 * sizeof(float));
            memcpy(&corner[k][6], &builder->surface[v * 2], 2 * sizeof(float));
            for (int i = 0; i < 4; i++) corner[k][8 + i] = (float)builder->colors[v * 4 + i];
            side[k] = corner[k][2] - z;
            if (side[k] < 0.0f) below++;
        }
        if (below == 0 || below == 3 || !Reserve(builder, 6)) continue;
        // One corner stands alone. Its triangle stays in place, and the other two go to the end.
        int lone = 0;
        while ((side[lone] < 0.0f) != (below == 1)) lone++;
        const float *a = corner[lone], *b = corner[(lone + 1) % 3], *c = corner[(lone + 2) % 3];
        float ab = side[lone] / (side[lone] - side[(lone + 1) % 3]), ac = side[lone] / (side[lone] - side[(lone + 2) % 3]);
        int at = builder->count;
        MixVertices(builder, at, a, b, ab);
        MixVertices(builder, at + 1, b, b, 0.0f);
        MixVertices(builder, at + 2, c, c, 0.0f);
        MixVertices(builder, at + 3, a, b, ab);
        MixVertices(builder, at + 4, c, c, 0.0f);
        MixVertices(builder, at + 5, a, c, ac);
        MixVertices(builder, t * 3, a, a, 0.0f);
        MixVertices(builder, t * 3 + 1, a, b, ab);
        MixVertices(builder, t * 3 + 2, a, c, ac);
        builder->kinds[at / 3] = builder->kinds[at / 3 + 1] = builder->kinds[t];
        builder->shapes[at / 3] = builder->shapes[at / 3 + 1] = builder->shapes[t];
        builder->count += 6;
    }
}

// --- Paint -----------------------------------------------------------------

typedef struct Corner { Vector3 point, normal; float angle; } Corner;

static bool SamePaint(Paint a, Paint b) {
    return memcmp(&a.color, &b.color, sizeof(Color)) == 0 && fabsf(a.gloss - b.gloss) < 0.001f && fabsf(a.glow - b.glow) < 0.001f;
}

static Corner MixCorners(Corner a, Corner b, float t) {
    return (Corner){ Vector3Lerp(a.point, b.point, t), Vector3Normalize(Vector3Lerp(a.normal, b.normal, t)), Lerp(a.angle, b.angle, t) };
}

// Where the paint of `from` ends on the way to `to`.
static Corner FindPaintEdge(Corner from, Corner to, Paint start, PaintFunction paint) {
    float low = 0.0f, high = 1.0f;
    for (int i = 0; i < 8; i++) {
        float middle = (low + high) * 0.5f;
        Corner corner = MixCorners(from, to, middle);
        if (SamePaint(paint(corner.point, corner.angle), start)) low = middle;
        else high = middle;
    }
    return MixCorners(from, to, (low + high) * 0.5f);
}

static void AddCorners(MeshBuilder *builder, Corner a, Corner b, Corner c, Paint paint) {
    builder->paint = paint;
    AddTriangle(builder, a.point, b.point, c.point, a.normal, b.normal, c.normal);
}

// Whether some point between two corners has a paint that neither of them has.
static bool HidesPaint(PaintFunction paint, Corner from, Corner to, Paint a, Paint b) {
    for (int i = 1; i <= 3; i++) {
        Corner corner = MixCorners(from, to, (float)i * 0.25f);
        Paint own = paint(corner.point, corner.angle);
        if (!SamePaint(own, a) && !SamePaint(own, b)) return true;
    }
    return false;
}

// Cuts the triangle along the border between two paints.
static void AddPaintedTriangle(MeshBuilder *builder, Corner a, Corner b, Corner c, PaintFunction paint, int depth) {
    Paint pa = paint(a.point, a.angle), pb = paint(b.point, b.angle), pc = paint(c.point, c.angle);
    bool ab = SamePaint(pa, pb), bc = SamePaint(pb, pc), ca = SamePaint(pc, pa);
    // Three paints, or a stripe that passes between two corners: look closer.
    bool split = !ab && !bc && !ca;
    if (depth > 0 && !split) split = HidesPaint(paint, a, b, pa, pb) || HidesPaint(paint, b, c, pb, pc) || HidesPaint(paint, c, a, pc, pa);
    if (split && depth <= 0) { AddCorners(builder, a, b, c, pa); return; }
    if (ab && bc && !split) { AddCorners(builder, a, b, c, pa); return; }
    if (split) {
        Corner d = MixCorners(a, b, 0.5f), e = MixCorners(b, c, 0.5f), f = MixCorners(c, a, 0.5f);
        AddPaintedTriangle(builder, a, d, f, paint, depth - 1);
        AddPaintedTriangle(builder, d, b, e, paint, depth - 1);
        AddPaintedTriangle(builder, f, e, c, paint, depth - 1);
        AddPaintedTriangle(builder, d, e, f, paint, depth - 1);
        return;
    }
    Corner lone = ab ? c : (bc ? a : b), first = ab ? a : (bc ? b : c), second = ab ? b : (bc ? c : a);
    Paint own = ab ? pc : (bc ? pa : pb), rest = ab ? pa : (bc ? pb : pc);
    Corner x = FindPaintEdge(lone, first, own, paint), y = FindPaintEdge(lone, second, own, paint);
    AddCorners(builder, lone, x, y, own);
    AddCorners(builder, x, first, second, rest);
    AddCorners(builder, x, second, y, rest);
}

static void AddPatchOfSkin(MeshBuilder *builder, const Corner corners[4], PaintFunction paint) {
    if (paint != NULL) {
        AddPaintedTriangle(builder, corners[0], corners[1], corners[2], paint, 3);
        AddPaintedTriangle(builder, corners[0], corners[2], corners[3], paint, 3);
    } else {
        AddCorners(builder, corners[0], corners[1], corners[2], builder->paint);
        AddCorners(builder, corners[0], corners[2], corners[3], builder->paint);
    }
}

// --- Fuselages -------------------------------------------------------------

#define MAX_SEGMENTS 64
#define SECTION_VALUES 6

static Vector3 SectionPoint(const Section *s, float angle) {
    float c = cosf(angle), n = sinf(angle);
    float e = 2.0f / s->power;
    float x = powf(fabsf(c), e) * (c < 0.0f ? -1.0f : 1.0f) * s->width;
    float y = powf(fabsf(n), e) * (n < 0.0f ? -s->down : s->up);
    return (Vector3){ x, s->y + y, s->z };
}

// The slope at a section that keeps the curve smooth and never lets it overshoot.
static float GetSlope(float before, float after, float lengthBefore, float lengthAfter) {
    if (before * after <= 0.0f) return 0.0f;
    float a = 2.0f * lengthAfter + lengthBefore, b = lengthAfter + 2.0f * lengthBefore;
    return (a + b) / (a / before + b / after);
}

static Section GetSectionAt(const Section *sections, int count, float z) {
    int j = 0;
    while (j < count - 2 && z >= sections[j + 1].z) j++;
    float v[4][SECTION_VALUES], result[SECTION_VALUES];
    for (int k = 0; k < 4; k++) {
        int index = j - 1 + k;
        if (index < 0) index = 0;
        if (index > count - 1) index = count - 1;
        memcpy(v[k], &sections[index], sizeof(v[k]));
    }
    float length = v[2][0] - v[1][0], t = Saturate((z - v[1][0]) / length), t2 = t * t, t3 = t2 * t;
    result[0] = z;
    for (int i = 1; i < SECTION_VALUES; i++) {
        float slope = (v[2][i] - v[1][i]) / length, start = slope, end = slope;
        if (j > 0) start = GetSlope((v[1][i] - v[0][i]) / (v[1][0] - v[0][0]), slope, v[1][0] - v[0][0], length);
        if (j < count - 2) end = GetSlope(slope, (v[3][i] - v[2][i]) / (v[3][0] - v[2][0]), length, v[3][0] - v[2][0]);
        result[i] = (2.0f * t3 - 3.0f * t2 + 1.0f) * v[1][i] + (t3 - 2.0f * t2 + t) * length * start + (3.0f * t2 - 2.0f * t3) * v[2][i] + (t3 - t2) * length * end;
    }
    Section section;
    memcpy(&section, result, sizeof(section));
    return section;
}

Vector3 GetHullPoint(const Section *sections, int count, float z, float angle) {
    Section section = GetSectionAt(sections, count, z);
    return SectionPoint(&section, angle);
}

Vector3 GetHullSide(const Section *sections, int count, float z, float y, float side) {
    Section section = GetSectionAt(sections, count, z);
    float height = y > section.y ? section.up : section.down;
    float t = Saturate(fabsf(y - section.y) / fmaxf(height, 0.0001f));
    return (Vector3){ side * section.width * powf(1.0f - powf(t, section.power), 1.0f / section.power), y, z };
}

static Vector3 GetHullNormal(const Section *sections, int count, float z, float angle) {
    float reach = (sections[count - 1].z - sections[0].z) * 0.0008f;
    float low = fmaxf(z - reach, sections[0].z), high = fminf(z + reach, sections[count - 1].z);
    Vector3 along = Vector3Subtract(GetHullPoint(sections, count, high, angle), GetHullPoint(sections, count, low, angle));
    Vector3 around = Vector3Subtract(GetHullPoint(sections, count, z, angle + 0.06f), GetHullPoint(sections, count, z, angle - 0.06f));
    Vector3 normal = Vector3Normalize(Vector3CrossProduct(around, along)), outward = { cosf(angle), sinf(angle), 0.0f };
    if (Vector3LengthSqr(normal) < 0.5f) return outward;
    return Vector3DotProduct(normal, outward) < 0.0f ? Vector3Negate(normal) : normal;
}

static void FillRow(Corner *row, const Section *sections, int count, float z, int segments) {
    for (int i = 0; i <= segments; i++) {
        float angle = (float)i / (float)segments * 2.0f * PI;
        row[i] = (Corner){ GetHullPoint(sections, count, z, angle), GetHullNormal(sections, count, z, angle), angle };
    }
}

void AddLoft(MeshBuilder *builder, const Section *sections, int count, int segments, PaintFunction paint) {
    unsigned char kind = MarkHull(builder, sections, count);
    static Corner rows[2][MAX_SEGMENTS + 1];
    Paint original = builder->paint;
    if (segments > MAX_SEGMENTS) segments = MAX_SEGMENTS;
    // Painted hulls need thinner slices, so that no stripe or window is missed.
    float slice = (sections[count - 1].z - sections[0].z) / (paint != NULL ? (builder->slices > 0 ? (float)builder->slices : 80.0f) : 22.0f);
    int current = 0;
    FillRow(rows[0], sections, count, sections[0].z, segments);
    for (int j = 0; j < count - 1; j++) {
        int steps = (int)ceilf((sections[j + 1].z - sections[j].z) / slice);
        for (int step = 1; step <= steps; step++) {
            const Corner *from = rows[current];
            Corner *to = rows[1 - current];
            FillRow(to, sections, count, Lerp(sections[j].z, sections[j + 1].z, (float)step / (float)steps), segments);
            for (int i = 0; i < segments; i++) AddPatchOfSkin(builder, (Corner[4]){ from[i], from[i + 1], to[i + 1], to[i] }, paint);
            current = 1 - current;
        }
    }
    for (int end = 0; end < 2 && !builder->openEnds; end++) {
        const Section *s = &sections[end == 0 ? 0 : count - 1];
        if (s->width < 0.02f) continue;
        Vector3 normal = { 0.0f, 0.0f, end == 0 ? -1.0f : 1.0f }, center = { 0.0f, s->y, s->z };
        if (paint != NULL) builder->paint = paint(center, PI * 0.5f);
        for (int i = 0; i < segments; i++) {
            AddTriangle(builder, center, SectionPoint(s, (float)i / (float)segments * 2.0f * PI),
                        SectionPoint(s, (float)(i + 1) / (float)segments * 2.0f * PI), normal, normal, normal);
        }
    }
    builder->paint = original;
    builder->kind = kind;
}

// --- Wings -----------------------------------------------------------------

// The chord at a point of the span, relative to a wing with a square tip.
static float GetRounding(const Wing *wing, float span) {
    float u = wing->round > 0.0f ? (span - (1.0f - wing->round)) / wing->round : 0.0f;
    return u > 0.0f ? sqrtf(fmaxf(1.0f - 0.975f * u * u, 0.0f)) : 1.0f;
}

Vector3 GetWingPoint(const Wing *wing, float span, float chord) {
    Vector3 lead = Vector3Lerp(wing->root, wing->tip, span);
    lead.z += Lerp(wing->rootChord, wing->tipChord, span) * (wing->pin + (chord - wing->pin) * GetRounding(wing, span));
    return lead;
}

Wing MirrorWing(Wing wing) {
    wing.root.x = -wing.root.x;
    wing.tip.x = -wing.tip.x;
    wing.up.x = -wing.up.x;
    return wing;
}

static float ThicknessAt(float x) {
    return 5.0f * (0.2969f * sqrtf(x) - 0.1260f * x - 0.3516f * x * x + 0.2843f * x * x * x - 0.1036f * x * x * x * x);
}

static Vector3 AirfoilPoint(const Wing *wing, float span, float x, float side) {
    float chord = Lerp(wing->rootChord, wing->tipChord, span) * GetRounding(wing, span);
    return Vector3Add(GetWingPoint(wing, span, x), Vector3Scale(wing->up, side * ThicknessAt(x) * wing->thickness * chord));
}

static Vector3 AirfoilNormal(const Wing *wing, float x, float side) {
    if (x <= 0.0f) return Vector3Normalize(Vector3Add((Vector3){ 0, 0, -1 }, Vector3Scale(wing->up, side * 0.4f)));
    Vector3 spanwise = Vector3Subtract(wing->tip, wing->root);
    Vector3 along = Vector3Subtract(AirfoilPoint(wing, 0.0f, fminf(x + 0.01f, 1.0f), side), AirfoilPoint(wing, 0.0f, fmaxf(x - 0.01f, 0.0f), side));
    Vector3 normal = Vector3Normalize(Vector3CrossProduct(spanwise, along));
    return Vector3DotProduct(normal, wing->up) * side < 0.0f ? Vector3Negate(normal) : normal;
}

void AddPaintedWing(MeshBuilder *builder, const Wing *wing, float cut, int steps, PaintFunction paint) {
    unsigned char kind = MarkWing(builder);
    if (builder->log != NULL && builder->log->wingCount < MAX_LOG_WINGS) builder->log->wings[builder->log->wingCount++] = *wing;
    enum { STATIONS = 8, ROUND_STEPS = 7 };
    static const float stations[STATIONS] = { 0.0f, 0.015f, 0.06f, 0.15f, 0.30f, 0.50f, 0.75f, 1.0f };
    Paint original = builder->paint;
    float spans[72];
    int count = 0;
    if (steps > 64) steps = 64;
    for (int i = 0; i <= steps; i++) spans[count++] = (1.0f - wing->round) * (float)i / (float)steps;
    // Closer together near the end, where the outline turns.
    for (int i = 1; wing->round > 0.0f && i <= ROUND_STEPS; i++) spans[count++] = 1.0f - wing->round * (1.0f - sinf((float)i / (float)ROUND_STEPS * PI * 0.5f));
    Vector3 spanwise = Vector3Normalize(Vector3Subtract(wing->tip, wing->root));
    int parts = paint != NULL && steps > 30 ? 3 : 1;        // Narrow stripes need smaller patches, also along the chord.
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side, angle = s * PI * 0.5f;
        for (int j = 0; j < count - 1; j++) {
            for (int i = 0; i < (STATIONS - 1) * parts; i++) {
                float t0 = (float)(i % parts) / (float)parts, t1 = t0 + 1.0f / (float)parts;
                float x0 = Lerp(stations[i / parts], stations[i / parts + 1], t0) * cut, x1 = Lerp(stations[i / parts], stations[i / parts + 1], t1) * cut;
                Vector3 n0 = AirfoilNormal(wing, x0, s), n1 = AirfoilNormal(wing, x1, s);
                AddPatchOfSkin(builder, (Corner[4]){ { AirfoilPoint(wing, spans[j], x0, s), n0, angle }, { AirfoilPoint(wing, spans[j + 1], x0, s), n0, angle },
                                                     { AirfoilPoint(wing, spans[j + 1], x1, s), n1, angle }, { AirfoilPoint(wing, spans[j], x1, s), n1, angle } }, paint);
            }
        }
    }
    if (paint != NULL) builder->paint = paint(GetWingPoint(wing, 1.0f, 0.4f), PI * 0.5f);
    for (int i = 0; i < STATIONS - 1; i++) {      // Closed tip.
        float x0 = stations[i] * cut, x1 = stations[i + 1] * cut;
        AddQuad(builder, AirfoilPoint(wing, 1.0f, x0, 1.0f), AirfoilPoint(wing, 1.0f, x1, 1.0f),
                AirfoilPoint(wing, 1.0f, x1, -1.0f), AirfoilPoint(wing, 1.0f, x0, -1.0f), spanwise);
    }
    for (int j = 0; j < count - 1 && cut < 0.999f; j++) {
        AddQuad(builder, AirfoilPoint(wing, spans[j], cut, 1.0f), AirfoilPoint(wing, spans[j + 1], cut, 1.0f),
                AirfoilPoint(wing, spans[j + 1], cut, -1.0f), AirfoilPoint(wing, spans[j], cut, -1.0f), (Vector3){ 0, 0, 1 });
    }
    builder->paint = original;
    builder->kind = kind;
}

void AddWing(MeshBuilder *builder, const Wing *wing, float cut) { AddPaintedWing(builder, wing, cut, 1, NULL); }

void AddFlap(MeshBuilder *builder, const Wing *wing, float from, float to, float cut, PaintFunction paint, Vector3 *pivot, Vector3 *axis) {
    // A hairline gap shows where the surface moves. It does not grow with a very wide wing.
    float start = cut + 0.012f * fminf(1.0f, 3.0f / Lerp(wing->rootChord, wing->tipChord, (from + to) * 0.5f));
    Vector3 hingeFrom = GetWingPoint(wing, from, start), hingeTo = GetWingPoint(wing, to, start);
    *pivot = hingeFrom;
    *axis = Vector3Normalize(Vector3Subtract(hingeTo, hingeFrom));
    if (axis->x < 0.0f) *axis = Vector3Negate(*axis);       // Positive angles always mean the same.
    int steps = wing->round > 0.0f || paint != NULL ? 8 : 1;
    // The paint sees the points of the aircraft, and the mesh gets them from its hinge.
    Paint original = builder->paint;
    Matrix saved = builder->transform;
    builder->transform = MatrixMultiply(MatrixTranslate(-pivot->x, -pivot->y, -pivot->z), saved);
    Vector3 spanwise = Vector3Subtract(hingeTo, hingeFrom);
    for (int i = 0; i < steps; i++) {
        float t[2] = { Lerp(from, to, sinf((float)i / (float)steps * PI * 0.5f)), Lerp(from, to, sinf((float)(i + 1) / (float)steps * PI * 0.5f)) };
        Vector3 p[4][2];
        for (int side = 0; side < 2; side++) {
            float s = side == 0 ? 1.0f : -1.0f;
            p[0][side] = AirfoilPoint(wing, t[0], start, s);
            p[1][side] = AirfoilPoint(wing, t[1], start, s);
            p[2][side] = AirfoilPoint(wing, t[1], 1.0f, s);
            p[3][side] = AirfoilPoint(wing, t[0], 1.0f, s);
            Vector3 normal = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(p[2][side], p[0][side]), Vector3Subtract(p[3][side], p[1][side])));
            if (Vector3DotProduct(normal, wing->up) * s < 0.0f) normal = Vector3Negate(normal);
            Corner corners[4];
            for (int k = 0; k < 4; k++) corners[k] = (Corner){ p[k][side], normal, s * PI * 0.5f };
            AddPatchOfSkin(builder, corners, paint);
        }
        AddQuad(builder, p[0][0], p[1][0], p[1][1], p[0][1], (Vector3){ 0, 0, -1 });
        if (i == steps - 1) AddQuad(builder, p[1][0], p[2][0], p[2][1], p[1][1], spanwise);
        if (i == 0) AddQuad(builder, p[0][0], p[3][0], p[3][1], p[0][1], Vector3Negate(spanwise));
    }
    builder->transform = saved;
    builder->paint = original;
}

// --- Lines and letters on the skin -----------------------------------------

#define SEAM_STEPS 12
#define STROKE_STEPS 3

// Lies a little above the skin, so that both never fight for the same pixels.
static float GetLift(float width) { return 0.002f + width * 0.16f; }

static void AddStrip(MeshBuilder *builder, Vector3 a, Vector3 b, Vector3 normalA, Vector3 normalB, Vector3 across, float width) {
    float lift = GetLift(width);
    a = Vector3Add(a, Vector3Scale(normalA, lift));
    b = Vector3Add(b, Vector3Scale(normalB, lift));
    Vector3 half = Vector3Scale(Vector3Normalize(across), width * 0.5f);
    AddTriangle(builder, Vector3Subtract(a, half), Vector3Add(a, half), Vector3Add(b, half), normalA, normalA, normalB);
    AddTriangle(builder, Vector3Subtract(a, half), Vector3Add(b, half), Vector3Subtract(b, half), normalA, normalB, normalB);
}

void AddHullSeam(MeshBuilder *builder, const Section *sections, int count, float zFrom, float angleFrom, float zTo, float angleTo, float width) {
    unsigned char kind = MarkHull(builder, sections, count);
    int steps = SEAM_STEPS, turn = (int)ceilf(fabsf(angleTo - angleFrom) / (2.0f * PI) * 80.0f);     // Fine enough to follow the skin.
    if (fabsf(angleTo - angleFrom) > 0.01f) steps = turn;
    for (int i = 0; i < steps; i++) {
        float t0 = (float)i / (float)steps, t1 = (float)(i + 1) / (float)steps;
        float z0 = Lerp(zFrom, zTo, t0), z1 = Lerp(zFrom, zTo, t1), a0 = Lerp(angleFrom, angleTo, t0), a1 = Lerp(angleFrom, angleTo, t1);
        Vector3 a = GetHullPoint(sections, count, z0, a0), b = GetHullPoint(sections, count, z1, a1);
        Vector3 na = GetHullNormal(sections, count, z0, a0), nb = GetHullNormal(sections, count, z1, a1);
        AddStrip(builder, a, b, na, nb, Vector3CrossProduct(Vector3Subtract(b, a), Vector3Add(na, nb)), width);
    }
    builder->kind = kind;
}

void AddWingSeam(MeshBuilder *builder, const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo, float width) {
    unsigned char kind = MarkWing(builder);
    int steps = fabsf(chordTo - chordFrom) > 0.01f ? SEAM_STEPS / 2 : 1;
    for (int i = 0; i < steps; i++) {
        float t0 = (float)i / (float)steps, t1 = (float)(i + 1) / (float)steps;
        float x0 = Lerp(chordFrom, chordTo, t0), x1 = Lerp(chordFrom, chordTo, t1);
        Vector3 a = AirfoilPoint(wing, Lerp(spanFrom, spanTo, t0), x0, side), b = AirfoilPoint(wing, Lerp(spanFrom, spanTo, t1), x1, side);
        AddStrip(builder, a, b, AirfoilNormal(wing, x0, side), AirfoilNormal(wing, x1, side), Vector3CrossProduct(Vector3Subtract(b, a), wing->up), width);
    }
    builder->kind = kind;
}

Vector3 GetHullSkin(const Section *sections, int count, float z, float angle, Vector3 *normal) {
    *normal = GetHullNormal(sections, count, z, angle);
    return GetHullPoint(sections, count, z, angle);
}

Vector3 GetWingSkin(const Wing *wing, float side, float span, float chord, Vector3 *normal) {
    *normal = AirfoilNormal(wing, chord, side);
    return AirfoilPoint(wing, span, chord, side);
}

static void AddRivet(MeshBuilder *builder, Vector3 at, Vector3 normal, float size) {
    Vector3 right = Vector3Normalize(Vector3Perpendicular(normal)), up = Vector3CrossProduct(normal, right);
    at = Vector3Add(at, Vector3Scale(normal, GetLift(size)));
    right = Vector3Scale(right, size * 0.5f);
    up = Vector3Scale(up, size * 0.5f);
    AddQuad(builder, Vector3Add(at, right), Vector3Add(at, up), Vector3Subtract(at, right), Vector3Subtract(at, up), normal);
}

void AddHullRivets(MeshBuilder *builder, const Section *sections, int count, float zFrom, float angleFrom, float zTo, float angleTo, int number, float size) {
    unsigned char kind = MarkHull(builder, sections, count);
    for (int i = 0; i < number; i++) {
        float t = number > 1 ? (float)i / (float)(number - 1) : 0.5f;
        Vector3 normal, at = GetHullSkin(sections, count, Lerp(zFrom, zTo, t), Lerp(angleFrom, angleTo, t), &normal);
        AddRivet(builder, at, normal, size);
    }
    builder->kind = kind;
}

void AddWingRivets(MeshBuilder *builder, const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo, int number, float size) {
    unsigned char kind = MarkWing(builder);
    for (int i = 0; i < number; i++) {
        float t = number > 1 ? (float)i / (float)(number - 1) : 0.5f;
        Vector3 normal, at = GetWingSkin(wing, side, Lerp(spanFrom, spanTo, t), Lerp(chordFrom, chordTo, t), &normal);
        AddRivet(builder, at, normal, size);
    }
    builder->kind = kind;
}

// One quad of a patch, a little above the skin.
static void AddLiftedQuad(MeshBuilder *builder, const Vector3 *at, const Vector3 *normals) {
    Vector3 p[4];
    for (int i = 0; i < 4; i++) p[i] = Vector3Add(at[i], Vector3Scale(normals[i], 0.004f));
    AddTriangle(builder, p[0], p[1], p[2], normals[0], normals[1], normals[2]);
    AddTriangle(builder, p[0], p[2], p[3], normals[0], normals[2], normals[3]);
}

void AddHullPatch(MeshBuilder *builder, const Section *sections, int count, float zFrom, float angleFrom, float zTo, float angleTo) {
    unsigned char kind = MarkHull(builder, sections, count);
    const int turns = (int)ceilf(fabsf(angleTo - angleFrom) / (2.0f * PI) * 80.0f), steps = 4;
    for (int i = 0; i < turns; i++) {
        for (int j = 0; j < steps; j++) {
            Vector3 at[4], normals[4];
            for (int k = 0; k < 4; k++) {
                float a = Lerp(angleFrom, angleTo, (float)(i + (k == 1 || k == 2 ? 1 : 0)) / (float)turns), z = Lerp(zFrom, zTo, (float)(j + (k > 1 ? 1 : 0)) / (float)steps);
                at[k] = GetHullSkin(sections, count, z, a, &normals[k]);
            }
            AddLiftedQuad(builder, at, normals);
        }
    }
    builder->kind = kind;
}

void AddWingPatch(MeshBuilder *builder, const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo) {
    unsigned char kind = MarkWing(builder);
    const int steps = 1 + (int)(fabsf(chordTo - chordFrom) * 12.0f);
    for (int j = 0; j < steps; j++) {
        Vector3 at[4], normals[4];
        for (int k = 0; k < 4; k++) at[k] = GetWingSkin(wing, side, k == 1 || k == 2 ? spanTo : spanFrom, Lerp(chordFrom, chordTo, (float)(j + (k > 1 ? 1 : 0)) / (float)steps), &normals[k]);
        AddLiftedQuad(builder, at, normals);
    }
    builder->kind = kind;
}

// Puts a point of the text on the skin and gives its normal.
typedef struct TextSkin {
    const Section *sections;    // A hull, or NULL for a wing.
    int count;
    const Wing *wing;
    float side;
    Vector3 origin, along, rise;
} TextSkin;

static Vector3 PlaceOnSkin(const TextSkin *skin, Vector2 at, Vector3 *normal) {
    Vector3 point = Vector3Add(skin->origin, Vector3Add(Vector3Scale(skin->along, at.x), Vector3Scale(skin->rise, at.y)));
    if (skin->sections != NULL) {
        // Climb along the skin, so that letters keep their shape on a slope.
        const float step = 0.02f;
        Vector3 spot = GetHullSide(skin->sections, skin->count, point.z, skin->origin.y, skin->side), next = spot;
        float left = at.y;
        for (int i = 0; i < 200; i++) {
            float direction = left < 0.0f ? -1.0f : 1.0f;
            next = GetHullSide(skin->sections, skin->count, point.z, spot.y + step * direction, skin->side);
            float length = Vector3Distance(spot, next);
            if (length >= fabsf(left)) { next = Vector3Lerp(spot, next, fabsf(left) / fmaxf(length, 0.0001f)); break; }
            spot = next;
            left -= length * direction;
        }
        float below = GetHullSide(skin->sections, skin->count, point.z, next.y - step, skin->side).x, above = GetHullSide(skin->sections, skin->count, point.z, next.y + step, skin->side).x;
        *normal = Vector3Normalize((Vector3){ 2.0f * step * skin->side, (below - above) * skin->side, 0.0f });
        return next;
    }
    const Wing *wing = skin->wing;
    Vector3 spanwise = Vector3Subtract(wing->tip, wing->root), flat = { spanwise.x, spanwise.y, 0.0f };
    Vector3 offset = Vector3Subtract(point, wing->root);
    float span = Vector3DotProduct(offset, flat) / Vector3DotProduct(flat, flat);
    float chord = Saturate((offset.z - spanwise.z * span) / Lerp(wing->rootChord, wing->tipChord, span));
    *normal = AirfoilNormal(wing, fmaxf(chord, 0.02f), skin->side);
    return AirfoilPoint(wing, span, chord, skin->side);
}

static void AddTextOnSkin(MeshBuilder *builder, const TextSkin *skin, const char *text, float height) {
    const float unit = height / 7.0f, pen = height * 0.17f;
    Vector2 points[128];
    float x = 0.0f;
    for (const char *c = text; *c != '\0'; c++) {
        float advance = 0.0f;
        int count = GetLetterStrokes(*c, points, COUNT_OF(points), &advance);
        for (int i = 0; i + 1 < count; i += 2) {
            Vector2 a = { x + points[i].x * unit, points[i].y * unit }, b = { x + points[i + 1].x * unit, points[i + 1].y * unit };
            Vector2 direction = Vector2Normalize(Vector2Subtract(b, a));
            // Longer by a little on each end, so that corners close.
            a = Vector2Subtract(a, Vector2Scale(direction, pen * 0.35f));
            b = Vector2Add(b, Vector2Scale(direction, pen * 0.35f));
            int steps = Vector2Distance(a, b) > height * 0.4f ? STROKE_STEPS : 1;
            for (int k = 0; k < steps; k++) {
                Vector3 na, nb;
                Vector3 from = PlaceOnSkin(skin, Vector2Lerp(a, b, (float)k / (float)steps), &na), to = PlaceOnSkin(skin, Vector2Lerp(a, b, (float)(k + 1) / (float)steps), &nb);
                AddStrip(builder, from, to, na, nb, Vector3CrossProduct(Vector3Subtract(to, from), na), pen);
            }
        }
        x += advance * unit;
    }
}

void AddHullText(MeshBuilder *builder, const Section *sections, int count, float side, const char *text, float z, float y, float height) {
    unsigned char kind = MarkHull(builder, sections, count);
    // It reads from left to right on both sides: toward the tail on the left one, toward the nose on the right one.
    TextSkin skin = { .sections = sections, .count = count, .side = side, .origin = { 0.0f, y, z }, .along = { 0.0f, 0.0f, -side }, .rise = { 0.0f, 1.0f, 0.0f } };
    AddTextOnSkin(builder, &skin, text, height);
    builder->kind = kind;
}

void AddWingText(MeshBuilder *builder, const Wing *wing, float side, const char *text, float span, float chord, Vector3 along, Vector3 rise, float height) {
    unsigned char kind = MarkWing(builder);
    TextSkin skin = { .wing = wing, .side = side, .origin = GetWingPoint(wing, span, chord), .along = along, .rise = rise };
    AddTextOnSkin(builder, &skin, text, height);
    builder->kind = kind;
}

// --- Star with two bars ----------------------------------------------------

typedef struct Decal { const TextSkin *skin; float radius, lift; } Decal;

static void AddDecalTriangle(MeshBuilder *builder, Decal decal, Vector2 a, Vector2 b, Vector2 c) {
    Vector2 at[3] = { a, b, c };
    Vector3 point[3], normal[3];
    for (int i = 0; i < 3; i++) {
        point[i] = PlaceOnSkin(decal.skin, Vector2Scale(at[i], decal.radius), &normal[i]);
        point[i] = Vector3Add(point[i], Vector3Scale(normal[i], decal.lift));
    }
    AddTriangle(builder, point[0], point[1], point[2], normal[0], normal[1], normal[2]);
}

static void AddDecalBar(MeshBuilder *builder, Decal decal, float from, float to, float half) {
    AddDecalTriangle(builder, decal, (Vector2){ from, -half }, (Vector2){ to, -half }, (Vector2){ to, half });
    AddDecalTriangle(builder, decal, (Vector2){ from, -half }, (Vector2){ to, half }, (Vector2){ from, half });
}

static void AddStarOnSkin(MeshBuilder *builder, const TextSkin *skin, float radius, Color disc, Color star) {
    enum { EDGES = 20, POINTS = 5 };
    const Vector2 middle = { 0.0f, 0.0f };
    Decal back = { skin, radius, 0.004f + radius * 0.012f }, front = { skin, radius, 0.007f + radius * 0.024f };
    SetPaint(builder, disc, 0.25f);
    for (int i = 0; i < EDGES; i++) {
        float a0 = (float)i / (float)EDGES * 2.0f * PI, a1 = (float)(i + 1) / (float)EDGES * 2.0f * PI;
        AddDecalTriangle(builder, back, middle, (Vector2){ cosf(a0), sinf(a0) }, (Vector2){ cosf(a1), sinf(a1) });
    }
    for (int side = -1; side <= 1; side += 2) AddDecalBar(builder, back, (float)side * 0.86f, (float)side * 2.06f, 0.36f);
    SetPaint(builder, star, 0.25f);
    for (int side = -1; side <= 1; side += 2) AddDecalBar(builder, front, (float)side * 1.00f, (float)side * 1.94f, 0.24f);
    for (int i = 0; i < POINTS; i++) {
        float a = PI * 0.5f + (float)i / (float)POINTS * 2.0f * PI, half = PI / (float)POINTS;
        Vector2 tip = { cosf(a) * 0.95f, sinf(a) * 0.95f }, left = { cosf(a - half) * 0.37f, sinf(a - half) * 0.37f }, right = { cosf(a + half) * 0.37f, sinf(a + half) * 0.37f };
        AddDecalTriangle(builder, front, tip, left, right);
        AddDecalTriangle(builder, front, middle, left, right);
    }
}

// A red star with a white and a red edge, as on the aircraft of Russia.
void AddRedStar(MeshBuilder *builder, const Wing *wing, float side, float span, float chord, float radius, Vector3 along, Vector3 rise) {
    enum { POINTS = 5, LAYERS = 3 };
    static const float sizes[LAYERS] = { 1.0f, 0.90f, 0.72f };
    static const Color red = { 204, 36, 38, 255 }, white = { 240, 238, 232, 255 };
    unsigned char kind = MarkWing(builder);
    TextSkin skin = { .wing = wing, .side = side, .origin = GetWingPoint(wing, span, chord), .along = along, .rise = rise };
    for (int layer = 0; layer < LAYERS; layer++) {
        Decal decal = { &skin, radius * sizes[layer], 0.005f + 0.005f * (float)layer };
        SetPaint(builder, layer == 1 ? white : red, 0.3f);
        for (int i = 0; i < POINTS; i++) {
            float a = PI * 0.5f + (float)i / (float)POINTS * 2.0f * PI, half = PI / (float)POINTS;
            Vector2 tip = { cosf(a), sinf(a) }, left = { cosf(a - half) * 0.382f, sinf(a - half) * 0.382f }, right = { cosf(a + half) * 0.382f, sinf(a + half) * 0.382f };
            AddDecalTriangle(builder, decal, tip, left, right);
            AddDecalTriangle(builder, decal, (Vector2){ 0.0f, 0.0f }, left, right);
        }
    }
    builder->kind = kind;
}

void AddHullStar(MeshBuilder *builder, const Section *sections, int count, float side, float z, float y, float radius, Color disc, Color star) {
    unsigned char kind = MarkHull(builder, sections, count);
    TextSkin skin = { .sections = sections, .count = count, .side = side, .origin = { 0.0f, y, z }, .along = { 0.0f, 0.0f, -side }, .rise = { 0.0f, 1.0f, 0.0f } };
    AddStarOnSkin(builder, &skin, radius, disc, star);
    builder->kind = kind;
}

void AddWingStar(MeshBuilder *builder, const Wing *wing, float side, float span, float chord, float radius, Color disc, Color star) {
    unsigned char kind = MarkWing(builder);
    TextSkin skin = { .wing = wing, .side = side, .origin = GetWingPoint(wing, span, chord), .along = { 1.0f, 0.0f, 0.0f }, .rise = { 0.0f, 0.0f, -1.0f } };
    AddStarOnSkin(builder, &skin, radius, disc, star);
    builder->kind = kind;
}
