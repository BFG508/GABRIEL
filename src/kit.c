#include "kit.h"

#include <math.h>
#include <string.h>

#include "worker.h"

static float GetDistance(float value, float low, float high) { return value < low ? low - value : value > high ? value - high : 0.0f; }

static int SortTriangle(const KitDef *def, unsigned char kind, Vector3 at) {
    for (int i = 0; i < def->ruleCount; i++) {
        const KitRule *rule = &def->rules[i];
        if ((rule->kinds & (1U << kind)) == 0U) continue;
        float outside = GetDistance(fabsf(at.x), rule->x0, rule->x1) + GetDistance(at.y, rule->y0, rule->y1) + GetDistance(at.z, rule->z0, rule->z1);
        if (outside <= 0.0f) return rule->piece;
    }
    return 0;
}

static Vector3 GetTriangleCenter(const MeshBuilder *b, int triangle) {
    const float *p = &b->positions[triangle * 9];
    return (Vector3){ (p[0] + p[3] + p[6]) / 3.0f, (p[1] + p[4] + p[7]) / 3.0f, (p[2] + p[5] + p[8]) / 3.0f };
}

// --- Structure -------------------------------------------------------------

static Vector3 ShrinkPoint(Vector3 point, Vector3 middle, float share) { return (Vector3){ Lerp(middle.x, point.x, share), Lerp(middle.y, point.y, share), point.z }; }

// A ring that gives its shape to the skin. Open cabins only have the lower half.
static void AddFrame(MeshBuilder *b, const ShapeLog *log, float z, bool half, float width, float least) {
    enum { STEPS = 40 };
    const Section *sections = log->hulls[0].sections;
    int count = log->hulls[0].count;
    float from = half ? PI * 0.98f : 0.0f, to = half ? PI * 2.02f : PI * 2.0f;
    Vector3 top = GetHullPoint(sections, count, z, PI * 0.5f), low = GetHullPoint(sections, count, z, -PI * 0.5f), middle = { 0.0f, GetHullPoint(sections, count, z, 0.0f).y, z };
    if (top.y - low.y < least) return;
    for (int i = 0; i < STEPS; i++) {
        Vector3 a = GetHullPoint(sections, count, z, Lerp(from, to, (float)i / (float)STEPS)), c = GetHullPoint(sections, count, z, Lerp(from, to, (float)(i + 1) / (float)STEPS));
        Vector3 outerA = ShrinkPoint(a, middle, 0.97f), outerB = ShrinkPoint(c, middle, 0.97f), innerA = ShrinkPoint(a, middle, 0.89f), innerB = ShrinkPoint(c, middle, 0.89f);
        Vector3 deep = { 0, 0, width };
        for (int face = -1; face <= 1; face += 2) AddQuad(b, outerA, outerB, innerB, innerA, (Vector3){ 0, 0, (float)face });
        AddQuad(b, innerA, innerB, Vector3Add(innerB, deep), Vector3Add(innerA, deep), Vector3Subtract(middle, innerA));
        AddQuad(b, innerA, innerB, Vector3Add(innerB, deep), Vector3Add(innerA, deep), Vector3Subtract(innerA, middle));
    }
}

static void AddStructure(const KitDef *def, MeshBuilder *pieces, const ShapeLog *log) {
    if (log->hullCount == 0) return;
    const Section *sections = log->hulls[0].sections;
    int count = log->hulls[0].count;
    float first = sections[0].z, last = sections[count - 1].z, length = last - first, width = length * 0.004f, thickest = 0.0f;
    for (int i = 0; i < count; i++) thickest = fmaxf(thickest, GetHullPoint(sections, count, sections[i].z, PI * 0.5f).y - GetHullPoint(sections, count, sections[i].z, -PI * 0.5f).y);
    float least = thickest * 0.38f;        // A flat tail has no room inside.
    for (int c = 0; c <= def->cutCount; c++) {
        float from = c == 0 ? first : def->cuts[c - 1], to = c == def->cutCount ? last : def->cuts[c];
        MeshBuilder *b = &pieces[SortTriangle(def, SHAPE_HULL, (Vector3){ 0.0f, sections[count / 2].y, (from + to) * 0.5f })];
        int frames = (int)fmaxf(roundf((to - from) / def->frameGap), 1.0f);
        for (int i = 0; i <= frames; i++) {
            float z = Lerp(from, to, (float)i / (float)frames);
            if ((c == 0 && i == 0) || (c == def->cutCount && i == frames)) continue;       // The hull closes there.
            z = ClampF(z, from + width * 0.2f, to - width * 1.2f);
            SetPaint(b, def->lining, 0.3f);
            AddFrame(b, log, z, z > def->openFrom && z < def->openTo, width, least);
        }
        // Stringers run along the skin from one frame to the next.
        SetPaint(b, ShadeColor(def->lining, 0.86f), 0.3f);
        for (int i = 0; i < 14; i++) {
            float angle = ((float)i + 0.5f) / 14.0f * 2.0f * PI;
            for (int k = 0; k < frames * 3; k++) {
                float z0 = Lerp(from, to, (float)k / (float)(frames * 3)), z1 = Lerp(from, to, (float)(k + 1) / (float)(frames * 3));
                if (GetHullPoint(sections, count, z1, PI * 0.5f).y - GetHullPoint(sections, count, z1, -PI * 0.5f).y < least || GetHullPoint(sections, count, z0, PI * 0.5f).y - GetHullPoint(sections, count, z0, -PI * 0.5f).y < least) continue;
                if (sinf(angle) > -0.05f && z1 > def->openFrom && z0 < def->openTo) continue;
                Vector3 p = GetHullPoint(sections, count, z0, angle), q = GetHullPoint(sections, count, z1, angle);
                p = ShrinkPoint(p, (Vector3){ 0.0f, GetHullPoint(sections, count, z0, 0.0f).y, z0 }, 0.90f);
                q = ShrinkPoint(q, (Vector3){ 0.0f, GetHullPoint(sections, count, z1, 0.0f).y, z1 }, 0.90f);
                AddTube(b, p, q, width * 0.35f, width * 0.35f, 4, false);
            }
        }
    }
    // A rib closes the root of each wing, with the holes that make it light.
    for (int i = 0; i < log->wingCount; i++) {
        const Wing *wing = &log->wings[i];
        float span = Vector3Distance(wing->root, wing->tip);
        if (span < length * 0.09f || wing->rootChord < length * 0.05f) continue;
        enum { STATIONS = 12 };
        Vector3 middle = Vector3Lerp(GetWingPoint(wing, 0.0f, 0.4f), GetWingPoint(wing, 1.0f, 0.4f), 0.35f), inward = Vector3Normalize(Vector3Subtract(wing->root, wing->tip));
        int piece = SortTriangle(def, SHAPE_WING, middle);
        MeshBuilder *b = &pieces[piece];
        float root = 0.0f;                  // Where the piece begins, which may be outside the body.
        while (root < 0.4f && (SortTriangle(def, SHAPE_WING, GetWingPoint(wing, root, 0.2f)) != piece || SortTriangle(def, SHAPE_WING, GetWingPoint(wing, root, 0.6f)) != piece)) root += 0.01f;
        for (int k = 0; k < STATIONS; k++) {
            Vector3 normal, corner[4];
            float x0 = 0.004f + 0.72f * powf((float)k / (float)STATIONS, 1.5f), x1 = 0.004f + 0.72f * powf((float)(k + 1) / (float)STATIONS, 1.5f);
            corner[0] = GetWingSkin(wing, 1.0f, root, x0, &normal);
            corner[1] = GetWingSkin(wing, 1.0f, root, x1, &normal);
            corner[2] = GetWingSkin(wing, -1.0f, root, x1, &normal);
            corner[3] = GetWingSkin(wing, -1.0f, root, x0, &normal);
            SetPaint(b, def->lining, 0.3f);
            AddQuad(b, corner[0], corner[1], corner[2], corner[3], inward);
            AddQuad(b, corner[0], corner[1], corner[2], corner[3], Vector3Negate(inward));
        }
        SetPaint(b, (Color){ 24, 26, 28, 255 }, 0.1f);
        for (int k = 0; k < 4; k++) {
            Vector3 normal, up = GetWingSkin(wing, 1.0f, root, 0.14f + 0.14f * (float)k, &normal), down = GetWingSkin(wing, -1.0f, root, 0.14f + 0.14f * (float)k, &normal);
            AddDisc(b, Vector3Add(Vector3Lerp(up, down, 0.5f), Vector3Scale(inward, width * 0.15f)), inward, Vector3Distance(up, down) * 0.30f, 14);
        }
    }
}

// Brackets, and the rod that moves them, along the front edge of the surfaces that the pilot moves.
static void AddHinges(const KitDef *def, MeshBuilder *pieces, const MeshBuilder *all, unsigned char kind, float side) {
    bool upright = kind == SHAPE_RUDDER;
    float low = 1.0e6f, high = -1.0e6f;
    for (int i = 0; i < all->count; i++) {
        if (all->kinds[i / 3] != kind || (GetTriangleCenter(all, i / 3).x >= 0.0f) != (side > 0.0f)) continue;
        float along = all->positions[i * 3 + (upright ? 1 : 0)];
        low = fminf(low, along);
        high = fmaxf(high, along);
    }
    if (high <= low) return;
    Vector3 before = { 0 };
    enum { BRACKETS = 5 };
    for (int k = 0; k < BRACKETS; k++) {
        float at = Lerp(low, high, ((float)k + 0.6f) / ((float)BRACKETS + 0.2f)), last = -1.0e6f;
        Vector3 edge = { 0.0f, 0.0f, 1.0e6f };
        for (int t = 0; t < all->count / 3; t++) {      // Where a plane across the surface cuts its triangles.
            if (all->kinds[t] != kind || (GetTriangleCenter(all, t).x >= 0.0f) != (side > 0.0f)) continue;
            for (int e = 0; e < 3; e++) {
                const float *p = &all->positions[(t * 3 + e) * 3], *q = &all->positions[(t * 3 + (e + 1) % 3) * 3];
                float a = p[upright ? 1 : 0], c = q[upright ? 1 : 0];
                if ((a < at) == (c < at)) continue;
                Vector3 point = Vector3Lerp((Vector3){ p[0], p[1], p[2] }, (Vector3){ q[0], q[1], q[2] }, (at - a) / (c - a));
                last = fmaxf(last, point.z);
                if (point.z < edge.z) edge = point;
            }
        }
        if (last <= edge.z) continue;
        MeshBuilder *b = &pieces[SortTriangle(def, kind, edge)];
        float size = ClampF((last - edge.z) * 0.10f, 0.012f, 0.09f);
        Vector3 pin = { edge.x, edge.y, edge.z - size * 0.9f }, across = upright ? (Vector3){ 0, 1, 0 } : (Vector3){ 1, 0, 0 };
        SetPaint(b, (Color){ 150, 156, 162, 255 }, 0.7f);
        for (int plate = -1; plate <= 1; plate += 2) {
            Vector3 middle = Vector3Add((Vector3){ edge.x, edge.y, edge.z - size * 0.5f }, Vector3Scale(across, size * 0.45f * (float)plate));
            AddBox(b, middle, upright ? (Vector3){ size * 0.7f, size * 0.16f, size * 1.7f } : (Vector3){ size * 0.16f, size * 0.7f, size * 1.7f });
        }
        SetPaint(b, (Color){ 92, 96, 102, 255 }, 0.7f);
        AddTube(b, Vector3Subtract(pin, Vector3Scale(across, size * 0.75f)), Vector3Add(pin, Vector3Scale(across, size * 0.75f)), size * 0.22f, size * 0.22f, 10, true);
        if (k > 0 && before.z < 1.0e5f) AddTube(b, before, pin, size * 0.10f, size * 0.10f, 6, false);
        before = pin;
    }
}

// --- Building --------------------------------------------------------------

static void FinishPart(Kit *kit, MeshBuilder *b, int piece, float side) {
    if (b->count == 0 || kit->partCount >= COUNT_OF(kit->parts)) return;
    KitPart *part = &kit->parts[kit->partCount++];
    *part = (KitPart){ .piece = piece, .side = side, .pointCount = b->count };
    size_t size = (size_t)b->count * 3 * sizeof(float);
    part->points = (float *)MemAlloc((unsigned int)size);
    Vector3 low = { 1.0e6f, 1.0e6f, 1.0e6f }, high = { -1.0e6f, -1.0e6f, -1.0e6f };
    for (int i = 0; i < b->count; i++) {
        Vector3 p = { b->positions[i * 3], b->positions[i * 3 + 1], b->positions[i * 3 + 2] };
        low = Vector3Min(low, p);
        high = Vector3Max(high, p);
    }
    part->center = Vector3Lerp(low, high, 0.5f);
    part->half = Vector3Scale(Vector3Subtract(high, low), 0.5f);
    for (int i = 0; i < b->count; i++) part->radius = fmaxf(part->radius, Vector3Distance(part->center, (Vector3){ b->positions[i * 3], b->positions[i * 3 + 1], b->positions[i * 3 + 2] }));
    if (part->points != NULL) memcpy(part->points, b->positions, size);
    else part->pointCount = 0;
    kit->triangleCount += b->count / 3;
    part->glass = TakeGlass(b);
    part->mesh = TakeMesh(b);
}

static void Include(BoundingBox *box, Vector3 point) {
    box->min = Vector3Min(box->min, point);
    box->max = Vector3Max(box->max, point);
}

const char *GetPieceNote(const PieceDef *piece) { return piece->plainNote != NULL && !IsFlagOf1936Shown() ? piece->plainNote : piece->note; }
const char *GetPieceStory(const PieceDef *piece) { return piece->plainStory != NULL && !IsFlagOf1936Shown() ? piece->plainStory : piece->story; }

void BuildKit(Kit *kit, AircraftId id) {
    static MeshBuilder pieces[MAX_KIT_PIECES], half;
    static ShapeLog log;
    MeshBuilder all = { 0 };
    const KitDef *def = GetKitDef(id);
    *kit = (Kit){ .id = id };
    CollectAircraft(id, &all, &log, kit->wheels);
    ShareTurn();
    for (int i = 0; i < def->cutCount; i++) {
        CutHulls(&all, def->cuts[i]);
        ShareTurn();
    }
    for (int i = 0; i < def->pieceCount; i++) ResetBuilder(&pieces[i]);
    int triangles = all.count / 3;
    Vector3 middle = { 0 };                 // Of the box, tube or disc that comes now: it never breaks in two.
    // The crew stays outside while somebody takes the aircraft apart.
    for (int t = 0; t < triangles; t++) {
        unsigned short shape = all.shapes[t];
        if (shape == 0) {
            middle = GetTriangleCenter(&all, t);
        } else if (t == 0 || all.shapes[t - 1] != shape) {
            Vector3 low = { 1.0e6f, 1.0e6f, 1.0e6f }, high = { -1.0e6f, -1.0e6f, -1.0e6f };
            for (int k = t; k < triangles && all.shapes[k] == shape; k++) {
                low = Vector3Min(low, GetTriangleCenter(&all, k));
                high = Vector3Max(high, GetTriangleCenter(&all, k));
            }
            middle = Vector3Lerp(low, high, 0.5f);
        }
        if (all.kinds[t] == SHAPE_CREW || all.kinds[t] == SHAPE_SEAT || all.kinds[t] == SHAPE_HIDDEN) continue;     // Better seats come later.
        int piece = SortTriangle(def, all.kinds[t], middle);
        if (piece >= 0) CopyTriangle(&pieces[piece], &all, t);
        if (t % 1024 == 0) ShareTurn();
    }
    static const unsigned char movable[] = { SHAPE_AILERON, SHAPE_FLAP, SHAPE_ELEVATOR, SHAPE_RUDDER };
    for (int i = 0; i < COUNT_OF(movable); i++) for (int side = -1; side <= 1; side += 2) AddHinges(def, pieces, &all, movable[i], (float)side);
    FreeBuilder(&all);
    AddStructure(def, pieces, &log);
    if (def->addMachines != NULL) def->addMachines(pieces, &log);
    for (int i = 0; i < def->pieceCount; i++) {
        if (def->pieces[i].pair) {
            for (int side = 1; side >= -1; side -= 2) {
                ResetBuilder(&half);
                for (int t = 0; t < pieces[i].count / 3; t++) if ((GetTriangleCenter(&pieces[i], t).x >= 0.0f) == (side > 0)) CopyTriangle(&half, &pieces[i], t);
                FinishPart(kit, &half, i, (float)side);
            }
        } else {
            FinishPart(kit, &pieces[i], i, 0.0f);
        }
        FreeBuilder(&pieces[i]);
        ShareTurn();
    }
    FreeBuilder(&half);
    kit->whole = kit->apart = (BoundingBox){ { 1.0e6f, 1.0e6f, 1.0e6f }, { -1.0e6f, -1.0e6f, -1.0e6f } };
    for (int i = 0; i < kit->partCount; i++) {
        const KitPart *part = &kit->parts[i];
        Matrix far = GetPartTransform(kit, i, 1.0f);
        for (int k = 0; k < part->pointCount; k += 7) {       // Some of the points are enough.
            Vector3 point = { part->points[k * 3], part->points[k * 3 + 1], part->points[k * 3 + 2] };
            Include(&kit->whole, point);
            Include(&kit->apart, Vector3Transform(point, far));
        }
    }
}

void SendKit(Kit *kit) {
    if (kit->sent) return;
    for (int i = 0; i < kit->partCount; i++) {
        SendMesh(&kit->parts[i].mesh);
        SendMesh(&kit->parts[i].glass);
    }
    kit->sent = true;
}

void FreeKit(Kit *kit) {
    for (int i = 0; i < kit->partCount; i++) {
        KitPart *part = &kit->parts[i];
        MemFree(part->points);
        if (kit->sent) {
            if (part->mesh.vertexCount > 0) UnloadMesh(part->mesh);
            if (part->glass.vertexCount > 0) UnloadMesh(part->glass);
        } else {
            FreeMeshCopy(&part->mesh);
            FreeMeshCopy(&part->glass);
        }
    }
    *kit = (Kit){ 0 };
}

// --- Movement --------------------------------------------------------------

float GetPieceProgress(const KitDef *def, int piece, float apart) {
    // The last pieces of the list hide deeper, so they leave later.
    const float share = 0.45f;
    float start = def->pieceCount > 1 ? (1.0f - share) * (float)piece / (float)(def->pieceCount - 1) : 0.0f;
    return SmoothStep(start, start + share, apart);
}

Matrix GetPartTransform(const Kit *kit, int index, float apart) {
    const KitPart *part = &kit->parts[index];
    const KitDef *def = GetKitDef(kit->id);
    const PieceDef *piece = &def->pieces[part->piece];
    float t = GetPieceProgress(def, part->piece, apart);
    Vector3 away = Vector3Scale(piece->away, t);
    if (part->side < 0.0f) away.x = -away.x;
    Matrix move = MatrixTranslate(away.x, away.y, away.z);
    if (piece->turns <= 0.0f || t <= 0.0f || t >= 1.0f) return move;
    // A propeller turns around the length of the aircraft, a rotor around its mast, and a tail rotor around the width.
    Vector3 c = part->center;
    float angle = t * piece->turns * 2.0f * PI;
    Matrix turn = piece->away.x > 0.0f ? MatrixRotateX(angle) : fabsf(piece->away.y) > fabsf(piece->away.z) ? MatrixRotateY(angle) : MatrixRotateZ(angle);
    return MatrixMultiply(MatrixMultiply(MatrixTranslate(-c.x, -c.y, -c.z), turn), MatrixMultiply(MatrixTranslate(c.x, c.y, c.z), move));
}

int FindKitPart(const Kit *kit, Ray line, float apart) {
    int found = -1;
    float nearest = 1.0e9f;
    for (int i = 0; i < kit->partCount; i++) {
        const KitPart *part = &kit->parts[i];
        Matrix back = MatrixInvert(GetPartTransform(kit, i, apart));
        Ray local = { Vector3Transform(line.position, back), { 0, 0, 0 } };
        local.direction = Vector3Subtract(Vector3Transform(Vector3Add(line.position, line.direction), back), local.position);
        if (!GetRayCollisionSphere(local, part->center, part->radius).hit) continue;
        for (int k = 0; k + 2 < part->pointCount; k += 3) {
            const float *p = &part->points[k * 3];
            RayCollision hit = GetRayCollisionTriangle(local, (Vector3){ p[0], p[1], p[2] }, (Vector3){ p[3], p[4], p[5] }, (Vector3){ p[6], p[7], p[8] });
            if (!hit.hit || hit.distance >= nearest) continue;
            nearest = hit.distance;
            found = i;
        }
    }
    return found;
}
