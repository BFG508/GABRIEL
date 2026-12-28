#include "aircraft_models.h"

#include <math.h>
#include <stddef.h>

#include "canvas.h"
#include "meshbuild.h"
#include "platform.h"
#include "worker.h"

// Forward is -Z, right is +X, up is +Y. The origin is the center of gravity.

typedef enum CockpitKind { COCKPIT_LIGHT, COCKPIT_FIGHTER, COCKPIT_WIDE, COCKPIT_COUNT } CockpitKind;

static AircraftModel models[AIRCRAFT_COUNT];
static Mesh cockpits[COCKPIT_COUNT], needleMesh;
static MeshBuilder body, piece;

static const Color ivory = { 240, 236, 228, 255 }, ink = { 24, 26, 31, 255 }, orange = { 255, 106, 61, 255 };
static const Color sky = { 92, 200, 232, 255 }, red = { 196, 42, 38, 255 }, navy = { 28, 46, 88, 255 };
static const Color glass = { 30, 48, 62, 255 }, rubber = { 26, 26, 28, 255 }, steel = { 150, 154, 160, 255 };
static const Color darkSteel = { 72, 74, 80, 255 };

static Paint Matte(Color color) { return (Paint){ color, 0.22f, 0.0f }; }
static Paint Glossy(Color color) { return (Paint){ color, 0.55f, 0.0f }; }
static Paint Glass(void) { return (Paint){ glass, 1.0f, 0.0f }; }          // Dark, for windows with nothing behind.
static Paint ClearGlass(void) { return (Paint){ { 44, 66, 80, 92 }, 1.0f, 0.0f }; }
static Paint Hole(void) { return (Paint){ { 0, 0, 0, 0 }, 0.0f, 0.0f }; }

// --- Shared pieces ---------------------------------------------------------

static ModelPart *FinishPart(AircraftModel *model, PartKind kind, Vector3 pivot, Vector3 axis, float travel) {
    ModelPart *part = &model->parts[model->partCount];
    if (model->partCount < MAX_MODEL_PARTS - 1) model->partCount++;
    *part = (ModelPart){ .kind = kind, .mesh = TakeMesh(&piece), .pivot = pivot, .axis = axis, .travel = travel };
    return part;
}

// Lines on the moving surfaces: ribs or beads across them, and the outline of a trim tab.
typedef struct SurfaceLines {
    int ribs;
    float width;
    Color color;
    float tabFrom, tabTo;       // Parts of the span. Equal when there is no tab.
} SurfaceLines;

static SurfaceLines surfaceLines;

static void AddSurfaceLines(const Wing *wing, float from, float to, float cut, Vector3 pivot) {
    const SurfaceLines *lines = &surfaceLines;
    if (lines->ribs <= 0) return;
    piece.transform = MatrixTranslate(-pivot.x, -pivot.y, -pivot.z);
    SetPaint(&piece, lines->color, 0.3f);
    float start = Lerp(cut, 1.0f, 0.12f), tab = Lerp(cut, 1.0f, 0.55f);
    for (int face = -1; face <= 1; face += 2) {
        float side = (float)face;
        for (int i = 0; i < lines->ribs; i++) {
            float span = Lerp(from, to, ((float)i + 0.5f) / (float)lines->ribs);
            AddWingSeam(&piece, wing, side, span, start, span, 0.985f, lines->width);
        }
        if (lines->tabTo <= lines->tabFrom) continue;
        AddWingSeam(&piece, wing, side, lines->tabFrom, tab, lines->tabTo, tab, lines->width * 1.6f);
        AddWingSeam(&piece, wing, side, lines->tabFrom, tab, lines->tabFrom, 0.985f, lines->width * 1.6f);
        AddWingSeam(&piece, wing, side, lines->tabTo, tab, lines->tabTo, 0.985f, lines->width * 1.6f);
    }
}

static void AddSurface(AircraftModel *model, const Wing *wing, float from, float to, float cut, PartKind kind, float travel, Color color, float gloss) {
    Vector3 pivot, axis;
    SetPaint(&piece, color, gloss);
    AddFlap(&piece, wing, from, to, cut, NULL, &pivot, &axis);
    AddSurfaceLines(wing, from, to, cut, pivot);
    FinishPart(model, kind, pivot, axis, travel);
}

static void AddPaintedSurface(AircraftModel *model, const Wing *wing, float from, float to, float cut, PartKind kind, float travel, PaintFunction paint) {
    Vector3 pivot, axis;
    AddFlap(&piece, wing, from, to, cut, paint, &pivot, &axis);
    AddSurfaceLines(wing, from, to, cut, pivot);
    FinishPart(model, kind, pivot, axis, travel);
}

static void AddTire(MeshBuilder *builder, Vector3 center, float radius, float width, Color tire) {
    Vector3 side = { width * 0.5f, 0.0f, 0.0f }, flat = { width * 0.28f, 0.0f, 0.0f };
    SetPaint(builder, tire, 0.15f);
    AddTube(builder, Vector3Subtract(center, flat), Vector3Add(center, flat), radius, radius, 18, false);
    for (int i = 0; i < 2; i++) {       // Rounded shoulders, the rim and the hub.
        float s = i == 0 ? 1.0f : -1.0f;
        Vector3 shoulder = Vector3Add(center, Vector3Scale(flat, s)), wall = Vector3Add(center, Vector3Scale(side, s));
        SetPaint(builder, tire, 0.15f);
        AddTube(builder, shoulder, wall, radius, radius * 0.84f, 18, true);
        SetPaint(builder, steel, 0.6f);
        AddDisc(builder, Vector3Add(center, Vector3Scale(side, s * 1.02f)), (Vector3){ s, 0, 0 }, radius * 0.56f, 14);
        SetPaint(builder, darkSteel, 0.5f);
        AddTube(builder, wall, Vector3Add(center, Vector3Scale(side, s * 1.22f)), radius * 0.24f, radius * 0.16f, 8, true);
    }
}

static void AddWheel(MeshBuilder *builder, Vector3 center, float radius, float width) { AddTire(builder, center, radius, width, rubber); }

// A leg that folds around its top. Heavy aircraft have several wheels on each one.
typedef struct Leg {
    Vector3 top, wheel;
    float radius, width;
    int wheels;
    Vector3 axis;
    float travel;
    Color door, tire;
} Leg;

static void AddRetractableLeg(AircraftModel *model, Leg leg) {
    Vector3 local = Vector3Subtract(leg.wheel, leg.top), middle = Vector3Scale(local, 0.55f);
    float r = leg.radius;
    SetPaint(&piece, ivory, 0.4f);
    AddTube(&piece, (Vector3){ 0, 0, 0 }, middle, r * 0.27f, r * 0.27f, 10, true);
    SetPaint(&piece, steel, 0.9f);
    AddTube(&piece, middle, local, r * 0.16f, r * 0.16f, 8, false);
    SetPaint(&piece, darkSteel, 0.5f);
    // Scissor link behind the piston, drag brace and axle.
    Vector3 knee = Vector3Add(Vector3Lerp(middle, local, 0.45f), (Vector3){ 0, 0, r * 0.55f });
    AddTube(&piece, middle, knee, r * 0.08f, r * 0.08f, 6, false);
    AddTube(&piece, knee, Vector3Lerp(middle, local, 0.92f), r * 0.08f, r * 0.08f, 6, false);
    AddTube(&piece, Vector3Scale(middle, 0.9f), (Vector3){ 0, 0, -r * 1.5f }, r * 0.09f, r * 0.09f, 6, false);
    float gap = leg.width * 1.22f, half = gap * (float)(leg.wheels - 1) * 0.5f;
    AddTube(&piece, (Vector3){ local.x - half, local.y, local.z }, (Vector3){ local.x + half + 0.001f, local.y, local.z }, r * 0.12f, r * 0.12f, 8, false);
    for (int i = 0; i < leg.wheels; i++) AddTire(&piece, (Vector3){ local.x - half + gap * (float)i, local.y, local.z }, r, leg.width, leg.tire.a > 0 ? leg.tire : rubber);
    if (leg.door.a > 0) {
        SetPaint(&piece, leg.door, 0.35f);
        Vector3 center = Vector3Scale(local, 0.36f);
        if (fabsf(leg.top.x) < 0.01f) {
            for (int side = -1; side <= 1; side += 2) AddBox(&piece, (Vector3){ (float)side * r * 0.95f, center.y * 0.75f, center.z }, (Vector3){ r * 0.07f, -local.y * 0.42f, r * 2.6f });
        } else {
            AddBox(&piece, (Vector3){ center.x + (leg.top.x > 0.0f ? 1.0f : -1.0f) * r * 0.45f, center.y, center.z }, (Vector3){ r * 0.07f, -local.y * 0.54f, r * 1.4f });
        }
    }
    FinishPart(model, PART_GEAR, leg.top, leg.axis, leg.travel);
}

static void SetWheels(AircraftModel *model, Vector3 nose, Vector3 main) {
    model->wheels[0] = nose;
    model->wheels[1] = main;
    model->wheels[2] = (Vector3){ -main.x, main.y, main.z };
}

static void AddBlades(int count, float length, float chordRoot, float chordTip, float twist, Color color, Color tipColor, bool vertical) {
    // Blades are built around the origin, spinning on Z (propellers) or Y (rotors).
    for (int i = 0; i < count; i++) {
        float angle = (float)i / (float)count * 2.0f * PI;
        Matrix turn = vertical ? MatrixRotateZ(angle) : MatrixRotateY(angle);
        const int steps = 8;
        for (int s = 0; s < steps; s++) {
            float t0 = 0.08f + 0.92f * (float)s / (float)steps, t1 = 0.08f + 0.92f * (float)(s + 1) / (float)steps;
            // Narrow at the root, full in the middle, and rounded at the end.
            float c0 = Lerp(chordRoot, chordTip, t0) * 0.5f * SmoothStep(-0.10f, 0.32f, t0), c1 = Lerp(chordRoot, chordTip, t1) * 0.5f * SmoothStep(-0.10f, 0.32f, t1);
            if (s == steps - 1 && vertical) c1 *= 0.55f;
            float w0 = twist * (1.0f - t0 * 0.7f) * DEG2RAD, w1 = twist * (1.0f - t1 * 0.7f) * DEG2RAD;
            float droop0 = vertical ? 0.0f : -length * 0.025f * t0 * t0, droop1 = vertical ? 0.0f : -length * 0.025f * t1 * t1;
            Vector3 p[4];
            if (vertical) {
                p[0] = (Vector3){ length * t0, -c0 * cosf(w0), -c0 * sinf(w0) };
                p[1] = (Vector3){ length * t0, c0 * cosf(w0), c0 * sinf(w0) };
                p[2] = (Vector3){ length * t1, c1 * cosf(w1), c1 * sinf(w1) };
                p[3] = (Vector3){ length * t1, -c1 * cosf(w1), -c1 * sinf(w1) };
            } else {
                p[0] = (Vector3){ length * t0, droop0 - c0 * sinf(w0), -c0 };
                p[1] = (Vector3){ length * t0, droop0 + c0 * sinf(w0), c0 };
                p[2] = (Vector3){ length * t1, droop1 + c1 * sinf(w1), c1 };
                p[3] = (Vector3){ length * t1, droop1 - c1 * sinf(w1), -c1 };
            }
            for (int k = 0; k < 4; k++) p[k] = Vector3Transform(p[k], turn);
            Vector3 face = vertical ? (Vector3){ 0, 0, -1 } : (Vector3){ 0, 1, 0 };
            SetPaint(&piece, s == steps - 1 ? tipColor : color, 0.3f);
            AddQuad(&piece, p[0], p[1], p[2], p[3], face);
            AddQuad(&piece, p[0], p[1], p[2], p[3], Vector3Negate(face));
        }
    }
}

static void AddSpinner(float radius, float length, Color color) {
    SetPaint(&piece, color, 0.8f);
    AddEllipsoid(&piece, (Vector3){ 0, 0, 0 }, (Vector3){ radius, radius, length }, 10, 16);
}

// Navigation lights glow at the wingtips and the tail.
static void AddLights(AircraftModel *model, Vector3 right, Vector3 tail, float size) {
    model->lights[0] = (Vector3){ -right.x, right.y, right.z };
    model->lights[1] = right;
    model->lights[2] = tail;
    SetGlow(&body, (Color){ 255, 50, 40, 255 }, 1.0f);
    AddEllipsoid(&body, model->lights[0], (Vector3){ size, size, size * 1.6f }, 6, 8);
    SetGlow(&body, (Color){ 60, 255, 110, 255 }, 1.0f);
    AddEllipsoid(&body, right, (Vector3){ size, size, size * 1.6f }, 6, 8);
    SetGlow(&body, (Color){ 255, 250, 235, 255 }, 1.0f);
    AddEllipsoid(&body, tail, (Vector3){ size, size, size }, 6, 8);
}

static void AddFlame(AircraftModel *model, Vector3 nozzle, float radius, float length) {
    static const Color colors[4] = { { 255, 244, 214, 255 }, { 255, 190, 110, 255 }, { 255, 120, 60, 255 }, { 180, 60, 60, 255 } };
    for (int i = 0; i < 4; i++) {
        float t0 = (float)i / 4.0f, t1 = (float)(i + 1) / 4.0f;
        SetGlow(&piece, colors[i], 1.0f);
        AddTube(&piece, (Vector3){ 0, 0, length * t0 }, (Vector3){ 0, 0, length * t1 }, radius * (1.0f - t0), radius * (1.0f - t1), 14, false);
    }
    FinishPart(model, PART_FLAME, nozzle, (Vector3){ 0, 0, 1 }, 0.0f);
    if (model->exhaustCount < 2) model->exhausts[model->exhaustCount++] = nozzle;
}

// A nacelle or a pod: a loft moved to its place.
static void AddPod(Vector3 center, const Section *sections, int count, PaintFunction paint) {
    Matrix saved = body.transform;
    body.transform = MatrixTranslate(center.x, center.y, center.z);
    AddLoft(&body, sections, count, 20, paint);
    body.transform = saved;
}

// --- Details that every aircraft shares --------------------------------------

typedef struct Hull { const Section *sections; int count; } Hull;

static float GetSideAngle(float side, float degrees) { return (side > 0.0f ? degrees : 180.0f - degrees) * DEG2RAD; }

// Joints between panels that go around the hull.
static void AddHullRings(Hull hull, const float *places, int count, float fromDegrees, float toDegrees, float width) {
    for (int i = 0; i < count; i++) AddHullSeam(&body, hull.sections, hull.count, places[i], fromDegrees * DEG2RAD, places[i], toDegrees * DEG2RAD, width);
}

// The outline of a door or a hatch, between two angles from the horizontal.
static void AddDoor(Hull hull, float side, float zFrom, float zTo, float low, float high, float width) {
    float a = GetSideAngle(side, low), b = GetSideAngle(side, high);
    AddHullSeam(&body, hull.sections, hull.count, zFrom, a, zFrom, b, width);
    AddHullSeam(&body, hull.sections, hull.count, zTo, a, zTo, b, width);
    AddHullSeam(&body, hull.sections, hull.count, zFrom, a, zTo, a, width);
    AddHullSeam(&body, hull.sections, hull.count, zFrom, b, zTo, b, width);
}

// Joints across a wing at some points of the span, on both faces, and one line along the spar.
static void AddWingJoints(const Wing *wing, const float *places, int count, float cut, float width) {
    for (int face = -1; face <= 1; face += 2) {
        for (int i = 0; i < count; i++) AddWingSeam(&body, wing, (float)face, places[i], 0.04f, places[i], cut, width);
        AddWingSeam(&body, wing, (float)face, 0.0f, 0.16f, 1.0f - wing->round, 0.16f, width);
    }
}

// A dark patch with ribs across it: a grille, a gill or a vent.
static void AddGrille(Hull hull, float side, float zFrom, float zTo, float low, float high, int slats, Color hole, Color slat) {
    float a = GetSideAngle(side, low), b = GetSideAngle(side, high);
    SetPaint(&body, hole, 0.1f);
    AddHullPatch(&body, hull.sections, hull.count, zFrom, a, zTo, b);
    SetPaint(&body, slat, 0.35f);
    for (int i = 0; i < slats; i++) {
        float z = Lerp(zFrom, zTo, ((float)i + 0.5f) / (float)slats);
        AddHullSeam(&body, hull.sections, hull.count, z, a, z, b, (zTo - zFrom) / (float)slats * 0.45f);
    }
}

// A panel that comes off, held by screws.
static void AddHatch(Hull hull, float side, float zFrom, float zTo, float low, float high, float width, int screws) {
    AddDoor(hull, side, zFrom, zTo, low, high, width);
    float inset = width * 2.2f, turn = (high - low) * 0.10f;
    for (int i = 0; i < 2; i++) {
        float angle = GetSideAngle(side, i == 0 ? low + turn : high - turn);
        AddHullRivets(&body, hull.sections, hull.count, zFrom + inset, angle, zTo - inset, angle, screws, width * 1.3f);
    }
}

// Rivets on both sides of every joint around the hull.
static void AddRingRivets(Hull hull, const float *places, int count, float fromDegrees, float toDegrees, int number, float gap, float size) {
    for (int i = 0; i < count; i++) {
        for (int k = -1; k <= 1; k += 2) {
            float z = places[i] + gap * (float)k;
            AddHullRivets(&body, hull.sections, hull.count, z, fromDegrees * DEG2RAD, z, toDegrees * DEG2RAD, number, size);
        }
    }
}

// Rivets along the spars of a wing, on both faces.
static void AddSparRivets(const Wing *wing, const float *chords, int count, float from, float to, int number, float size) {
    for (int face = -1; face <= 1; face += 2) for (int i = 0; i < count; i++) AddWingRivets(&body, wing, (float)face, from, chords[i], to, chords[i], number, size);
}

// The outline of a panel on a wing.
static void AddWingDoor(const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo, float width) {
    AddWingSeam(&body, wing, side, spanFrom, chordFrom, spanTo, chordFrom, width);
    AddWingSeam(&body, wing, side, spanFrom, chordTo, spanTo, chordTo, width);
    AddWingSeam(&body, wing, side, spanFrom, chordFrom, spanFrom, chordTo, width);
    AddWingSeam(&body, wing, side, spanTo, chordFrom, spanTo, chordTo, width);
}

// The cap of a tank: a ring around a disc.
static void AddCap(Vector3 at, Vector3 normal, float radius, Color ring, Color cap) {
    SetPaint(&body, ring, 0.5f);
    AddDisc(&body, Vector3Add(at, Vector3Scale(normal, 0.004f)), normal, radius, 14);
    SetPaint(&body, cap, 0.5f);
    AddDisc(&body, Vector3Add(at, Vector3Scale(normal, 0.008f)), normal, radius * 0.72f, 14);
    SetPaint(&body, ink, 0.3f);
    AddRing(&body, Vector3Add(at, Vector3Scale(normal, 0.006f)), normal, radius * 0.72f, radius * 0.06f, 14, 3);
}

// A small intake that stands on the skin, open to the front.
static void AddScoop(Vector3 at, float side, float width, float height, float length, Color color) {
    float half = width * 0.5f;
    Vector3 out = { side, 0, 0 }, mouth[4], tail[2];
    if (side == 0.0f) out.y = 1.0f;
    Vector3 across = side == 0.0f ? (Vector3){ 1, 0, 0 } : (Vector3){ 0, 1, 0 };
    for (int i = 0; i < 4; i++) mouth[i] = Vector3Add(at, Vector3Add(Vector3Scale(across, (i == 0 || i == 3) ? -half : half), Vector3Scale(out, i < 2 ? -height * 0.3f : height)));
    for (int i = 0; i < 2; i++) tail[i] = Vector3Add(at, Vector3Add(Vector3Scale(across, i == 0 ? -half : half), Vector3Add(Vector3Scale(out, -height * 0.2f), (Vector3){ 0, 0, length })));
    SetPaint(&body, ink, 0.1f);
    AddQuad(&body, mouth[0], mouth[1], mouth[2], mouth[3], (Vector3){ 0, 0, -1 });
    SetPaint(&body, color, 0.4f);
    AddQuad(&body, mouth[3], mouth[2], tail[1], tail[0], out);
    AddTriangle(&body, mouth[0], mouth[3], tail[0], Vector3Negate(across), Vector3Negate(across), Vector3Negate(across));
    AddTriangle(&body, mouth[1], mouth[2], tail[1], across, across, across);
    for (int i = 1; i < 4; i++) AddTube(&body, mouth[i], mouth[(i + 1) % 4], height * 0.07f, height * 0.07f, 4, false);
}

// The dark bay of a wheel. It only shows while the gear is down.
static void AddWell(AircraftModel *model, Hull hull, float zFrom, float zTo, float fromDegrees, float toDegrees) {
    SetPaint(&piece, (Color){ 30, 31, 34, 255 }, 0.1f);
    AddHullPatch(&piece, hull.sections, hull.count, zFrom, fromDegrees * DEG2RAD, zTo, toDegrees * DEG2RAD);
    SetPaint(&piece, (Color){ 92, 96, 88, 255 }, 0.2f);
    for (int i = 0; i < 3; i++) {
        float z = Lerp(zFrom, zTo, ((float)i + 0.5f) / 3.0f);
        AddHullSeam(&piece, hull.sections, hull.count, z, fromDegrees * DEG2RAD, z, toDegrees * DEG2RAD, (zTo - zFrom) * 0.05f);
    }
    FinishPart(model, PART_WELL, (Vector3){ 0 }, (Vector3){ 0, 1, 0 }, 0.0f);
}

static void AddWingWell(AircraftModel *model, const Wing *wing, float spanFrom, float chordFrom, float spanTo, float chordTo) {
    SetPaint(&piece, (Color){ 30, 31, 34, 255 }, 0.1f);
    AddWingPatch(&piece, wing, -1.0f, spanFrom, chordFrom, spanTo, chordTo);
    FinishPart(model, PART_WELL, (Vector3){ 0 }, (Vector3){ 0, 1, 0 }, 0.0f);
}

// A thin blade that sticks out of the skin.
static void AddAntenna(Vector3 base, float height, float chord, Color color) {
    Wing blade = { base, { base.x, base.y + height, base.z + chord * 0.6f }, chord, chord * 0.55f, 0.12f, { 1, 0, 0 }, 0.0f, 0.0f };
    SetPaint(&body, color, 0.4f);
    AddWing(&body, &blade, 1.0f);
}

// The hot end of a jet: petals around a dark hole.
static void AddNozzle(Vector3 center, float radiusFrom, float radiusTo, float length, int petals) {
    body.kind = SHAPE_NOZZLE;
    static const Color shades[2] = { { 74, 70, 70, 255 }, { 104, 98, 94, 255 } };
    Vector3 end = Vector3Add(center, (Vector3){ 0, 0, length });
    for (int i = 0; i < petals; i++) {
        float a0 = (float)i / (float)petals * 2.0f * PI, a1 = (float)(i + 1) / (float)petals * 2.0f * PI;
        Vector3 d0 = { cosf(a0), sinf(a0), 0 }, d1 = { cosf(a1), sinf(a1), 0 };
        SetPaint(&body, shades[i % 2], 0.75f);
        AddQuad(&body, Vector3Add(center, Vector3Scale(d0, radiusFrom)), Vector3Add(center, Vector3Scale(d1, radiusFrom)),
                Vector3Add(end, Vector3Scale(d1, radiusTo)), Vector3Add(end, Vector3Scale(d0, radiusTo)), Vector3Add(d0, d1));
    }
    SetPaint(&body, (Color){ 46, 42, 42, 255 }, 0.4f);
    AddDuct(&body, end, Vector3Subtract(center, (Vector3){ 0, 0, length * 0.4f }), radiusTo * 0.96f, radiusTo * 0.80f, petals);
    SetPaint(&body, (Color){ 88, 60, 48, 255 }, 0.4f);
    AddDisc(&body, Vector3Subtract(center, (Vector3){ 0, 0, length * 0.4f }), (Vector3){ 0, 0, 1 }, radiusTo * 0.80f, petals);
    SetPaint(&body, ink, 0.2f);
    AddDisc(&body, Vector3Subtract(center, (Vector3){ 0, 0, length * 0.38f }), (Vector3){ 0, 0, 1 }, radiusTo * 0.50f, petals);
    body.kind = SHAPE_OTHER;
}

// Rods on the trailing edges that let the static electricity go.
static void AddWicks(const Wing *wing, float from, float to, int count, float length) {
    SetPaint(&body, ink, 0.2f);
    for (int i = 0; i < count; i++) {
        Vector3 at = GetWingPoint(wing, Lerp(from, to, count > 1 ? (float)i / (float)(count - 1) : 0.0f), 0.995f);
        AddTube(&body, at, Vector3Add(at, (Vector3){ 0, 0, length }), length * 0.035f, length * 0.02f, 3, false);
    }
}

// Lettering around a point of the side, the same on both sides.
static void AddCenteredText(Hull hull, float side, const char *text, float z, float y, float height) {
    float width = MeasureLabel(text, 10.0f, WEIGHT_REGULAR) * height / 7.0f;
    AddHullText(&body, hull.sections, hull.count, side, text, z + side * width * 0.5f, y, height);
}

// --- Crew and cabins -------------------------------------------------------

static const Color cabin = { 46, 48, 52, 255 }, cloth = { 70, 74, 80, 255 }, harness = { 150, 142, 118, 255 };

static bool IsOpening(Vector3 p, float angle, float half, float from, float to) {
    return sinf(angle) > 0.0f && fabsf(p.x) < half && p.z > from && p.z < to;
}

// The tub of a cockpit below a hole in the hull. Its walls reach the skin.
static void AddTub(Hull hull, float half, float from, float to, float floorHeight) {
    enum { STEPS = 6 };
    Vector3 rim[STEPS + 1] = { 0 }, peak[2] = { { 0, 0, from }, { 0, 0, to } };
    SetPaint(&body, cabin, 0.1f);
    for (int i = 0; i <= STEPS; i++) {
        float z = Lerp(from, to, (float)i / (float)STEPS), low = 0.0f, high = PI * 0.5f;
        for (int k = 0; k < 14; k++) {
            float middle = (low + high) * 0.5f;
            if (GetHullPoint(hull.sections, hull.count, z, middle).x > half) low = middle;
            else high = middle;
        }
        rim[i] = GetHullPoint(hull.sections, hull.count, z, high);
        rim[i].x = half;
    }
    for (int end = 0; end < 2; end++) {
        Vector3 a = rim[end * STEPS], b = { -a.x, a.y, a.z }, n = { 0, 0, end == 0 ? 1.0f : -1.0f };
        peak[end].y = GetHullPoint(hull.sections, hull.count, a.z, PI * 0.5f).y;
        AddQuad(&body, (Vector3){ -half, floorHeight, a.z }, (Vector3){ half, floorHeight, a.z }, a, b, n);
        AddTriangle(&body, a, b, peak[end], n, n, n);
    }
    for (int i = 0; i < STEPS; i++) {
        for (int side = -1; side <= 1; side += 2) {
            float s = (float)side;
            Vector3 a = { s * rim[i].x, rim[i].y, rim[i].z }, b = { s * rim[i + 1].x, rim[i + 1].y, rim[i + 1].z };
            AddQuad(&body, a, b, (Vector3){ b.x, floorHeight, b.z }, (Vector3){ a.x, floorHeight, a.z }, (Vector3){ -s, 0, 0 });
        }
    }
    AddQuad(&body, (Vector3){ -half, floorHeight, from }, (Vector3){ half, floorHeight, from }, (Vector3){ half, floorHeight, to }, (Vector3){ -half, floorHeight, to }, (Vector3){ 0, 1, 0 });
}

typedef enum Headgear { HEADSET, LEATHER_CAP, JET_HELMET } Headgear;

// Everything about a person hangs from the head, which has to fit below the glass.
static void AddPerson(Vector3 head, Headgear gear, Color suit, Color helmet) {
    body.kind = SHAPE_CREW;
    static const Color skin = { 206, 158, 128, 255 }, hair = { 74, 52, 38, 255 };
    #define AT(dx, dy, dz) ((Vector3){ head.x + (dx), head.y + (dy), head.z + (dz) })
    SetPaint(&body, skin, 0.15f);
    AddEllipsoid(&body, head, (Vector3){ 0.080f, 0.112f, 0.096f }, 7, 10);
    AddTube(&body, AT(0, -0.20f, 0.02f), AT(0, -0.08f, 0.01f), 0.055f, 0.050f, 8, false);
    if (gear == JET_HELMET) {
        SetPaint(&body, helmet, 0.5f);
        AddEllipsoid(&body, AT(0, 0.030f, 0.022f), (Vector3){ 0.126f, 0.122f, 0.140f }, 8, 14);
        SetPaint(&body, (Color){ 26, 28, 34, 255 }, 0.95f);
        AddEllipsoid(&body, AT(0, 0.022f, -0.046f), (Vector3){ 0.106f, 0.060f, 0.092f }, 6, 12);
        SetPaint(&body, (Color){ 40, 42, 44, 255 }, 0.3f);
        AddEllipsoid(&body, AT(0, -0.066f, -0.086f), (Vector3){ 0.050f, 0.050f, 0.062f }, 5, 8);
        AddTube(&body, AT(0.01f, -0.10f, -0.12f), AT(0.12f, -0.34f, -0.12f), 0.018f, 0.018f, 5, false);
    } else {
        SetPaint(&body, gear == LEATHER_CAP ? helmet : hair, 0.15f);
        AddEllipsoid(&body, AT(0, 0.028f, 0.024f), (Vector3){ 0.092f, 0.100f, 0.098f }, 7, 10);
        SetPaint(&body, ink, 0.3f);
        for (int side = -1; side <= 1; side += 2) AddEllipsoid(&body, AT((float)side * 0.092f, 0.0f, 0.012f), (Vector3){ 0.024f, 0.042f, 0.036f }, 5, 8);
        if (gear == LEATHER_CAP) {      // Goggles over the forehead.
            SetPaint(&body, glass, 0.9f);
            for (int side = -1; side <= 1; side += 2) AddEllipsoid(&body, AT((float)side * 0.036f, 0.062f, -0.074f), (Vector3){ 0.030f, 0.024f, 0.018f }, 5, 8);
        } else {
            for (int i = 0; i < 6; i++) {
                float a0 = (float)i / 6.0f * PI, a1 = (float)(i + 1) / 6.0f * PI;
                AddTube(&body, AT(cosf(a0) * 0.098f, sinf(a0) * 0.134f, 0.012f), AT(cosf(a1) * 0.098f, sinf(a1) * 0.134f, 0.012f), 0.010f, 0.010f, 4, false);
            }
        }
    }
    SetPaint(&body, suit, 0.15f);
    AddEllipsoid(&body, AT(0, -0.44f, 0.05f), (Vector3){ 0.185f, 0.285f, 0.130f }, 7, 12);
    AddEllipsoid(&body, AT(0, -0.245f, 0.04f), (Vector3){ 0.225f, 0.082f, 0.100f }, 6, 12);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        AddTube(&body, AT(s * 0.195f, -0.255f, 0.03f), AT(s * 0.225f, -0.49f, -0.07f), 0.055f, 0.045f, 7, false);
        AddTube(&body, AT(s * 0.225f, -0.49f, -0.07f), AT(s * 0.10f, -0.47f, -0.31f), 0.045f, 0.035f, 7, false);
        AddTube(&body, AT(s * 0.09f, -0.66f, 0.02f), AT(s * 0.12f, -0.60f, -0.40f), 0.080f, 0.060f, 7, true);
        SetPaint(&body, harness, 0.15f);
        AddBox(&body, AT(s * 0.075f, -0.33f, -0.078f), (Vector3){ 0.035f, 0.20f, 0.02f });
        SetPaint(&body, suit, 0.15f);
    }
    #undef AT
    body.kind = SHAPE_OTHER;
}

// A seat for that person, or an empty one.
static void AddSeat(Vector3 head, Color color, bool ejects) {
    if (body.log != NULL && body.log->seatCount < MAX_LOG_SEATS) body.log->seats[body.log->seatCount++] = head;
    body.kind = SHAPE_SEAT;
    SetPaint(&body, color, 0.15f);
    AddBox(&body, (Vector3){ head.x, head.y - 0.76f, head.z - 0.04f }, (Vector3){ 0.42f, 0.10f, 0.46f });
    AddBox(&body, (Vector3){ head.x, head.y - 0.44f, head.z + 0.22f }, (Vector3){ 0.40f, 0.60f, 0.09f });
    AddBox(&body, (Vector3){ head.x, head.y - 0.055f, head.z + 0.20f }, (Vector3){ ejects ? 0.26f : 0.20f, 0.19f, 0.08f });
    if (!ejects) { body.kind = SHAPE_OTHER; return; }
    SetPaint(&body, darkSteel, 0.4f);
    for (int side = -1; side <= 1; side += 2) AddBox(&body, (Vector3){ head.x + (float)side * 0.16f, head.y - 0.26f, head.z + 0.30f }, (Vector3){ 0.05f, 0.76f, 0.06f });
    SetPaint(&body, (Color){ 224, 184, 52, 255 }, 0.3f);
    AddRing(&body, (Vector3){ head.x, head.y - 0.66f, head.z - 0.28f }, (Vector3){ 0, 0.3f, 1 }, 0.045f, 0.009f, 10, 4);        // The handle that fires it.
    body.kind = SHAPE_OTHER;
}

// Instruments in front of a seat, below a dark shield.
static void AddDashboard(Vector3 center, float half, float height, int gauges) {
    body.kind = SHAPE_COCKPIT;
    SetPaint(&body, ink, 0.1f);
    AddBox(&body, center, (Vector3){ half * 2.0f, height, 0.05f });
    AddBox(&body, (Vector3){ center.x, center.y + height * 0.5f, center.z - 0.02f }, (Vector3){ half * 2.0f + 0.03f, 0.025f, 0.20f });
    for (int i = 0; i < gauges; i++) {
        float x = (((float)i + 0.5f) / (float)gauges * 2.0f - 1.0f) * half * 0.9f, r = fminf(half * 0.8f / (float)gauges, height * 0.32f);
        SetPaint(&body, steel, 0.6f);
        AddDisc(&body, (Vector3){ center.x + x, center.y, center.z + 0.027f }, (Vector3){ 0, 0, 1 }, r, 10);
        SetGlow(&body, (Color){ 60, 104, 92, 255 }, 0.5f);
        AddDisc(&body, (Vector3){ center.x + x, center.y, center.z + 0.031f }, (Vector3){ 0, 0, 1 }, r * 0.82f, 10);
    }
    body.kind = SHAPE_OTHER;
}

// Floor and walls of a cabin whose windows are part of the hull.
static void AddCabin(float half, float from, float to, float low, float high, Color wall) {
    SetPaint(&body, cabin, 0.1f);
    AddQuad(&body, (Vector3){ -half, low, from }, (Vector3){ half, low, from }, (Vector3){ half, low, to }, (Vector3){ -half, low, to }, (Vector3){ 0, 1, 0 });
    SetPaint(&body, wall, 0.1f);
    for (int side = -1; side <= 1; side += 2) {
        float x = (float)side * half;
        AddQuad(&body, (Vector3){ x, low, from }, (Vector3){ x, low, to }, (Vector3){ x, high, to }, (Vector3){ x, high, from }, (Vector3){ -(float)side, 0, 0 });
    }
}

static void AddBulkhead(float half, float z, float low, float high, Color color) {
    SetPaint(&body, color, 0.1f);
    AddQuad(&body, (Vector3){ -half, low, z }, (Vector3){ half, low, z }, (Vector3){ half, high, z }, (Vector3){ -half, high, z }, (Vector3){ 0, 0, -1 });
}

static void AddLandingLight(Vector3 at, float radius) {
    SetPaint(&body, steel, 0.8f);
    AddDisc(&body, at, (Vector3){ 0, 0, -1 }, radius * 1.25f, 12);
    SetGlow(&body, (Color){ 255, 248, 226, 255 }, 0.6f);
    AddDisc(&body, Vector3Add(at, (Vector3){ 0, 0, -0.008f }), (Vector3){ 0, 0, -1 }, radius, 12);
}

// The flashing red light on the spine or the belly.
static void AddBeacon(Vector3 at, float radius) {
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, Vector3Add(at, (Vector3){ 0, -radius * 0.6f, 0 }), Vector3Add(at, (Vector3){ 0, radius * 0.6f, 0 }), radius * 1.15f, radius * 1.15f, 10, true);
    SetGlow(&body, (Color){ 232, 48, 36, 255 }, 0.7f);
    AddEllipsoid(&body, at, (Vector3){ radius, radius * 1.7f, radius }, 6, 10);
}

// --- Cessna 172 ------------------------------------------------------------

static Paint PaintCessna(Vector3 p, float angle) {
    float side = fabsf(cosf(angle));
    if (p.z < -1.90f && p.z > -2.02f && side < 0.85f && p.y > -0.1f) return Matte(ink);      // Cooling inlets.
    bool roof = p.y > 0.93f && p.z > 0.0f;
    if (p.y > 0.40f && !roof && p.z > -0.66f && p.z < 1.95f) {
        bool pillar = (p.z > -0.12f && p.z < -0.02f) || (p.z > 0.72f && p.z < 0.82f) || (p.z > 1.42f && p.z < 1.52f);
        if (!pillar) return ClearGlass();
    }
    if (p.y > 0.035f && p.y < 0.18f && side > 0.6f) return Glossy(orange);
    if (p.y > -0.065f && p.y <= 0.035f && side > 0.6f) return Glossy(navy);
    return Glossy(ivory);
}

static Paint PaintCessnaTip(Vector3 p, float angle) {
    (void)angle;
    return Glossy(fabsf(p.x) > 5.10f ? orange : ivory);
}

static void BuildCessna(AircraftModel *model) {
    static const Section hull[] = {
        { -2.14f, -0.05f, 0.24f, 0.24f, 0.26f, 2.0f }, { -2.02f, -0.05f, 0.44f, 0.33f, 0.40f, 2.6f },
        { -1.90f, -0.05f, 0.50f, 0.38f, 0.46f, 2.8f }, { -1.30f, -0.04f, 0.55f, 0.43f, 0.55f, 3.0f },
        { -0.66f, -0.03f, 0.57f, 0.46f, 0.58f, 3.0f }, { -0.40f, 0.00f, 0.57f, 0.66f, 0.60f, 3.0f },
        { -0.12f, 0.02f, 0.57f, 0.90f, 0.62f, 3.0f }, { -0.02f, 0.02f, 0.57f, 0.97f, 0.62f, 3.0f },
        { 0.20f, 0.02f, 0.57f, 1.02f, 0.62f, 3.2f }, { 0.72f, 0.02f, 0.57f, 1.03f, 0.62f, 3.2f },
        { 0.82f, 0.02f, 0.57f, 1.03f, 0.61f, 3.2f }, { 1.42f, 0.03f, 0.55f, 0.98f, 0.57f, 3.0f },
        { 1.52f, 0.03f, 0.54f, 0.95f, 0.56f, 3.0f }, { 1.95f, 0.05f, 0.48f, 0.72f, 0.51f, 2.8f },
        { 2.60f, 0.10f, 0.38f, 0.48f, 0.44f, 2.6f }, { 4.00f, 0.22f, 0.23f, 0.30f, 0.30f, 2.4f },
        { 5.30f, 0.34f, 0.10f, 0.18f, 0.14f, 2.2f }, { 5.55f, 0.36f, 0.04f, 0.08f, 0.06f, 2.0f },
    };
    static const Color seam = { 150, 148, 144, 255 };
    static const float rings[] = { -0.70f, 2.35f, 3.35f, 4.30f }, joints[] = { 0.02f, 0.34f, 0.67f };
    const Hull whole = { hull, COUNT_OF(hull) };
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintCessna);
    SetPaint(&body, seam, 0.3f);
    AddHullRings(whole, rings, 1, -200.0f, 20.0f, 0.012f);
    AddHullRings(whole, &rings[1], 3, -90.0f, 270.0f, 0.012f);
    static const Color rivet = { 176, 173, 167, 255 };
    static const float spars[] = { 0.30f, 0.56f };
    SetPaint(&body, rivet, 0.4f);
    AddRingRivets(whole, &rings[1], 3, -90.0f, 262.0f, 34, 0.035f, 0.013f);
    AddHullRivets(&body, hull, COUNT_OF(hull), 2.02f, PI * 0.5f, 3.70f, PI * 0.5f, 24, 0.013f);

    for (int side = 0; side < 2; side++) {
        Wing inner = { { 0.30f, 1.02f, -0.42f }, { 2.95f, 1.09f, -0.42f }, 1.63f, 1.63f, 0.125f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing outer = { { 2.95f, 1.09f, -0.42f }, { 5.50f, 1.17f, -0.22f }, 1.63f, 1.12f, 0.12f, { 0, 1, 0 }, 0.07f, 0.72f };
        Wing tail = { { 0.0f, 0.42f, 4.35f }, { 1.72f, 0.42f, 4.62f }, 1.18f, 0.78f, 0.09f, { 0, 1, 0 }, 0.12f, 0.60f };
        float s = side == 0 ? 1.0f : -1.0f;
        if (side == 1) { inner = MirrorWing(inner); outer = MirrorWing(outer); tail = MirrorWing(tail); }
        SetPaint(&body, ivory, 0.5f);
        AddWing(&body, &inner, 0.72f);
        AddPaintedWing(&body, &outer, 0.72f, 8, PaintCessnaTip);
        AddWing(&body, &tail, 0.60f);
        SetPaint(&body, seam, 0.3f);
        AddWingJoints(&inner, joints, COUNT_OF(joints), 0.70f, 0.012f);
        AddWingJoints(&outer, joints, COUNT_OF(joints), 0.70f, 0.012f);
        AddDoor(whole, s, -0.08f, 0.88f, -42.0f, 12.0f, 0.014f);
        // The cowling opens along the middle and closes with fasteners.
        AddHullSeam(&body, hull, COUNT_OF(hull), -1.98f, GetSideAngle(s, -6.0f), -0.70f, GetSideAngle(s, -6.0f), 0.012f);
        if (s > 0.0f) AddHatch(whole, s, -1.36f, -1.12f, 48.0f, 70.0f, 0.010f, 3);      // Oil.
        else AddDoor(whole, s, 1.56f, 2.02f, -20.0f, 22.0f, 0.013f);                    // Bags.
        AddDoor(whole, s, -1.02f, -0.74f, -78.0f, -52.0f, 0.012f);                      // Cooling flap.
        SetPaint(&body, darkSteel, 0.6f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -1.90f, GetSideAngle(s, -1.0f), -0.78f, GetSideAngle(s, -1.0f), 7, 0.026f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -0.74f, GetSideAngle(s, -40.0f), -0.74f, GetSideAngle(s, 60.0f), 9, 0.022f);
        SetPaint(&body, rivet, 0.4f);
        AddSparRivets(&inner, spars, COUNT_OF(spars), 0.02f, 0.98f, 34, 0.013f);
        AddSparRivets(&outer, spars, COUNT_OF(spars), 0.02f, 0.90f, 34, 0.013f);
        AddSparRivets(&tail, spars, COUNT_OF(spars), 0.08f, 0.86f, 20, 0.012f);
        for (int face = -1; face <= 1; face += 2) {
            for (int i = 0; i < 5; i++) {
                AddWingRivets(&body, &inner, (float)face, 0.17f + 0.165f * (float)i, 0.05f, 0.17f + 0.165f * (float)i, 0.68f, 18, 0.012f);
                AddWingRivets(&body, &outer, (float)face, 0.10f + 0.18f * (float)i, 0.05f, 0.10f + 0.18f * (float)i, 0.68f, 16, 0.012f);
            }
        }
        for (int i = 0; i < 4; i++) AddHullRivets(&body, hull, COUNT_OF(hull), 2.05f, GetSideAngle(s, -58.0f + 34.0f * (float)i), 5.10f, GetSideAngle(s, -58.0f + 34.0f * (float)i), 44, 0.012f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -0.10f, GetSideAngle(s, -48.0f), 1.90f, GetSideAngle(s, -48.0f), 30, 0.013f);
        // Struts with a flat profile, like the real ones.
        SetPaint(&body, ivory, 0.5f);
        Vector3 low = { s * 0.54f, -0.38f, 0.02f }, high = { s * 2.70f, 1.00f, 0.08f };
        AddTube(&body, low, high, 0.040f, 0.040f, 10, false);
        AddTube(&body, Vector3Add(low, (Vector3){ 0, 0, 0.07f }), Vector3Add(high, (Vector3){ 0, 0, 0.07f }), 0.032f, 0.032f, 10, false);
        surfaceLines = (SurfaceLines){ 15, 0.022f, { 206, 202, 194, 255 }, 0.0f, 0.0f };     // Beads that stiffen the thin sheet.
        AddSurface(model, &inner, 0.10f, 0.98f, 0.72f, PART_FLAP, 32.0f, ivory, 0.5f);
        AddSurface(model, &outer, 0.01f, 0.92f, 0.72f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 20.0f, ivory, 0.5f);
        surfaceLines = (SurfaceLines){ 9, 0.020f, { 206, 202, 194, 255 }, s > 0.0f ? 0.10f : 0.0f, s > 0.0f ? 0.62f : 0.0f };
        AddSurface(model, &tail, 0.06f, 1.0f, 0.60f, PART_ELEVATOR, 22.0f, ivory, 0.5f);
        // Fairings where the strut meets the skin, its step, the brake line and the ring to tie the aircraft down.
        SetPaint(&body, ivory, 0.5f);
        AddEllipsoid(&body, Vector3Add(low, (Vector3){ s * 0.03f, 0.02f, 0.03f }), (Vector3){ 0.07f, 0.07f, 0.13f }, 6, 10);
        AddEllipsoid(&body, Vector3Add(high, (Vector3){ 0, 0.01f, 0.03f }), (Vector3){ 0.09f, 0.05f, 0.14f }, 6, 10);
        SetPaint(&body, darkSteel, 0.4f);
        AddBox(&body, (Vector3){ s * 0.94f, -0.10f, 0.06f }, (Vector3){ 0.13f, 0.015f, 0.11f });
        AddTube(&body, (Vector3){ s * 0.44f, -0.55f, 0.51f }, (Vector3){ s * 1.18f, -1.06f, 0.61f }, 0.010f, 0.010f, 4, false);
        AddRing(&body, (Vector3){ s * 2.78f, 0.985f, 0.10f }, (Vector3){ 1, 0, 0 }, 0.026f, 0.006f, 10, 4);
        AddRing(&body, (Vector3){ s * 0.60f, 0.02f, 0.66f }, (Vector3){ 0, 0, 1 }, 0.018f, 0.004f, 8, 3);
        SetPaint(&body, (Color){ 38, 40, 44, 255 }, 0.2f);
        AddWingPatch(&body, &outer, -1.0f, 0.30f, 0.42f, 0.33f, 0.46f);      // Covers to look inside the wing.
        for (int i = 0; i < 3; i++) {
            Vector3 normal, at = GetWingSkin(&outer, -1.0f, 0.18f + 0.26f * (float)i, 0.50f, &normal);
            AddCap(at, normal, 0.055f, seam, ivory);
        }
        SetGlow(&body, (Color){ 250, 250, 255, 255 }, 0.5f);
        AddEllipsoid(&body, (Vector3){ s * 5.51f, 1.18f, 0.24f }, (Vector3){ 0.03f, 0.022f, 0.05f }, 5, 8);       // Strobe.
        surfaceLines = (SurfaceLines){ 0 };
        // Spring steel legs with fairings.
        SetPaint(&body, ivory, 0.5f);
        AddTube(&body, (Vector3){ s * 0.42f, -0.52f, 0.45f }, (Vector3){ s * 1.25f, -1.08f, 0.55f }, 0.055f, 0.040f, 8, false);
        AddWheel(&body, (Vector3){ s * 1.29f, -1.15f, 0.55f }, 0.20f, 0.15f);
        SetPaint(&body, orange, 0.5f);
        AddEllipsoid(&body, (Vector3){ s * 1.29f, -1.05f, 0.64f }, (Vector3){ 0.12f, 0.17f, 0.44f }, 10, 14);
        SetPaint(&body, darkSteel, 0.4f);
        AddBox(&body, (Vector3){ s * 0.66f, -0.60f, 0.62f }, (Vector3){ 0.16f, 0.02f, 0.12f });     // Step.
        SetPaint(&body, navy, 0.4f);
        AddCenteredText(whole, s, "N508SP", 3.30f, 0.26f, 0.20f);
        // Fuel cap, rails of the flap, door handle and brake.
        AddWicks(&outer, 0.45f, 0.90f, 3, 0.16f);
        AddWicks(&tail, 0.55f, 0.90f, 2, 0.14f);
        SetPaint(&body, red, 0.5f);
        AddDisc(&body, (Vector3){ s * 1.55f, 1.158f, 0.02f }, (Vector3){ 0, 1, 0 }, 0.045f, 12);
        SetPaint(&body, seam, 0.4f);
        for (int i = 0; i < 3; i++) {
            Vector3 rail = GetWingPoint(&inner, 0.14f + 0.40f * (float)i, 0.78f);
            AddEllipsoid(&body, (Vector3){ rail.x, rail.y - 0.09f, rail.z }, (Vector3){ 0.022f, 0.05f, 0.24f }, 6, 6);
        }
        SetPaint(&body, darkSteel, 0.6f);
        AddBox(&body, (Vector3){ s * 0.575f, 0.02f, 0.72f }, (Vector3){ 0.02f, 0.025f, 0.13f });
        AddTube(&body, (Vector3){ s * 1.17f, -1.15f, 0.55f }, (Vector3){ s * 1.20f, -1.15f, 0.55f }, 0.10f, 0.10f, 12, true);
    }
    Wing fin = { { 0.0f, 0.45f, 3.85f }, { 0.0f, 1.86f, 4.90f }, 1.62f, 0.86f, 0.09f, { 1, 0, 0 }, 0.10f, 0.62f };
    SetPaint(&body, orange, 0.5f);
    AddWing(&body, &fin, 0.62f);
    surfaceLines = (SurfaceLines){ 9, 0.020f, { 222, 84, 44, 255 }, 0.0f, 0.0f };
    AddSurface(model, &fin, 0.04f, 1.0f, 0.62f, PART_RUDDER, 24.0f, orange, 0.5f);
    surfaceLines = (SurfaceLines){ 0 };
    // The V antenna of the radio beacons, the stall horn, the vent of the tank and the thermometer.
    SetPaint(&body, darkSteel, 0.5f);
    for (int side = -1; side <= 1; side += 2) AddTube(&body, (Vector3){ 0.02f * (float)side, 1.83f, 5.12f }, (Vector3){ 0.46f * (float)side, 1.90f, 5.50f }, 0.008f, 0.005f, 5, false);
    AddBox(&body, (Vector3){ -2.55f, 1.07f, -0.418f }, (Vector3){ 0.07f, 0.02f, 0.012f });
    AddTube(&body, (Vector3){ -2.66f, 0.98f, 0.22f }, (Vector3){ -2.66f, 0.90f, 0.22f }, 0.010f, 0.010f, 5, false);
    AddTube(&body, (Vector3){ -2.66f, 0.90f, 0.22f }, (Vector3){ -2.66f, 0.90f, 0.13f }, 0.010f, 0.010f, 5, true);
    AddTube(&body, (Vector3){ 0.16f, 0.90f, -0.16f }, (Vector3){ 0.16f, 1.00f, -0.26f }, 0.007f, 0.007f, 5, true);
    AddRing(&body, (Vector3){ 0, 0.09f, 5.05f }, (Vector3){ 1, 0, 0 }, 0.035f, 0.008f, 10, 4);
    // The nose leg: fork, scissors and the damper that stops it from shaking.
    AddTube(&body, (Vector3){ 0, -0.72f, -1.59f }, (Vector3){ 0, -0.84f, -1.42f }, 0.014f, 0.014f, 5, false);
    AddTube(&body, (Vector3){ 0, -0.84f, -1.42f }, (Vector3){ 0, -0.97f, -1.60f }, 0.014f, 0.014f, 5, false);
    AddTube(&body, (Vector3){ -0.05f, -0.68f, -1.52f }, (Vector3){ 0.15f, -0.68f, -1.52f }, 0.018f, 0.018f, 6, true);
    for (int side = -1; side <= 1; side += 2) AddTube(&body, (Vector3){ 0.085f * (float)side, -0.95f, -1.62f }, (Vector3){ 0.085f * (float)side, -1.17f, -1.65f }, 0.014f, 0.014f, 5, false);
    Wing dorsal = { { 0.0f, 0.42f, 2.7f }, { 0.0f, 0.95f, 4.15f }, 1.6f, 0.4f, 0.05f, { 1, 0, 0 }, 0.0f, 0.0f };
    SetPaint(&body, orange, 0.5f);
    AddWing(&body, &dorsal, 1.0f);
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, (Vector3){ 0, -0.45f, -1.55f }, (Vector3){ 0, -1.12f, -1.65f }, 0.045f, 0.035f, 8, false);
    AddWheel(&body, (Vector3){ 0, -1.17f, -1.65f }, 0.18f, 0.13f);
    SetPaint(&body, orange, 0.5f);
    AddEllipsoid(&body, (Vector3){ 0, -1.08f, -1.56f }, (Vector3){ 0.10f, 0.15f, 0.38f }, 10, 14);
    // Exhaust, air sensor under the left wing, antennas and the light on the fin.
    SetPaint(&body, darkSteel, 0.4f);
    AddTube(&body, (Vector3){ 0.2f, -0.45f, -1.4f }, (Vector3){ 0.24f, -0.72f, -1.25f }, 0.05f, 0.05f, 8, true);
    SetPaint(&body, steel, 0.7f);
    AddTube(&body, (Vector3){ -3.6f, 1.00f, -0.05f }, (Vector3){ -3.6f, 0.90f, -0.30f }, 0.012f, 0.012f, 6, false);
    AddTube(&body, (Vector3){ -3.6f, 0.90f, -0.30f }, (Vector3){ -3.6f, 0.90f, -0.55f }, 0.012f, 0.008f, 6, true);
    AddAntenna((Vector3){ 0.18f, 0.98f, 1.10f }, 0.22f, 0.12f, ivory);
    AddAntenna((Vector3){ -0.18f, 0.98f, 1.10f }, 0.22f, 0.12f, ivory);
    SetPaint(&body, red, 0.8f);
    AddEllipsoid(&body, (Vector3){ 0, 1.87f, 5.10f }, (Vector3){ 0.04f, 0.06f, 0.06f }, 6, 8);
    // The cabin: two people in front of the bench, and the light in the cowling.
    static const Color lining = { 168, 160, 146, 255 }, leather = { 88, 66, 50, 255 };
    AddCabin(0.47f, -0.52f, 1.45f, -0.38f, 0.37f, lining);
    AddBulkhead(0.42f, -0.62f, -0.38f, 0.34f, cabin);
    AddBulkhead(0.35f, 1.88f, 0.0f, 0.60f, lining);
    AddDashboard((Vector3){ 0, 0.21f, -0.44f }, 0.40f, 0.27f, 6);
    for (int side = -1; side <= 1; side += 2) {
        Vector3 head = { 0.26f * (float)side, 0.72f, 0.20f };
        AddSeat(head, leather, false);
        AddPerson(head, HEADSET, side < 0 ? (Color){ 226, 228, 232, 255 } : (Color){ 58, 84, 122, 255 }, ink);
        SetPaint(&body, ink, 0.3f);
        AddTube(&body, (Vector3){ head.x, 0.22f, -0.44f }, (Vector3){ head.x, 0.24f, -0.17f }, 0.015f, 0.015f, 6, false);
        AddRing(&body, (Vector3){ head.x, 0.24f, -0.16f }, (Vector3){ 0, 0.2f, 1 }, 0.10f, 0.012f, 14, 5);
        AddSeat((Vector3){ head.x, 0.62f, 1.12f }, leather, false);
    }
    AddLandingLight((Vector3){ 0, -0.26f, -2.146f }, 0.075f);
    SetPaint(&body, darkSteel, 0.5f);
    for (int side = -1; side <= 1; side += 2) AddEllipsoid(&body, (Vector3){ 0.25f * (float)side, 0.02f, -2.05f }, (Vector3){ 0.10f, 0.08f, 0.05f }, 6, 10);
    AddLights(model, (Vector3){ 5.52f, 1.17f, 0.10f }, (Vector3){ 0.0f, 1.70f, 5.75f }, 0.04f);

    AddBlades(2, 0.95f, 0.20f, 0.14f, 32.0f, ink, orange, true);
    AddSpinner(0.17f, 0.30f, ivory);
    FinishPart(model, PART_PROPELLER, (Vector3){ 0, -0.05f, -2.20f }, (Vector3){ 0, 0, 1 }, 0.0f);
    model->discCenter = (Vector3){ 0, -0.05f, -2.26f };
    model->discRadius = 0.95f;
    SetWheels(model, (Vector3){ 0, -1.35f, -1.65f }, (Vector3){ 1.29f, -1.35f, 0.55f });
}

// --- Extra 300 -------------------------------------------------------------

static Paint PaintExtra(Vector3 p, float angle) {
    float side = fabsf(cosf(angle));
    if (IsOpening(p, angle, 0.24f, -0.55f, 1.30f)) return Hole();
    if (p.z < -1.98f && side < 0.9f && side > 0.25f && p.y > 0.0f) return Matte(ink);
    // A bold diagonal sweep from the nose to the tail.
    float sweep = p.y * 1.3f + 0.12f - p.z * 0.16f;
    if (p.z < -1.75f) return Glossy(red);
    if (sweep > 0.30f) return Glossy(red);
    if (sweep > 0.20f) return Glossy(ivory);
    return Glossy(navy);
}

// Rays that open toward the tips on top, and bars below for the judges of a display.
static Paint PaintExtraWing(Vector3 p, float angle) {
    float x = fabsf(p.x);
    if (angle < 0.0f) return Glossy(fmodf(x, 1.3f) < 0.65f ? navy : ivory);
    float ray = (p.z + 1.55f) / (x + 0.75f);
    if (x > 3.72f) return Glossy(red);
    if (ray > 0.92f) return Glossy(navy);
    if (ray > 0.78f) return Glossy(ivory);
    if (ray > 0.50f) return Glossy(red);
    if (ray > 0.41f) return Glossy(ivory);
    return Glossy(navy);
}

static Paint PaintExtraCanopy(Vector3 p, float angle) {
    if (sinf(angle) < -0.75f) return Hole();
    bool frame = (p.z > -0.36f && p.z < -0.29f) || sinf(angle) < 0.10f;
    return frame ? Glossy(red) : ClearGlass();
}

static void BuildExtra(AircraftModel *model) {
    static const Section hull[] = {
        { -2.12f, 0.02f, 0.22f, 0.22f, 0.24f, 2.0f }, { -1.98f, 0.0f, 0.42f, 0.34f, 0.40f, 2.4f },
        { -1.75f, 0.0f, 0.47f, 0.40f, 0.46f, 2.6f }, { -1.10f, 0.0f, 0.45f, 0.43f, 0.50f, 2.6f },
        { -0.40f, 0.0f, 0.42f, 0.46f, 0.50f, 2.4f }, { 0.40f, 0.02f, 0.40f, 0.48f, 0.46f, 2.4f },
        { 1.30f, 0.05f, 0.34f, 0.46f, 0.40f, 2.3f }, { 2.40f, 0.10f, 0.24f, 0.33f, 0.31f, 2.2f },
        { 3.60f, 0.15f, 0.13f, 0.20f, 0.20f, 2.1f }, { 4.45f, 0.18f, 0.04f, 0.10f, 0.10f, 2.0f },
    };
    static const Section canopy[] = {
        { -0.95f, 0.38f, 0.10f, 0.04f, 0.05f, 2.0f }, { -0.65f, 0.38f, 0.28f, 0.22f, 0.05f, 2.0f }, { -0.33f, 0.39f, 0.33f, 0.38f, 0.05f, 2.0f },
        { 0.20f, 0.41f, 0.345f, 0.48f, 0.05f, 2.0f }, { 0.80f, 0.42f, 0.32f, 0.43f, 0.05f, 2.0f }, { 1.40f, 0.42f, 0.23f, 0.25f, 0.05f, 2.0f }, { 1.85f, 0.42f, 0.06f, 0.05f, 0.04f, 2.0f },
    };
    static const float rings[] = { -1.12f, 1.95f, 3.05f };
    const Hull whole = { hull, COUNT_OF(hull) };
    AddLoft(&body, hull, COUNT_OF(hull), 32, PaintExtra);
    body.slices = 36;
    AddLoft(&body, canopy, COUNT_OF(canopy), 28, PaintExtraCanopy);
    SetPaint(&body, ink, 0.3f);
    AddHullRings(whole, rings, 1, -90.0f, 270.0f, 0.012f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -1.95f, 0.0f, -1.12f, 0.0f, 0.012f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -1.95f, PI, -1.12f, PI, 0.012f);

    for (int side = 0; side < 2; side++) {
        Wing wing = { { 0.25f, -0.10f, -0.62f }, { 4.00f, -0.04f, -0.32f }, 1.72f, 0.92f, 0.13f, { 0, 1, 0 }, 0.03f, 0.74f };
        Wing tail = { { 0.0f, 0.20f, 3.45f }, { 1.45f, 0.20f, 3.62f }, 1.02f, 0.70f, 0.09f, { 0, 1, 0 }, 0.06f, 0.55f };
        if (side == 1) { wing = MirrorWing(wing); tail = MirrorWing(tail); }
        float s = side == 0 ? 1.0f : -1.0f;
        AddPaintedWing(&body, &wing, 0.74f, 20, PaintExtraWing);
        // The engine breathes out through gills. Around them, the fasteners and the oil door.
        AddGrille(whole, s, -1.46f, -1.18f, -44.0f, -12.0f, 5, ink, red);
        AddGrille(whole, s, -1.42f, -1.20f, 26.0f, 44.0f, 4, ink, red);
        SetPaint(&body, steel, 0.6f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -1.90f, GetSideAngle(s, 5.0f), -1.16f, GetSideAngle(s, 5.0f), 8, 0.020f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -1.90f, GetSideAngle(s, -5.0f), -1.16f, GetSideAngle(s, -5.0f), 8, 0.020f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -1.09f, GetSideAngle(s, -80.0f), -1.09f, GetSideAngle(s, 80.0f), 18, 0.018f);
        SetPaint(&body, ink, 0.2f);
        if (s > 0.0f) AddHatch(whole, s, -1.72f, -1.50f, 48.0f, 72.0f, 0.010f, 3);
        AddHatch(whole, s, 1.96f, 2.40f, -48.0f, -18.0f, 0.010f, 5);
        AddHatch(whole, s, 3.10f, 3.42f, -40.0f, -8.0f, 0.010f, 4);
        AddWingPatch(&body, &wing, 1.0f, 0.015f, 0.34f, 0.11f, 0.72f);       // Where the pilot may step.
        AddWingDoor(&wing, 1.0f, 0.13f, 0.18f, 0.27f, 0.40f, 0.010f);
        AddWingDoor(&wing, -1.0f, 0.42f, 0.46f, 0.50f, 0.60f, 0.010f);
        SetPaint(&body, steel, 0.6f);
        AddWingRivets(&body, &wing, 1.0f, 0.14f, 0.20f, 0.26f, 0.20f, 8, 0.013f);
        AddWingRivets(&body, &wing, 1.0f, 0.14f, 0.38f, 0.26f, 0.38f, 8, 0.013f);
        for (int face = -1; face <= 1; face += 2) AddWingRivets(&body, &wing, (float)face, 0.020f, 0.04f, 0.020f, 0.72f, 14, 0.013f);
        // Brake line, step, and the cables of the rudder.
        SetPaint(&body, darkSteel, 0.5f);
        AddTube(&body, (Vector3){ s * 0.27f, -0.42f, -0.80f }, (Vector3){ s * 0.80f, -1.12f, -0.87f }, 0.008f, 0.008f, 4, false);
        AddTube(&body, (Vector3){ s * 0.13f, 0.16f, 3.30f }, (Vector3){ s * 0.10f, 0.22f, 4.35f }, 0.006f, 0.006f, 4, false);
        AddTube(&body, (Vector3){ s * 0.06f, -0.20f, 4.18f }, (Vector3){ s * 0.03f, 0.04f, 4.38f }, 0.007f, 0.007f, 4, false);
        surfaceLines = (SurfaceLines){ 7, 0.009f, { 40, 44, 56, 255 }, 0.0f, 0.0f };
        AddPaintedSurface(model, &wing, 0.12f, 0.96f, 0.74f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 28.0f, PaintExtraWing);
        SetPaint(&body, red, 0.6f);
        AddWing(&body, &tail, 0.55f);
        surfaceLines = (SurfaceLines){ 5, 0.009f, { 176, 172, 164, 255 }, s > 0.0f ? 0.12f : 0.0f, s > 0.0f ? 0.58f : 0.0f };
        AddSurface(model, &tail, 0.05f, 1.0f, 0.55f, PART_ELEVATOR, 28.0f, ivory, 0.6f);
        SetPaint(&body, ivory, 0.5f);
        AddTube(&body, (Vector3){ s * 0.25f, -0.42f, -0.85f }, (Vector3){ s * 0.82f, -1.16f, -0.92f }, 0.055f, 0.040f, 8, false);
        AddWheel(&body, (Vector3){ s * 0.86f, -1.235f, -0.92f }, 0.19f, 0.13f);
        SetPaint(&body, red, 0.6f);
        AddEllipsoid(&body, (Vector3){ s * 0.86f, -1.14f, -0.84f }, (Vector3){ 0.105f, 0.16f, 0.40f }, 10, 14);
        // Exhaust pipes, and the wire frame that the pilot lines up with the horizon.
        SetPaint(&body, darkSteel, 0.6f);
        AddTube(&body, (Vector3){ s * 0.16f, -0.44f, -1.35f }, (Vector3){ s * 0.17f, -0.56f, -1.02f }, 0.045f, 0.045f, 8, true);
        SetPaint(&body, steel, 0.6f);
        Vector3 center = { s * 4.10f, -0.04f, 0.10f }, corners[4] = { { 0, 0, -0.42f }, { 0, 0.42f, 0 }, { 0, 0, 0.42f }, { 0, -0.42f, 0 } };
        for (int i = 0; i < 4; i++) AddTube(&body, Vector3Add(center, corners[i]), Vector3Add(center, corners[(i + 1) % 4]), 0.010f, 0.010f, 5, false);
        AddTube(&body, Vector3Add(center, corners[0]), Vector3Add(center, corners[2]), 0.010f, 0.010f, 5, false);
        AddTube(&body, (Vector3){ s * 3.98f, -0.04f, 0.10f }, center, 0.012f, 0.012f, 5, false);
        SetPaint(&body, ivory, 0.4f);
        AddCenteredText(whole, s, "EXTRA 300", 2.35f, 0.0f, 0.16f);
        AddWicks(&tail, 0.55f, 0.90f, 2, 0.12f);
        SetPaint(&body, steel, 0.6f);
        AddDisc(&body, (Vector3){ s * 0.80f, 0.075f, -0.10f }, (Vector3){ 0, 1, 0 }, 0.035f, 12);        // Fuel cap.
        for (int i = 0; i < 3; i++) {       // Hinges of the aileron, and the plate that balances it.
            Vector3 hinge = GetWingPoint(&wing, 0.22f + 0.32f * (float)i, 0.75f);
            AddBox(&body, (Vector3){ hinge.x, hinge.y - 0.05f, hinge.z }, (Vector3){ 0.02f, 0.05f, 0.14f });
        }
        SetPaint(&body, red, 0.5f);
        AddBox(&body, (Vector3){ s * 2.35f, -0.24f, 0.22f }, (Vector3){ 0.24f, 0.012f, 0.24f });
        SetPaint(&body, darkSteel, 0.4f);
        AddBox(&body, (Vector3){ s * 2.35f, -0.16f, 0.32f }, (Vector3){ 0.02f, 0.16f, 0.05f });
    }
    Wing fin = { { 0.0f, 0.20f, 3.30f }, { 0.0f, 1.42f, 3.78f }, 1.15f, 0.72f, 0.09f, { 1, 0, 0 }, 0.08f, 0.45f };
    SetPaint(&body, navy, 0.6f);
    AddWing(&body, &fin, 0.45f);
    surfaceLines = (SurfaceLines){ 6, 0.009f, { 128, 26, 26, 255 }, 0.0f, 0.0f };
    AddSurface(model, &fin, 0.0f, 1.0f, 0.45f, PART_RUDDER, 30.0f, red, 0.6f);
    surfaceLines = (SurfaceLines){ 0 };
    // Latch and vent of the canopy, tank cap in front of it, the pipe of the smoke system and the antenna.
    SetPaint(&body, darkSteel, 0.6f);
    AddBox(&body, (Vector3){ -0.345f, 0.45f, 0.42f }, (Vector3){ 0.018f, 0.022f, 0.10f });
    for (int i = 0; i < 3; i++) AddBox(&body, (Vector3){ 0.345f, 0.45f, -0.10f + 0.52f * (float)i }, (Vector3){ 0.016f, 0.022f, 0.07f });
    AddTube(&body, (Vector3){ 0.05f, -0.44f, -1.05f }, (Vector3){ 0.05f, -0.55f, -0.60f }, 0.018f, 0.018f, 6, true);
    Vector3 up, cap = GetHullSkin(hull, COUNT_OF(hull), -0.98f, PI * 0.5f, &up);
    AddCap(cap, up, 0.045f, steel, red);
    AddAntenna((Vector3){ 0, 0.36f, 2.25f }, 0.20f, 0.10f, ivory);
    AddAntenna((Vector3){ 0, -0.42f, 1.10f }, -0.14f, 0.12f, navy);
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, (Vector3){ 0, 0.08f, 3.95f }, (Vector3){ 0, -0.36f, 4.18f }, 0.03f, 0.02f, 6, false);
    AddWheel(&body, (Vector3){ 0, -0.43f, 4.20f }, 0.09f, 0.06f);
    // Two seats in line. The pilot flies alone from the rear one.
    AddTub(whole, 0.24f, -0.55f, 1.30f, -0.22f);
    AddSeat((Vector3){ 0, 0.60f, 0.02f }, cloth, false);
    AddDashboard((Vector3){ 0, 0.38f, -0.46f }, 0.20f, 0.16f, 3);
    AddDashboard((Vector3){ 0, 0.40f, 0.40f }, 0.20f, 0.16f, 3);
    AddSeat((Vector3){ 0, 0.66f, 0.86f }, cloth, false);
    AddPerson((Vector3){ 0, 0.66f, 0.86f }, HEADSET, (Color){ 42, 54, 92, 255 }, ink);
    AddLights(model, (Vector3){ 4.02f, -0.04f, -0.12f }, (Vector3){ 0.0f, 1.28f, 4.51f }, 0.035f);
    AddBlades(3, 1.0f, 0.23f, 0.17f, 30.0f, ink, ivory, true);
    AddSpinner(0.21f, 0.38f, red);
    FinishPart(model, PART_PROPELLER, (Vector3){ 0, 0.02f, -2.22f }, (Vector3){ 0, 0, 1 }, 0.0f);
    model->discCenter = (Vector3){ 0, 0.02f, -2.30f };
    model->discRadius = 1.0f;
    SetWheels(model, (Vector3){ 0, -0.52f, 4.20f }, (Vector3){ 0.86f, -1.425f, -0.92f });
    model->exhausts[model->exhaustCount++] = (Vector3){ 0.16f, -0.58f, -0.98f };
}

// --- Spitfire --------------------------------------------------------------

static const Color camoGreen = { 78, 92, 62, 255 }, camoBrown = { 118, 96, 66, 255 }, camoSky = { 176, 194, 186, 255 };

static Color Camouflage(float x, float z) { return Noise2(x * 0.42f + 3.0f, z * 0.42f, 301U) > 0.0f ? camoGreen : camoBrown; }

static Paint PaintSpitfire(Vector3 p, float angle) {
    float side = fabsf(cosf(angle));
    if (IsOpening(p, angle, 0.23f, -0.02f, 0.90f)) return Hole();
    if (p.z < -1.82f && p.z > -2.95f && side > 0.80f && p.y > 0.06f && p.y < 0.20f) return Matte(darkSteel);
    if (p.z > 2.95f && p.z < 3.25f) return Matte(camoSky);
    if (sinf(angle) < -0.22f) return Matte(camoSky);
    return Matte(Camouflage(p.x + p.y, p.z));
}

static void AddRoundel(Vector3 center, Vector3 normal, float radius) {
    static const Color colors[3] = { { 36, 52, 104, 255 }, { 236, 232, 222, 255 }, { 176, 42, 36, 255 } };
    for (int i = 0; i < 3; i++) {
        SetPaint(&body, colors[i], 0.2f);
        AddDisc(&body, Vector3Add(center, Vector3Scale(normal, 0.006f * (float)i)), normal, radius * (1.0f - 0.32f * (float)i), 24);
    }
}

static Paint PaintSpitfireWing(Vector3 p, float angle) {
    if (angle < 0.0f) return Matte(camoSky);
    return Matte(Camouflage(p.x, p.z));
}

static Paint PaintSpitfireTail(Vector3 p, float angle) {
    (void)angle;
    // The three stripes of the fin.
    if (fabsf(p.x) < 0.10f && p.y > 0.72f && p.y < 1.18f && p.z > 4.42f && p.z < 4.93f) {
        if (p.z < 4.59f) return Matte((Color){ 176, 42, 36, 255 });
        if (p.z < 4.76f) return Matte((Color){ 236, 232, 222, 255 });
        return Matte((Color){ 36, 52, 104, 255 });
    }
    return Matte(Camouflage(p.x + p.y, p.z));
}

static Paint PaintSpitfireCanopy(Vector3 p, float angle) {
    float up = sinf(angle), side = fabsf(cosf(angle));
    if (up < -0.75f) return Hole();
    bool frame = up < 0.16f || (p.z > -0.05f && p.z < 0.02f) || (p.z > 0.86f && p.z < 0.93f) || p.z > 1.48f;
    if (p.z < -0.05f && side > 0.34f && side < 0.44f) frame = true;     // The flat windshield.
    if (p.z > 0.02f && p.z < 0.86f && side < 0.035f) frame = true;
    return frame ? Matte(camoGreen) : ClearGlass();
}

static Paint PaintRadiator(Vector3 p, float angle) {
    (void)angle;
    return Matte(p.z < 0.0f ? darkSteel : camoSky);
}

static void BuildSpitfire(AircraftModel *model) {
    static const Section hull[] = {
        { -3.10f, 0.05f, 0.36f, 0.36f, 0.38f, 2.0f }, { -2.95f, 0.05f, 0.40f, 0.40f, 0.44f, 2.1f },
        { -2.35f, 0.05f, 0.43f, 0.44f, 0.52f, 2.2f }, { -1.60f, 0.05f, 0.45f, 0.46f, 0.58f, 2.2f },
        { -0.80f, 0.05f, 0.46f, 0.48f, 0.62f, 2.2f }, { -0.10f, 0.06f, 0.46f, 0.52f, 0.62f, 2.2f },
        { 0.70f, 0.08f, 0.44f, 0.60f, 0.58f, 2.2f }, { 1.50f, 0.12f, 0.40f, 0.56f, 0.52f, 2.1f },
        { 2.95f, 0.18f, 0.28f, 0.38f, 0.38f, 2.1f }, { 3.25f, 0.19f, 0.25f, 0.34f, 0.35f, 2.1f },
        { 4.40f, 0.24f, 0.15f, 0.22f, 0.22f, 2.0f }, { 5.55f, 0.28f, 0.03f, 0.08f, 0.08f, 2.0f },
    };
    static const Section canopy[] = {
        { -0.42f, 0.54f, 0.16f, 0.04f, 0.05f, 2.0f }, { -0.02f, 0.56f, 0.29f, 0.40f, 0.05f, 2.0f }, { 0.35f, 0.58f, 0.32f, 0.47f, 0.05f, 2.0f },
        { 0.88f, 0.60f, 0.30f, 0.40f, 0.05f, 2.0f }, { 1.48f, 0.62f, 0.20f, 0.18f, 0.05f, 2.0f }, { 1.95f, 0.62f, 0.05f, 0.04f, 0.04f, 2.0f },
    };
    static const Section radiator[] = {
        { -0.02f, 0.0f, 0.27f, 0.11f, 0.11f, 5.0f }, { 0.02f, 0.0f, 0.30f, 0.13f, 0.13f, 5.0f }, { 0.55f, 0.02f, 0.30f, 0.13f, 0.14f, 5.0f }, { 1.10f, 0.05f, 0.28f, 0.06f, 0.08f, 5.0f },
    };
    static const Section scoop[] = {
        { -0.02f, 0.0f, 0.08f, 0.06f, 0.07f, 2.4f }, { 0.02f, 0.0f, 0.10f, 0.08f, 0.09f, 2.4f }, { 0.6f, 0.04f, 0.10f, 0.08f, 0.09f, 2.4f }, { 1.2f, 0.10f, 0.05f, 0.04f, 0.04f, 2.2f },
    };
    static const Color seam = { 58, 62, 46, 255 };
    static const float rings[] = { -1.62f, -0.62f, 1.72f, 2.45f, 3.95f };
    const Hull whole = { hull, COUNT_OF(hull) };
    AddLoft(&body, hull, COUNT_OF(hull), 32, PaintSpitfire);
    body.slices = 40;
    AddLoft(&body, canopy, COUNT_OF(canopy), 28, PaintSpitfireCanopy);
    body.slices = 12;
    AddPod((Vector3){ 0, -0.52f, -1.55f }, scoop, COUNT_OF(scoop), PaintRadiator);
    SetPaint(&body, seam, 0.2f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.012f);
    for (int side = -1; side <= 1; side += 2) AddHullSeam(&body, hull, COUNT_OF(hull), -2.95f, GetSideAngle((float)side, 28.0f), -0.62f, GetSideAngle((float)side, 28.0f), 0.012f);
    AddDoor(whole, -1.0f, 0.10f, 0.72f, 10.0f, 52.0f, 0.012f);
    static const Color rivet = { 66, 72, 54, 255 };
    SetPaint(&body, rivet, 0.3f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -90.0f, 264.0f, 40, 0.035f, 0.013f);
    static const float frames[] = { 1.05f, 2.08f, 2.82f, 3.20f, 3.58f, 4.30f };
    for (int i = 0; i < COUNT_OF(frames); i++) AddHullRivets(&body, hull, COUNT_OF(hull), frames[i], -PI * 0.5f, frames[i], PI * 1.45f, 38, 0.012f);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        for (int i = 0; i < 4; i++) AddHullRivets(&body, hull, COUNT_OF(hull), i < 2 ? -0.55f : 1.05f, GetSideAngle(s, -50.0f + 30.0f * (float)i), 5.0f, GetSideAngle(s, -50.0f + 30.0f * (float)i), 56, 0.012f);
        // Panels of the engine: turn buttons along their edges.
        SetPaint(&body, seam, 0.2f);
        AddHullSeam(&body, hull, COUNT_OF(hull), -2.95f, GetSideAngle(s, -22.0f), -0.62f, GetSideAngle(s, -22.0f), 0.012f);
        AddHatch(whole, s, -1.42f, -1.05f, -12.0f, 14.0f, 0.010f, 4);
        AddHatch(whole, s, 1.76f, 2.10f, -38.0f, -14.0f, 0.010f, 4);
        SetPaint(&body, steel, 0.6f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -2.88f, GetSideAngle(s, 32.0f), -0.68f, GetSideAngle(s, 32.0f), 16, 0.020f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -2.88f, GetSideAngle(s, -26.0f), -0.68f, GetSideAngle(s, -26.0f), 16, 0.020f);
        SetPaint(&body, rivet, 0.3f);
    }
    // Tank cap in front of the glass, the crowbar on the door and the lamp behind the mast.
    Vector3 up, cap = GetHullSkin(hull, COUNT_OF(hull), -0.50f, PI * 0.5f, &up);
    AddCap(cap, up, 0.075f, darkSteel, (Color){ 176, 42, 36, 255 });
    SetPaint(&body, (Color){ 188, 42, 36, 255 }, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 0.20f, GetSideAngle(-1.0f, 40.0f), 0.60f, GetSideAngle(-1.0f, 40.0f), 0.022f);
    SetPaint(&body, (Color){ 214, 220, 224, 255 }, 0.9f);
    AddEllipsoid(&body, (Vector3){ 0, 0.62f, 2.12f }, (Vector3){ 0.040f, 0.035f, 0.055f }, 5, 8);
    // Mirror, aerial mast and its wire.
    SetPaint(&body, ink, 0.4f);
    AddEllipsoid(&body, (Vector3){ 0, 1.03f, -0.08f }, (Vector3){ 0.09f, 0.045f, 0.03f }, 6, 10);
    AddTube(&body, (Vector3){ 0, 0.95f, -0.02f }, (Vector3){ 0, 1.01f, -0.07f }, 0.012f, 0.012f, 5, false);
    AddTube(&body, (Vector3){ 0, 0.64f, 1.72f }, (Vector3){ 0, 1.22f, 1.80f }, 0.025f, 0.012f, 6, false);
    AddTube(&body, (Vector3){ 0, 1.20f, 1.80f }, (Vector3){ 0, 1.42f, 5.10f }, 0.005f, 0.005f, 4, false);

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        // The famous elliptical wing, in strips that get shorter toward the tip.
        enum { STRIPS = 13 };
        for (int i = 0; i < STRIPS; i++) {
            float t0 = i < 9 ? (float)i / 10.0f : 0.9f + 0.1f * sinf((float)(i - 9) / 4.0f * PI * 0.5f);
            float t1 = i < 8 ? (float)(i + 1) / 10.0f : (i == 8 ? 0.9f : 0.9f + 0.1f * sinf((float)(i - 8) / 4.0f * PI * 0.5f));
            float c0 = 2.52f * sqrtf(1.0f - t0 * t0 * 0.995f), c1 = 2.52f * sqrtf(1.0f - t1 * t1 * 0.995f);
            Wing strip = { { s * (0.25f + 5.35f * t0), -0.34f + 0.62f * t0, -0.42f - c0 * 0.30f }, { s * (0.25f + 5.35f * t1), -0.34f + 0.62f * t1, -0.42f - c1 * 0.30f },
                           c0, c1, 0.115f, { 0, 1, 0 }, 0.0f, 0.0f };
            bool aileron = i >= 6 && i < 9;
            AddPaintedWing(&body, &strip, aileron ? 0.78f : 1.0f, 2, PaintSpitfireWing);
            if (aileron) AddPaintedSurface(model, &strip, 0.0f, 1.0f, 0.78f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 22.0f, PaintSpitfireWing);
            SetPaint(&body, seam, 0.2f);
            if (i == 1 || i == 3 || i == 5 || i == 8) for (int face = -1; face <= 1; face += 2) AddWingSeam(&body, &strip, (float)face, 1.0f, 0.03f, 1.0f, aileron ? 0.76f : 0.96f, 0.012f);
            if (i < 9) AddWingSeam(&body, &strip, 1.0f, 0.0f, 0.20f, 1.0f, 0.20f, 0.012f);
            // Covers of the guns with their screws, holes for the spent cartridges, and the lines of the walkway.
            if (i == 3 || i == 5 || i == 6) {
                AddWingDoor(&strip, 1.0f, 0.12f, 0.27f, 0.90f, 0.50f, 0.010f);
                for (int k = 0; k < 2; k++) AddWingRivets(&body, &strip, 1.0f, 0.18f, 0.30f + 0.17f * (float)k, 0.84f, 0.30f + 0.17f * (float)k, 7, 0.018f);
                AddWingDoor(&strip, -1.0f, 0.12f, 0.27f, 0.90f, 0.50f, 0.010f);
                SetPaint(&body, ink, 0.1f);
                for (int k = 0; k < 2; k++) AddWingPatch(&body, &strip, -1.0f, 0.30f + 0.30f * (float)k, 0.53f, 0.38f + 0.30f * (float)k, 0.575f);
            }
            SetPaint(&body, rivet, 0.3f);
            if (i < 9) {
                static const float spars[] = { 0.10f, 0.23f, 0.52f, 0.68f };
                AddSparRivets(&strip, spars, COUNT_OF(spars), 0.04f, 0.96f, 8, 0.012f);
                for (int face = -1; face <= 1; face += 2) AddWingRivets(&body, &strip, (float)face, 0.5f, 0.05f, 0.5f, aileron ? 0.74f : 0.94f, 20, 0.012f);
            }
            SetPaint(&body, ink, 0.2f);
            if (i < 3) AddWingSeam(&body, &strip, 1.0f, 0.0f, 0.77f, 1.0f, 0.77f, 0.030f);
            if (i == 1) AddWingWell(model, &strip, -0.9f, 0.18f, 0.6f, 0.58f);
            if (i == 2) AddWingWell(model, &strip, -0.4f, 0.24f, 0.9f, 0.40f);
        }
        // The bulge over the breech of the cannon.
        SetPaint(&body, Camouflage(2.3f * s, -0.4f), 0.22f);
        AddEllipsoid(&body, (Vector3){ s * 2.30f, 0.06f, -0.42f }, (Vector3){ 0.10f, 0.045f, 0.42f }, 6, 12);
        AddRoundel((Vector3){ s * 3.95f, 0.245f, -0.10f }, (Vector3){ -s * 0.115f, 0.99f, 0.0f }, 0.52f);
        AddRoundel((Vector3){ s * 0.375f, 0.22f, 2.20f }, (Vector3){ s, 0.06f, 0.10f }, 0.30f);
        SetPaint(&body, camoSky, 0.2f);
        AddCenteredText(whole, s, "DW", 1.38f, 0.02f, 0.38f);
        AddCenteredText(whole, s, "K", 2.72f, 0.05f, 0.34f);
        SetPaint(&body, ink, 0.2f);
        AddCenteredText(whole, s, "MK508", 3.82f, 0.18f, 0.13f);
        // Radiator, cannon, machine guns and exhaust stubs.
        body.slices = 12;
        AddPod((Vector3){ s * 1.75f, -0.32f, -0.12f }, radiator, COUNT_OF(radiator), PaintRadiator);
        SetPaint(&body, darkSteel, 0.5f);
        AddTube(&body, (Vector3){ s * 2.30f, -0.08f, -1.0f }, (Vector3){ s * 2.30f, -0.08f, -1.55f }, 0.055f, 0.045f, 8, true);
        AddTube(&body, (Vector3){ s * 2.30f, -0.08f, -1.55f }, (Vector3){ s * 2.30f, -0.08f, -2.00f }, 0.028f, 0.028f, 8, true);
        SetPaint(&body, (Color){ 176, 42, 36, 255 }, 0.2f);
        for (int g = 0; g < 2; g++) AddDisc(&body, (Vector3){ s * (3.25f + 0.32f * (float)g), 0.010f + 0.036f * (float)g, -1.09f + 0.055f * (float)g }, (Vector3){ 0, 0, -1 }, 0.045f, 10);
        SetPaint(&body, (Color){ 96, 78, 66, 255 }, 0.5f);
        for (int e = 0; e < 6; e++) AddTube(&body, (Vector3){ s * 0.38f, 0.17f, -2.88f + 0.19f * (float)e }, (Vector3){ s * 0.53f, 0.14f, -2.76f + 0.19f * (float)e }, 0.050f, 0.040f, 8, true);

        Wing tail = { { 0.0f, 0.34f, 4.05f }, { s * 1.60f, 0.34f, 4.40f }, 1.18f, 0.72f, 0.08f, { 0, 1, 0 }, 0.42f, 0.58f };
        AddPaintedWing(&body, &tail, 0.58f, 4, PaintSpitfireWing);
        SetPaint(&body, rivet, 0.3f);
        static const float tailSpars[] = { 0.14f, 0.52f };
        AddSparRivets(&tail, tailSpars, COUNT_OF(tailSpars), 0.10f, 0.60f, 18, 0.012f);
        surfaceLines = (SurfaceLines){ 8, 0.010f, seam, 0.10f, 0.42f };
        AddPaintedSurface(model, &tail, 0.05f, 1.0f, 0.58f, PART_ELEVATOR, 24.0f, PaintSpitfireWing);
        surfaceLines = (SurfaceLines){ 0 };
        AddRetractableLeg(model, (Leg){ { s * 0.95f, -0.30f, -0.95f }, { s * 0.92f, -1.63f, -1.18f }, 0.30f, 0.18f, 1, { 0, 0, 1 }, s * 86.0f, camoSky, rubber });
    }
    Wing fin = { { 0.0f, 0.30f, 3.95f }, { 0.0f, 1.48f, 4.55f }, 1.50f, 0.85f, 0.08f, { 1, 0, 0 }, 0.45f, 0.52f };
    AddPaintedWing(&body, &fin, 0.52f, 10, PaintSpitfireTail);
    surfaceLines = (SurfaceLines){ 9, 0.010f, seam, 0.18f, 0.55f };
    AddPaintedSurface(model, &fin, 0.0f, 1.0f, 0.52f, PART_RUDDER, 26.0f, PaintSpitfireTail);
    surfaceLines = (SurfaceLines){ 0 };
    SetPaint(&body, steel, 0.5f);
    AddTube(&body, (Vector3){ 0, 0.10f, 4.75f }, (Vector3){ 0, -0.42f, 4.95f }, 0.035f, 0.03f, 6, false);
    AddWheel(&body, (Vector3){ 0, -0.52f, 4.97f }, 0.13f, 0.09f);
    AddTub(whole, 0.23f, -0.02f, 0.90f, -0.02f);
    AddDashboard((Vector3){ 0, 0.56f, 0.06f }, 0.20f, 0.16f, 3);
    AddSeat((Vector3){ 0, 0.85f, 0.50f }, camoGreen, false);
    AddPerson((Vector3){ 0, 0.85f, 0.50f }, LEATHER_CAP, (Color){ 92, 104, 124, 255 }, (Color){ 84, 56, 38, 255 });
    SetPaint(&body, darkSteel, 0.5f);
    AddTube(&body, (Vector3){ 0, 0.64f, 0.10f }, (Vector3){ 0, 0.74f, 0.10f }, 0.022f, 0.030f, 8, true);        // Gunsight.
    AddTube(&body, (Vector3){ -4.75f, 0.10f, -0.62f }, (Vector3){ -4.75f, 0.02f, -0.62f }, 0.014f, 0.014f, 6, false);
    AddTube(&body, (Vector3){ -4.75f, 0.02f, -0.60f }, (Vector3){ -4.75f, 0.02f, -1.12f }, 0.014f, 0.009f, 6, true);
    AddLights(model, (Vector3){ 5.55f, 0.28f, -0.36f }, (Vector3){ 0.0f, 0.30f, 5.60f }, 0.05f);
    AddBlades(4, 1.60f, 0.33f, 0.20f, 36.0f, ink, (Color){ 226, 178, 58, 255 }, true);
    AddSpinner(0.37f, 0.72f, camoSky);
    FinishPart(model, PART_PROPELLER, (Vector3){ 0, 0.05f, -3.16f }, (Vector3){ 0, 0, 1 }, 0.0f);
    model->discCenter = (Vector3){ 0, 0.05f, -3.30f };
    model->discRadius = 1.6f;
    SetWheels(model, (Vector3){ 0, -0.65f, 4.97f }, (Vector3){ 0.92f, -1.93f, -1.18f });
    model->exhausts[model->exhaustCount++] = (Vector3){ 0.55f, 0.14f, -2.2f };
    model->exhausts[model->exhaustCount++] = (Vector3){ -0.55f, 0.14f, -2.2f };
}

// --- F-16 ------------------------------------------------------------------

static const Color jetGray = { 128, 138, 148, 255 }, jetDark = { 92, 101, 112, 255 }, jetLight = { 168, 176, 184, 255 };

static Paint PaintF16(Vector3 p, float angle) {
    if (p.z < -6.85f) return Matte(darkSteel);
    if (IsOpening(p, angle, 0.30f, -5.05f, -3.00f)) return Hole();
    if (sinf(angle) < -0.15f) return Matte(jetLight);
    return Matte(p.z < 2.0f ? jetDark : jetGray);
}

static Paint PaintIntake(Vector3 p, float angle) {
    (void)angle;
    return Matte(p.z < -3.03f ? jetGray : jetLight);
}

static Paint PaintF16Canopy(Vector3 p, float angle) {
    if (sinf(angle) < -0.75f) return Hole();
    bool frame = sinf(angle) < 0.10f || (p.z > -2.98f && p.z < -2.86f) || p.z > -2.20f;
    if (frame) return Matte(jetDark);
    return (Paint){ { 124, 96, 44, 88 }, 1.0f, 0.0f };      // Gold tint.
}

static void BuildF16(AircraftModel *model) {
    static const Section hull[] = {
        { -8.30f, 0.16f, 0.02f, 0.02f, 0.02f, 2.0f }, { -7.60f, 0.17f, 0.17f, 0.17f, 0.17f, 2.0f },
        { -6.80f, 0.19f, 0.33f, 0.31f, 0.31f, 2.0f }, { -5.80f, 0.20f, 0.47f, 0.43f, 0.42f, 2.1f },
        { -4.80f, 0.20f, 0.56f, 0.52f, 0.50f, 2.2f }, { -3.60f, 0.20f, 0.66f, 0.60f, 0.55f, 2.2f },
        { -2.20f, 0.18f, 0.84f, 0.64f, 0.66f, 2.4f }, { -0.60f, 0.12f, 1.00f, 0.62f, 0.80f, 2.6f },
        { 1.60f, 0.08f, 1.00f, 0.62f, 0.80f, 2.6f }, { 3.60f, 0.06f, 0.86f, 0.62f, 0.74f, 2.3f },
        { 5.00f, 0.05f, 0.67f, 0.60f, 0.64f, 2.0f }, { 5.95f, 0.05f, 0.58f, 0.56f, 0.56f, 2.0f },
    };
    static const Section intake[] = {
        { -3.12f, -0.62f, 0.64f, 0.24f, 0.36f, 2.6f }, { -3.00f, -0.62f, 0.70f, 0.28f, 0.41f, 2.6f },
        { -1.80f, -0.56f, 0.76f, 0.30f, 0.45f, 2.7f }, { 0.20f, -0.42f, 0.80f, 0.30f, 0.46f, 2.8f },
        { 2.40f, -0.25f, 0.62f, 0.30f, 0.42f, 2.4f },
    };
    static const Section throat[] = { { -3.115f, -0.62f, 0.635f, 0.235f, 0.355f, 2.6f }, { -3.05f, -0.62f, 0.60f, 0.21f, 0.33f, 2.6f }, { -2.2f, -0.56f, 0.40f, 0.18f, 0.28f, 2.2f } };
    static const Section canopy[] = {
        { -5.75f, 0.54f, 0.06f, 0.03f, 0.06f, 2.0f }, { -5.30f, 0.55f, 0.29f, 0.25f, 0.06f, 2.0f }, { -4.60f, 0.58f, 0.42f, 0.50f, 0.06f, 2.0f },
        { -3.80f, 0.62f, 0.46f, 0.59f, 0.06f, 2.0f }, { -2.92f, 0.68f, 0.42f, 0.49f, 0.06f, 2.0f }, { -2.20f, 0.72f, 0.33f, 0.32f, 0.06f, 2.0f }, { -0.90f, 0.70f, 0.08f, 0.08f, 0.06f, 2.0f },
    };
    static const Section tank[] = {
        { -2.1f, 0.0f, 0.02f, 0.02f, 0.02f, 2.0f }, { -1.5f, 0.0f, 0.20f, 0.20f, 0.20f, 2.0f }, { -0.7f, 0.0f, 0.31f, 0.31f, 0.31f, 2.0f },
        { 0.9f, 0.0f, 0.31f, 0.31f, 0.31f, 2.0f }, { 2.0f, 0.0f, 0.15f, 0.15f, 0.15f, 2.0f }, { 2.6f, 0.0f, 0.03f, 0.03f, 0.03f, 2.0f },
    };
    static const Color seam = { 78, 86, 96, 255 };
    static const float rings[] = { -6.85f, -5.55f, -1.55f, 0.35f, 2.25f, 4.10f, 5.30f }, joints[] = { 0.24f, 0.50f, 0.74f };
    const Hull whole = { hull, COUNT_OF(hull) };
    body.slices = 56;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintF16);
    body.slices = 24;
    body.openEnds = true;
    AddLoft(&body, intake, COUNT_OF(intake), 28, PaintIntake);
    body.openEnds = false;
    // The dark throat of the intake, seen from the front.
    for (int i = 0; i < 24; i++) {
        float a0 = (float)i / 24.0f * 2.0f * PI, a1 = (float)(i + 1) / 24.0f * 2.0f * PI;
        for (int k = 0; k < 2; k++) {
            Vector3 a = GetHullPoint(throat, 3, throat[k].z, a0), b = GetHullPoint(throat, 3, throat[k].z, a1), c = GetHullPoint(throat, 3, throat[k + 1].z, a1), d = GetHullPoint(throat, 3, throat[k + 1].z, a0);
            SetPaint(&body, k == 0 ? (Color){ 96, 102, 110, 255 } : (Color){ 44, 47, 52, 255 }, 0.2f);
            AddQuad(&body, a, b, c, d, (Vector3){ -cosf(a0), -sinf(a0), -0.2f });
        }
        SetPaint(&body, ink, 0.1f);
        AddTriangle(&body, (Vector3){ 0, throat[2].y, throat[2].z }, GetHullPoint(throat, 3, throat[2].z, a0), GetHullPoint(throat, 3, throat[2].z, a1), (Vector3){ 0, 0, -1 }, (Vector3){ 0, 0, -1 }, (Vector3){ 0, 0, -1 });
    }
    body.slices = 44;
    AddLoft(&body, canopy, COUNT_OF(canopy), 28, PaintF16Canopy);
    SetPaint(&body, seam, 0.2f);
    AddHullRings(whole, rings, COUNT_OF(rings), -20.0f, 200.0f, 0.022f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -0.6f, 60.0f * DEG2RAD, 5.3f, 60.0f * DEG2RAD, 0.022f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -0.6f, 120.0f * DEG2RAD, 5.3f, 120.0f * DEG2RAD, 0.022f);
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, (Vector3){ 0, 0.16f, -8.25f }, (Vector3){ 0, 0.16f, -8.95f }, 0.022f, 0.010f, 8, true);
    AddNozzle((Vector3){ 0, 0.05f, 5.92f }, 0.57f, 0.43f, 0.74f, 18);
    static const Color screw = { 74, 82, 92, 255 };
    SetPaint(&body, screw, 0.3f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -10.0f, 190.0f, 26, 0.055f, 0.022f);
    // The wall between the hull and the intake, which keeps the slow air of the skin out.
    SetPaint(&body, jetDark, 0.3f);
    AddBox(&body, (Vector3){ 0, -0.335f, -2.95f }, (Vector3){ 1.02f, 0.030f, 0.70f });
    AddBox(&body, (Vector3){ 0, -0.375f, -2.50f }, (Vector3){ 0.10f, 0.10f, 1.10f });
    static const Hull chin = { intake, COUNT_OF(intake) };
    SetPaint(&body, seam, 0.2f);
    AddDoor(chin, 1.0f, -2.75f, -2.05f, -40.0f, -8.0f, 0.016f);
    AddDoor(chin, -1.0f, -2.75f, -2.05f, -40.0f, -8.0f, 0.016f);
    AddHullSeam(&body, intake, COUNT_OF(intake), -2.98f, PI, -2.98f, 2.0f * PI, 0.020f);
    AddHullSeam(&body, intake, COUNT_OF(intake), -1.10f, PI, -1.10f, 2.0f * PI, 0.020f);
    AddHullSeam(&body, intake, COUNT_OF(intake), 0.60f, PI, 0.60f, 2.0f * PI, 0.020f);
    AddWell(model, chin, -2.40f, -1.55f, 252.0f, 288.0f);
    AddWell(model, chin, 0.55f, 1.55f, 196.0f, 246.0f);
    AddWell(model, chin, 0.55f, 1.55f, 294.0f, 344.0f);
    // The gun, on the left shoulder, and the slots that let its gas out.
    AddGrille(whole, -1.0f, -2.36f, -1.86f, 22.0f, 38.0f, 6, ink, jetDark);
    // The doors of the refueling mouth, the grilles of the cooling air and the tank cap.
    SetPaint(&body, seam, 0.2f);
    AddDoor(whole, 1.0f, 0.52f, 1.22f, 78.0f, 90.0f, 0.018f);
    AddDoor(whole, -1.0f, 0.52f, 1.22f, 78.0f, 90.0f, 0.018f);
    SetPaint(&body, ink, 0.3f);
    AddEllipsoid(&body, (Vector3){ -0.70f, 0.46f, -2.75f }, (Vector3){ 0.06f, 0.07f, 0.34f }, 6, 10);

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        Wing strake = { { s * 0.35f, 0.22f, -4.60f }, { s * 1.15f, 0.12f, -1.55f }, 4.4f, 1.6f, 0.02f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing wing = { { s * 0.85f, 0.10f, -1.60f }, { s * 4.72f, 0.05f, 1.30f }, 4.60f, 1.35f, 0.045f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing tail = { { s * 0.75f, 0.0f, 4.10f }, { s * 2.85f, -0.30f, 5.55f }, 2.30f, 0.90f, 0.045f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing ventral = { { s * 0.55f, -0.45f, 3.40f }, { s * 0.92f, -1.15f, 3.95f }, 1.50f, 0.85f, 0.05f, { s * 0.88f, 0.47f, 0 }, 0.0f, 0.0f };
        SetPaint(&body, jetDark, 0.3f);
        AddWing(&body, &strake, 1.0f);
        SetPaint(&body, jetGray, 0.3f);
        AddWing(&body, &wing, 0.80f);
        AddWing(&body, &ventral, 1.0f);
        SetPaint(&body, seam, 0.2f);
        AddWingJoints(&wing, joints, COUNT_OF(joints), 0.78f, 0.022f);
        // Hatches of the electronics, and the leading edge that droops by itself.
        AddHatch(whole, s, -6.55f, -5.75f, -8.0f, 34.0f, 0.016f, 6);
        AddHatch(whole, s, -5.45f, -4.75f, -30.0f, -2.0f, 0.016f, 5);
        AddHatch(whole, s, -4.62f, -3.85f, -34.0f, -8.0f, 0.016f, 5);
        AddHatch(whole, s, -1.35f, -0.45f, 28.0f, 52.0f, 0.016f, 6);
        AddHatch(whole, s, 2.45f, 3.25f, 26.0f, 52.0f, 0.016f, 5);
        AddHatch(whole, s, 4.25f, 5.05f, 24.0f, 50.0f, 0.016f, 5);
        for (int face = -1; face <= 1; face += 2) {
            AddWingSeam(&body, &wing, (float)face, 0.02f, 0.115f, 0.98f, 0.20f, 0.030f);
            AddWingRivets(&body, &wing, (float)face, 0.06f, 0.36f, 0.96f, 0.36f, 26, 0.022f);
            AddWingRivets(&body, &wing, (float)face, 0.06f, 0.60f, 0.96f, 0.60f, 26, 0.022f);
            AddWingRivets(&body, &wing, (float)face, 0.06f, 0.77f, 0.96f, 0.77f, 26, 0.022f);
        }
        AddWingDoor(&wing, -1.0f, 0.10f, 0.42f, 0.18f, 0.54f, 0.016f);
        AddWingDoor(&wing, -1.0f, 0.56f, 0.44f, 0.66f, 0.54f, 0.016f);
        AddWingSeam(&body, &strake, 1.0f, 0.55f, 0.06f, 0.95f, 0.10f, 0.018f);
        AddWingSeam(&body, &strake, 1.0f, 0.30f, 0.45f, 0.95f, 0.30f, 0.018f);
        AddWingSeam(&body, &strake, 1.0f, 0.30f, 0.72f, 0.95f, 0.72f, 0.018f);
        SetPaint(&body, jetDark, 0.35f);
        for (int i = 0; i < 3; i++) {       // Covers of the flaperon hinges.
            Vector3 hinge = GetWingPoint(&wing, 0.14f + 0.25f * (float)i, 0.80f);
            AddEllipsoid(&body, (Vector3){ hinge.x, hinge.y - 0.045f, hinge.z }, (Vector3){ 0.035f, 0.045f, 0.26f }, 6, 8);
        }
        SetPaint(&body, seam, 0.2f);
        SetPaint(&body, (Color){ 214, 206, 150, 255 }, 0.3f);     // Strips that glow for close formations.
        AddHullSeam(&body, hull, COUNT_OF(hull), -4.5f, GetSideAngle(s, 4.0f), -3.7f, GetSideAngle(s, 4.0f), 0.07f);
        AddSurface(model, &wing, 0.06f, 0.70f, 0.80f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 20.0f, jetDark, 0.3f);
        surfaceLines = (SurfaceLines){ 4, 0.020f, seam, 0.0f, 0.0f };
        AddSurface(model, &tail, 0.0f, 1.0f, 0.02f, PART_ELEVATOR, 16.0f, jetGray, 0.3f);
        surfaceLines = (SurfaceLines){ 0 };
        // Fuselage shelves beside the nozzle, which hold the air brakes.
        SetPaint(&body, jetGray, 0.3f);
        AddBox(&body, (Vector3){ s * 0.72f, 0.0f, 4.85f }, (Vector3){ 0.42f, 0.13f, 2.5f });
        for (int face = -1; face <= 1; face += 2) {
            float f = (float)face;
            SetPaint(&body, jetDark, 0.3f);
            AddBox(&body, (Vector3){ s * 0.74f, f * 0.068f, 5.62f }, (Vector3){ 0.34f, 0.012f, 0.90f });
            SetPaint(&body, seam, 0.2f);
            for (int i = 0; i < 4; i++) AddBox(&body, (Vector3){ s * 0.74f, f * 0.078f, 5.30f + 0.21f * (float)i }, (Vector3){ 0.32f, 0.010f, 0.020f });
        }
        SetPaint(&body, steel, 0.6f);       // The hinge of the brakes, and the box that throws flares.
        AddTube(&body, (Vector3){ s * 0.54f, 0.0f, 5.14f }, (Vector3){ s * 0.94f, 0.0f, 5.14f }, 0.085f, 0.085f, 8, true);
        SetPaint(&body, ink, 0.2f);
        for (int i = 0; i < 8; i++) AddBox(&body, (Vector3){ s * (0.62f + 0.07f * (float)(i % 4)), -0.068f, 4.30f + 0.09f * (float)(i / 4) }, (Vector3){ 0.050f, 0.012f, 0.065f });
        // Fuel tank and its pylon.
        SetPaint(&body, jetLight, 0.35f);
        AddPod((Vector3){ s * 1.95f, -0.72f, 0.75f }, tank, COUNT_OF(tank), NULL);
        SetPaint(&body, seam, 0.2f);
        body.transform = MatrixTranslate(s * 1.95f, -0.72f, 0.75f);
        for (int i = 0; i < 3; i++) AddHullSeam(&body, tank, COUNT_OF(tank), -0.75f + 0.85f * (float)i, 0.0f, -0.75f + 0.85f * (float)i, 2.0f * PI, 0.018f);
        for (int i = 0; i < 3; i++) AddHullRivets(&body, tank, COUNT_OF(tank), -0.70f + 0.85f * (float)i, 0.0f, -0.70f + 0.85f * (float)i, 6.0f, 18, 0.016f);
        body.transform = MatrixIdentity();
        for (int f = 0; f < 3; f++) {       // Small fins on the tail of the tank.
            float a = (f == 0 ? 0.0f : f == 1 ? 180.0f : 270.0f) * DEG2RAD;
            Vector3 out = { cosf(a), sinf(a), 0.0f };
            Wing blade = { { s * 1.95f + out.x * 0.08f, -0.72f + out.y * 0.08f, 2.62f }, { s * 1.95f + out.x * 0.36f, -0.72f + out.y * 0.36f, 2.88f }, 0.62f, 0.34f, 0.05f, { -out.y, out.x, 0 }, 0.0f, 0.0f };
            SetPaint(&body, jetLight, 0.35f);
            AddWing(&body, &blade, 1.0f);
        }
        Wing pylon = { { s * 1.95f, 0.04f, 0.0f }, { s * 1.95f, -0.46f, 0.15f }, 2.1f, 1.7f, 0.06f, { 1, 0, 0 }, 0.0f, 0.0f };
        SetPaint(&body, jetGray, 0.3f);
        AddWing(&body, &pylon, 1.0f);
        // Missiles on the wingtip rails.
        SetPaint(&body, jetDark, 0.3f);
        AddBox(&body, (Vector3){ s * 4.74f, 0.05f, 1.75f }, (Vector3){ 0.07f, 0.10f, 2.3f });
        SetPaint(&body, ivory, 0.3f);
        Vector3 rail = { s * 4.86f, 0.05f, 0.20f };
        AddTube(&body, rail, (Vector3){ rail.x, rail.y, rail.z + 2.7f }, 0.065f, 0.065f, 10, true);
        SetPaint(&body, darkSteel, 0.4f);
        AddTube(&body, (Vector3){ rail.x, rail.y, rail.z - 0.28f }, rail, 0.02f, 0.065f, 10, false);
        static const Color bands[2] = { { 196, 164, 60, 255 }, { 116, 78, 46, 255 } };
        for (int i = 0; i < 2; i++) {       // Yellow marks the charge and brown the motor.
            SetPaint(&body, bands[i], 0.3f);
            AddTube(&body, (Vector3){ rail.x, rail.y, rail.z + 0.72f + 0.45f * (float)i }, (Vector3){ rail.x, rail.y, rail.z + 0.78f + 0.45f * (float)i }, 0.068f, 0.068f, 10, false);
        }
        for (int f = 0; f < 8; f++) {
            float a = PI * 0.25f + PI * 0.5f * (float)f, start = f < 4 ? 2.40f : 0.35f, reach = f < 4 ? 0.22f : 0.17f;
            Vector3 out = { cosf(a), sinf(a), 0.0f }, across = { -out.y, out.x, 0.0f };
            Wing blade = { { rail.x + out.x * 0.05f, rail.y + out.y * 0.05f, rail.z + start }, { rail.x + out.x * reach, rail.y + out.y * reach, rail.z + start + 0.12f }, 0.28f, 0.14f, 0.05f, across, 0.0f, 0.0f };
            AddWing(&body, &blade, 1.0f);
        }
        AddWicks(&wing, 0.30f, 0.66f, 3, 0.20f);
        AddWingStar(&body, &wing, s > 0.0f ? -1.0f : 1.0f, 0.60f, 0.42f, 0.34f, (Color){ 84, 92, 102, 255 }, jetLight);
        AddHullStar(&body, hull, COUNT_OF(hull), s, 3.45f, 0.10f, 0.22f, (Color){ 84, 92, 102, 255 }, jetLight);
        // Probes beside the radome, and the rows of plates that hear other radars.
        SetPaint(&body, steel, 0.6f);
        AddTube(&body, (Vector3){ s * 0.32f, 0.16f, -6.80f }, (Vector3){ s * 0.44f, 0.15f, -6.98f }, 0.030f, 0.006f, 8, false);
        SetPaint(&body, darkSteel, 0.4f);
        for (int i = 0; i < 2; i++) AddBox(&body, (Vector3){ s * (0.05f + 0.09f * (float)i), 0.585f - 0.012f * (float)i, -5.93f }, (Vector3){ 0.012f, 0.11f, 0.13f });
        AddRetractableLeg(model, (Leg){ { s * 0.72f, -0.70f, 1.05f }, { s * 1.18f, -1.62f, 1.15f }, 0.33f, 0.22f, 1, { 1, 0, 0 }, 95.0f, jetLight, rubber });
    }
    // The fin stands on a long base.
    static const Section root[] = {
        { 1.6f, 0.62f, 0.03f, 0.03f, 0.1f, 2.0f }, { 2.8f, 0.64f, 0.13f, 0.16f, 0.1f, 2.0f }, { 5.2f, 0.60f, 0.16f, 0.22f, 0.1f, 2.0f }, { 6.5f, 0.62f, 0.12f, 0.13f, 0.1f, 2.0f },
    };
    SetPaint(&body, jetGray, 0.3f);
    AddLoft(&body, root, COUNT_OF(root), 16, NULL);
    Wing fin = { { 0.0f, 0.62f, 2.55f }, { 0.0f, 3.10f, 5.10f }, 3.05f, 1.15f, 0.05f, { 1, 0, 0 }, 0.0f, 0.0f };
    AddWing(&body, &fin, 0.76f);
    surfaceLines = (SurfaceLines){ 4, 0.018f, seam, 0.0f, 0.0f };
    AddSurface(model, &fin, 0.10f, 0.86f, 0.76f, PART_RUDDER, 22.0f, jetDark, 0.3f);
    surfaceLines = (SurfaceLines){ 0 };
    // Joints of the fin, the receivers that warn of a radar, and strips that glow.
    for (int face = -1; face <= 1; face += 2) {
        float f = (float)face;
        SetPaint(&body, seam, 0.2f);
        AddWingSeam(&body, &fin, f, 0.0f, 0.10f, 0.85f, 0.10f, 0.020f);
        AddWingSeam(&body, &fin, f, 0.30f, 0.05f, 0.30f, 0.74f, 0.020f);
        AddWingSeam(&body, &fin, f, 0.80f, 0.05f, 0.80f, 0.74f, 0.020f);
        AddWingRivets(&body, &fin, f, 0.05f, 0.72f, 0.84f, 0.72f, 22, 0.020f);
        AddWingRivets(&body, &fin, f, 0.27f, 0.12f, 0.27f, 0.70f, 16, 0.020f);
        SetPaint(&body, (Color){ 214, 206, 150, 255 }, 0.3f);
        AddWingPatch(&body, &fin, f, 0.68f, 0.18f, 0.71f, 0.44f);
    }
    SetPaint(&body, jetDark, 0.35f);
    AddEllipsoid(&body, (Vector3){ 0, 1.00f, 3.05f }, (Vector3){ 0.075f, 0.075f, 0.24f }, 8, 12);
    AddTube(&body, (Vector3){ 0, 0.68f, 6.42f }, (Vector3){ 0, 0.68f, 6.72f }, 0.10f, 0.075f, 12, true);
    AddTube(&body, (Vector3){ 0, 3.02f, 6.12f }, (Vector3){ 0, 3.02f, 6.34f }, 0.045f, 0.030f, 8, true);
    SetPaint(&body, orange, 0.3f);
    Wing band = { GetWingPoint(&fin, 0.86f, 0.0f), GetWingPoint(&fin, 0.96f, 0.0f), 1.42f, 1.23f, 0.062f, { 1, 0, 0 }, 0.0f, 0.0f };
    AddWing(&body, &band, 0.98f);
    SetPaint(&body, ink, 0.3f);
    AddWingText(&body, &fin, 1.0f, "AF", 0.56f, 0.68f, (Vector3){ 0, 0, -1 }, (Vector3){ 0, 1, 0 }, 0.36f);
    AddWingText(&body, &fin, -1.0f, "AF", 0.56f, 0.32f, (Vector3){ 0, 0, 1 }, (Vector3){ 0, 1, 0 }, 0.36f);
    AddWingText(&body, &fin, 1.0f, "508", 0.44f, 0.62f, (Vector3){ 0, 0, -1 }, (Vector3){ 0, 1, 0 }, 0.17f);
    AddWingText(&body, &fin, -1.0f, "508", 0.44f, 0.38f, (Vector3){ 0, 0, 1 }, (Vector3){ 0, 1, 0 }, 0.17f);
    AddWicks(&fin, 0.20f, 0.80f, 3, 0.20f);
    // The cockpit: a seat that leans back, the head-up display and the stick at the side.
    AddTub(whole, 0.30f, -5.05f, -3.00f, 0.02f);
    AddDashboard((Vector3){ 0, 0.52f, -4.62f }, 0.26f, 0.30f, 2);
    SetPaint(&body, darkSteel, 0.4f);
    AddBox(&body, (Vector3){ 0, 0.70f, -4.78f }, (Vector3){ 0.18f, 0.10f, 0.26f });
    SetPaint(&body, (Color){ 120, 190, 150, 70 }, 1.0f);
    AddQuad(&body, (Vector3){ -0.09f, 0.75f, -4.68f }, (Vector3){ 0.09f, 0.75f, -4.68f }, (Vector3){ 0.09f, 0.90f, -4.80f }, (Vector3){ -0.09f, 0.90f, -4.80f }, (Vector3){ 0, 0.4f, 1 });
    AddSeat((Vector3){ 0, 0.98f, -3.72f }, (Color){ 58, 62, 54, 255 }, true);
    AddPerson((Vector3){ 0, 0.98f, -3.72f }, JET_HELMET, (Color){ 84, 92, 66, 255 }, (Color){ 150, 156, 162, 255 });
    // Arrestor hook, antennas and the mouth of the refueling probe on the spine.
    SetPaint(&body, darkSteel, 0.4f);
    AddTube(&body, (Vector3){ 0, -0.60f, 4.10f }, (Vector3){ 0, -0.64f, 6.25f }, 0.040f, 0.030f, 8, true);
    AddBox(&body, (Vector3){ 0, -0.66f, 6.28f }, (Vector3){ 0.10f, 0.05f, 0.12f });
    AddAntenna((Vector3){ 0, 0.72f, -0.60f }, 0.24f, 0.26f, jetLight);
    AddAntenna((Vector3){ 0, -1.06f, -0.90f }, -0.22f, 0.24f, jetDark);
    SetPaint(&body, (Color){ 214, 206, 150, 255 }, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 0.55f, 80.0f * DEG2RAD, 1.15f, 86.0f * DEG2RAD, 0.03f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 0.55f, 100.0f * DEG2RAD, 1.15f, 94.0f * DEG2RAD, 0.03f);
    AddBeacon((Vector3){ 0, 3.13f, 5.75f }, 0.035f);
    AddRetractableLeg(model, (Leg){ { 0, -0.85f, -2.35f }, { 0, -1.72f, -2.55f }, 0.23f, 0.15f, 1, { 1, 0, 0 }, -95.0f, jetLight, rubber });
    AddFlame(model, (Vector3){ 0, 0.05f, 6.66f }, 0.38f, 4.6f);
    AddLights(model, (Vector3){ 4.80f, 0.18f, 1.2f }, (Vector3){ 0.0f, 3.02f, 6.36f }, 0.045f);
    SetWheels(model, (Vector3){ 0, -1.95f, -2.55f }, (Vector3){ 1.18f, -1.95f, 1.15f });
}

// --- SR-71 -----------------------------------------------------------------

static const Color blackbird = { 38, 40, 47, 255 }, blackbirdEdge = { 54, 57, 66, 255 }, blackbirdSeam = { 22, 23, 28, 255 };
static const Color warningRed = { 158, 44, 44, 255 }, paleMark = { 186, 190, 200, 255 };

static float Zigzag(float x) { return fabsf(x - floorf(x) - 0.5f) * 2.0f; }

static Paint PaintBlackbird(Vector3 p, float angle) {
    // Wedges of a material that absorbs radar run along the edges.
    float side = fabsf(cosf(angle));
    if (p.z < 1.0f && side > 0.89f + 0.09f * Zigzag(p.z * 0.30f)) return (Paint){ blackbirdEdge, 0.35f, 0.0f };
    return (Paint){ blackbird, 0.42f, 0.0f };
}

static Paint PaintBlackbirdWing(Vector3 p, float angle) {
    (void)angle;
    float x = fabsf(p.x);
    float lead = x < 4.8f ? -3.2f + (x - 1.55f) * 1.544f : 1.9f + (x - 5.30f) * 1.587f;
    if (p.z - lead < 0.30f + 0.75f * Zigzag(x * 1.15f)) return (Paint){ blackbirdEdge, 0.35f, 0.0f };
    return (Paint){ blackbird, 0.42f, 0.0f };
}

static Paint PaintBlackbirdCanopy(Vector3 p, float angle) {
    float up = sinf(angle), side = fabsf(cosf(angle));
    bool front = p.z > -12.92f && p.z < -12.28f && side > 0.05f && up > 0.30f;
    bool pilot = p.z > -12.18f && p.z < -11.62f && up > 0.28f && up < 0.80f;
    bool officer = p.z > -11.05f && p.z < -10.55f && up > 0.32f && up < 0.78f;
    if (front || pilot || officer) return (Paint){ { 44, 66, 84, 255 }, 1.0f, 0.0f };
    return (Paint){ blackbird, 0.42f, 0.0f };
}

static Paint PaintNacelle(Vector3 p, float angle) {
    if (p.z < -4.42f) return (Paint){ { 92, 95, 104, 255 }, 0.7f, 0.0f };     // Bare metal at the lip.
    // Rows of small doors that let spare air out.
    float turn = angle / (2.0f * PI) * 28.0f;
    bool row = (p.z > -1.55f && p.z < -1.15f) || (p.z > 4.35f && p.z < 4.75f);
    if (row && turn - floorf(turn) > 0.35f) return (Paint){ blackbirdSeam, 0.3f, 0.0f };
    if (p.z > 5.9f) return (Paint){ { 58, 57, 62, 255 }, 0.65f, 0.0f };
    return (Paint){ blackbird, 0.42f, 0.0f };
}

static void BuildSR71(AircraftModel *model) {
    static const Section hull[] = {
        { -17.6f, 0.36f, 0.02f, 0.02f, 0.02f, 1.8f }, { -17.0f, 0.35f, 0.26f, 0.15f, 0.12f, 1.6f }, { -16.0f, 0.34f, 0.62f, 0.32f, 0.20f, 1.4f },
        { -14.6f, 0.32f, 1.06f, 0.53f, 0.31f, 1.3f }, { -13.0f, 0.30f, 1.40f, 0.70f, 0.42f, 1.25f }, { -11.5f, 0.29f, 1.58f, 0.86f, 0.50f, 1.22f },
        { -9.0f, 0.27f, 1.74f, 0.98f, 0.62f, 1.22f }, { -5.0f, 0.23f, 1.92f, 0.96f, 0.76f, 1.26f }, { -1.0f, 0.20f, 2.08f, 0.93f, 0.83f, 1.32f },
        { 4.0f, 0.16f, 1.90f, 0.86f, 0.82f, 1.4f }, { 8.0f, 0.13f, 1.25f, 0.68f, 0.64f, 1.6f }, { 11.5f, 0.12f, 0.60f, 0.42f, 0.40f, 1.8f },
        { 13.6f, 0.12f, 0.24f, 0.20f, 0.19f, 2.0f }, { 14.6f, 0.12f, 0.09f, 0.09f, 0.09f, 2.0f },
    };
    static const Section canopy[] = {
        { -13.35f, 0.92f, 0.03f, 0.02f, 0.10f, 2.0f }, { -12.85f, 0.94f, 0.30f, 0.20f, 0.25f, 1.7f }, { -12.23f, 0.98f, 0.42f, 0.44f, 0.30f, 1.8f },
        { -11.4f, 1.02f, 0.45f, 0.48f, 0.35f, 1.9f }, { -10.5f, 1.05f, 0.43f, 0.44f, 0.35f, 2.0f }, { -9.2f, 1.08f, 0.34f, 0.31f, 0.35f, 2.0f },
        { -7.2f, 1.08f, 0.16f, 0.14f, 0.30f, 2.0f }, { -5.2f, 1.06f, 0.02f, 0.03f, 0.10f, 2.0f },
    };
    static const Section spike[] = {
        { -7.15f, 0.0f, 0.015f, 0.015f, 0.015f, 2.0f }, { -6.2f, 0.0f, 0.23f, 0.23f, 0.23f, 2.0f }, { -5.0f, 0.0f, 0.50f, 0.50f, 0.50f, 2.0f },
        { -4.2f, 0.0f, 0.58f, 0.58f, 0.58f, 2.0f }, { -3.2f, 0.0f, 0.50f, 0.50f, 0.50f, 2.0f },
    };
    static const Section nacelle[] = {
        { -4.60f, 0.0f, 0.80f, 0.80f, 0.80f, 2.0f }, { -4.42f, 0.0f, 0.85f, 0.85f, 0.85f, 2.0f }, { -3.0f, 0.0f, 0.95f, 0.95f, 0.95f, 2.0f },
        { 1.5f, 0.0f, 1.02f, 1.02f, 1.02f, 2.0f }, { 5.0f, 0.0f, 0.94f, 0.94f, 0.94f, 2.0f }, { 6.6f, 0.0f, 0.82f, 0.82f, 0.82f, 2.0f },
    };
    static const float rings[] = { -14.6f, -9.7f, -6.4f, -2.9f, 0.6f, 4.1f, 7.4f };
    static const float joints[] = { 0.28f, 0.56f, 0.82f };
    const Hull whole = { hull, COUNT_OF(hull) };
    body.slices = 48;
    AddLoft(&body, hull, COUNT_OF(hull), 44, PaintBlackbird);
    body.slices = 36;
    AddLoft(&body, canopy, COUNT_OF(canopy), 24, PaintBlackbirdCanopy);
    SetPaint(&body, blackbirdSeam, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), 8.0f, 172.0f, 0.045f);
    AddHullRings(whole, rings, COUNT_OF(rings), 190.0f, 350.0f, 0.045f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -5.0f, PI * 0.5f, 12.4f, PI * 0.5f, 0.045f);
    // Two drag parachute doors on the spine, the window of the star tracker and the screws of the nose.
    AddDoor(whole, 1.0f, 7.10f, 9.60f, 62.0f, 90.0f, 0.040f);
    AddDoor(whole, -1.0f, 7.10f, 9.60f, 62.0f, 90.0f, 0.040f);
    static const Color screw = { 58, 60, 68, 255 };
    SetPaint(&body, screw, 0.3f);
    AddRingRivets(whole, rings, COUNT_OF(rings), 14.0f, 166.0f, 26, 0.10f, 0.032f);
    AddHullRivets(&body, hull, COUNT_OF(hull), -14.35f, 0.2f, -14.35f, PI - 0.2f, 22, 0.032f);
    Vector3 up, star = GetHullSkin(canopy, COUNT_OF(canopy), -8.75f, PI * 0.5f, &up);
    AddCap(star, up, 0.17f, (Color){ 70, 73, 82, 255 }, (Color){ 40, 58, 74, 255 });
    SetPaint(&body, blackbirdSeam, 0.3f);
    for (int i = 0; i < 4; i++) AddHullSeam(&body, canopy, COUNT_OF(canopy), i < 2 ? -12.22f + 0.86f * (float)i : -11.18f + 0.92f * (float)(i - 2), 8.0f * DEG2RAD, i < 2 ? -12.22f + 0.86f * (float)i : -11.18f + 0.92f * (float)(i - 2), 172.0f * DEG2RAD, 0.030f);
    // Vanes that feel the angle of the air, below the needle.
    SetPaint(&body, steel, 0.7f);
    AddTube(&body, (Vector3){ 0, 0.33f, -18.05f }, (Vector3){ 0, 0.20f, -18.22f }, 0.014f, 0.010f, 5, false);
    AddTube(&body, (Vector3){ 0, 0.20f, -18.20f }, (Vector3){ 0, 0.20f, -18.55f }, 0.014f, 0.006f, 6, true);
    // The needle of the air sensor, the refueling door and the dump pipe.
    SetPaint(&body, steel, 0.7f);
    AddTube(&body, (Vector3){ 0, 0.36f, -17.5f }, (Vector3){ 0, 0.36f, -18.7f }, 0.035f, 0.012f, 8, true);
    SetPaint(&body, paleMark, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -4.2f, 100.0f * DEG2RAD, -4.2f, 80.0f * DEG2RAD, 0.05f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -3.4f, 100.0f * DEG2RAD, -3.4f, 80.0f * DEG2RAD, 0.05f);
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        Wing inner = { { s * 1.55f, 0.16f, -3.2f }, { s * 4.40f, 0.10f, 1.2f }, 13.2f, 8.4f, 0.030f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing outer = { { s * 5.30f, 0.08f, 1.9f }, { s * 8.45f, 0.0f, 6.9f }, 7.3f, 1.9f, 0.030f, { 0, 1, 0 }, 0.16f, 0.82f };
        AddPaintedWing(&body, &inner, 0.86f, 12, PaintBlackbirdWing);
        AddPaintedWing(&body, &outer, 0.82f, 12, PaintBlackbirdWing);
        // The skin of the wing is corrugated, so that it can grow when it heats up.
        SetPaint(&body, (Color){ 31, 33, 39, 255 }, 0.4f);
        for (int face = -1; face <= 1; face += 2) {
            for (int i = 0; i < 26; i++) {
                float span = 0.05f + 0.90f * (float)i / 25.0f;
                AddWingSeam(&body, &inner, (float)face, span, 0.24f, span, 0.78f, 0.022f);
            }
            for (int i = 0; i < 24; i++) {
                float span = 0.05f + 0.76f * (float)i / 23.0f;
                AddWingSeam(&body, &outer, (float)face, span, 0.24f, span, 0.74f, 0.020f);
            }
        }
        // Bays of the cameras and the radar in the chine, with their windows.
        SetPaint(&body, blackbirdSeam, 0.3f);
        AddDoor(whole, s, -14.10f, -12.80f, -62.0f, -16.0f, 0.035f);
        AddDoor(whole, s, -12.55f, -11.35f, -62.0f, -16.0f, 0.035f);
        AddDoor(whole, s, -11.10f, -9.95f, -62.0f, -16.0f, 0.035f);
        AddDoor(whole, s, -8.90f, -7.20f, -58.0f, -18.0f, 0.035f);
        AddDoor(whole, s, -5.90f, -4.60f, -58.0f, -18.0f, 0.035f);
        AddDoor(whole, s, -9.40f, -8.50f, 18.0f, 40.0f, 0.030f);
        AddDoor(whole, s, -2.40f, -1.10f, 20.0f, 44.0f, 0.030f);
        SetPaint(&body, (Color){ 40, 58, 74, 255 }, 0.95f);
        AddHullPatch(&body, hull, COUNT_OF(hull), -12.15f, GetSideAngle(s, -46.0f), -11.75f, GetSideAngle(s, -32.0f));
        AddHullPatch(&body, hull, COUNT_OF(hull), -10.70f, GetSideAngle(s, -46.0f), -10.35f, GetSideAngle(s, -32.0f));
        SetPaint(&body, screw, 0.3f);
        for (int i = 0; i < 2; i++) AddHullRivets(&body, hull, COUNT_OF(hull), -9.0f, GetSideAngle(s, 26.0f + 30.0f * (float)i), 11.0f, GetSideAngle(s, 26.0f + 30.0f * (float)i), 60, 0.030f);
        for (int face = -1; face <= 1; face += 2) {
            AddWingRivets(&body, &inner, (float)face, 0.06f, 0.22f, 0.94f, 0.22f, 24, 0.030f);
            AddWingRivets(&body, &inner, (float)face, 0.06f, 0.82f, 0.94f, 0.82f, 24, 0.030f);
            AddWingRivets(&body, &outer, (float)face, 0.06f, 0.22f, 0.80f, 0.22f, 22, 0.028f);
        }
        surfaceLines = (SurfaceLines){ 7, 0.026f, blackbirdSeam, 0.0f, 0.0f };
        AddSurface(model, &inner, 0.14f, 0.86f, 0.86f, PART_ELEVATOR, 16.0f, blackbirdEdge, 0.4f);
        AddSurface(model, &outer, 0.12f, 0.82f, 0.82f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 18.0f, blackbirdEdge, 0.4f);
        surfaceLines = (SurfaceLines){ 0 };
        SetPaint(&body, blackbirdSeam, 0.3f);
        AddWingJoints(&inner, joints, COUNT_OF(joints), 0.84f, 0.045f);
        AddWingJoints(&outer, joints, 2, 0.80f, 0.045f);
        // The red box where nobody may step.
        SetPaint(&body, warningRed, 0.3f);
        AddWingSeam(&body, &inner, 1.0f, 0.12f, 0.80f, 0.86f, 0.80f, 0.06f);
        AddWingSeam(&body, &inner, 1.0f, 0.12f, 0.30f, 0.12f, 0.80f, 0.06f);
        AddWingSeam(&body, &inner, 1.0f, 0.12f, 0.30f, 0.86f, 0.30f, 0.06f);
        AddWingSeam(&body, &inner, 1.0f, 0.86f, 0.30f, 0.86f, 0.80f, 0.06f);
        AddWingSeam(&body, &outer, 1.0f, 0.18f, 0.76f, 0.80f, 0.76f, 0.06f);

        // Engines: a cone in front of an open intake, and petals behind.
        Vector3 engine = { s * 4.90f, 0.06f, 1.0f };
        SetPaint(&body, (Color){ 78, 80, 88, 255 }, 0.6f);
        AddPod(engine, spike, COUNT_OF(spike), NULL);
        body.openEnds = true;
        AddPod(engine, nacelle, COUNT_OF(nacelle), PaintNacelle);
        body.openEnds = false;
        // Rings around the engine, its hinged covers and the struts that hold the cone.
        body.transform = MatrixTranslate(engine.x, engine.y, engine.z);
        static const float hoops[] = { -3.35f, -2.05f, -0.45f, 1.15f, 2.70f, 4.10f, 5.88f };
        SetPaint(&body, blackbirdSeam, 0.3f);
        AddHullRings((Hull){ nacelle, COUNT_OF(nacelle) }, hoops, COUNT_OF(hoops), 0.0f, 360.0f, 0.035f);
        for (int i = 0; i < 2; i++) AddHullSeam(&body, nacelle, COUNT_OF(nacelle), -0.45f, (float)i * PI + 0.9f, 4.10f, (float)i * PI + 0.9f, 0.030f);
        AddDoor((Hull){ nacelle, COUNT_OF(nacelle) }, 1.0f, 1.55f, 2.35f, 30.0f, 58.0f, 0.028f);
        AddDoor((Hull){ nacelle, COUNT_OF(nacelle) }, -1.0f, 1.55f, 2.35f, 30.0f, 58.0f, 0.028f);
        SetPaint(&body, screw, 0.3f);
        AddRingRivets((Hull){ nacelle, COUNT_OF(nacelle) }, hoops, COUNT_OF(hoops), 0.0f, 350.0f, 30, 0.08f, 0.028f);
        SetPaint(&body, blackbirdSeam, 0.3f);
        for (int i = 0; i < 3; i++) AddHullSeam(&body, spike, COUNT_OF(spike), -6.05f + 0.62f * (float)i, 0.0f, -6.05f + 0.62f * (float)i, 2.0f * PI, 0.022f);
        SetPaint(&body, darkSteel, 0.4f);
        for (int i = 0; i < 4; i++) {
            float a = ((float)i + 0.5f) * PI * 0.5f;
            AddTube(&body, (Vector3){ cosf(a) * 0.5f, sinf(a) * 0.5f, -3.75f }, (Vector3){ cosf(a) * 0.76f, sinf(a) * 0.76f, -3.75f }, 0.045f, 0.045f, 6, false);
        }
        body.transform = MatrixIdentity();
        SetPaint(&body, (Color){ 40, 41, 46, 255 }, 0.2f);
        AddDuct(&body, Vector3Add(engine, (Vector3){ 0, 0, -4.60f }), Vector3Add(engine, (Vector3){ 0, 0, -3.3f }), 0.795f, 0.70f, 24);
        SetPaint(&body, ink, 0.1f);
        AddDisc(&body, Vector3Add(engine, (Vector3){ 0, 0, -3.3f }), (Vector3){ 0, 0, -1 }, 0.72f, 24);
        AddNozzle(Vector3Add(engine, (Vector3){ 0, 0, 6.58f }), 0.82f, 0.66f, 1.05f, 20);

        // Fins lean inward over the engines. Only a low stub stays fixed.
        Vector3 lean = { s * 0.977f, 0.21f, 0 };
        Wing stub = { { s * 4.93f, 0.70f, 3.95f }, { s * 4.80f, 1.32f, 4.45f }, 4.4f, 3.75f, 0.050f, lean, 0.0f, 0.0f };
        Wing fin = { { s * 4.79f, 1.36f, 4.47f }, { s * 4.32f, 3.60f, 6.25f }, 3.72f, 1.95f, 0.045f, lean, 0.0f, 0.0f };
        SetPaint(&body, blackbird, 0.42f);
        AddWing(&body, &stub, 1.0f);
        SetPaint(&piece, blackbird, 0.42f);
        Vector3 pivot, axis;
        AddFlap(&piece, &fin, 0.0f, 1.0f, 0.02f, NULL, &pivot, &axis);
        piece.transform = MatrixTranslate(-pivot.x, -pivot.y, -pivot.z);
        SetPaint(&piece, blackbirdSeam, 0.3f);
        for (int face = -1; face <= 1; face += 2) {
            AddWingSeam(&piece, &fin, (float)face, 0.0f, 0.16f, 0.98f, 0.16f, 0.028f);
            AddWingSeam(&piece, &fin, (float)face, 0.0f, 0.80f, 0.98f, 0.80f, 0.028f);
            for (int i = 0; i < 4; i++) AddWingSeam(&piece, &fin, (float)face, 0.12f + 0.25f * (float)i, 0.04f, 0.12f + 0.25f * (float)i, 0.96f, 0.022f);
        }
        SetPaint(&piece, warningRed, 0.3f);
        for (int face = -1; face <= 1; face += 2) {
            bool toTail = (float)face * s < 0.0f;       // Read from the left the line goes to the tail, from the right to the nose.
            AddWingText(&piece, &fin, (float)face, "508", 0.52f, toTail ? 0.30f : 0.74f, (Vector3){ 0, 0, toTail ? 1.0f : -1.0f }, (Vector3){ 0, 1, 0 }, 0.42f);
        }
        FinishPart(model, PART_RUDDER, pivot, axis, 12.0f);

        SetPaint(&body, paleMark, 0.3f);
        AddCenteredText(whole, s, "U.S. AIR FORCE", -7.60f, 0.56f, 0.32f);
        AddWingStar(&body, &inner, 1.0f, 0.46f, 0.52f, 0.62f, (Color){ 40, 54, 104, 255 }, (Color){ 214, 216, 222, 255 });
        AddRetractableLeg(model, (Leg){ { s * 2.50f, -0.30f, 3.2f }, { s * 2.55f, -2.12f, 3.3f }, 0.48f, 0.27f, 3, { 0, 0, 1 }, s * -92.0f, blackbird, { 122, 124, 130, 255 } });
        AddFlame(model, (Vector3){ s * 4.90f, 0.06f, 8.62f }, 0.58f, 8.5f);
        AddWingWell(model, &inner, 0.10f, 0.40f, 0.56f, 0.62f);
    }
    AddAntenna((Vector3){ 0, -0.42f, -6.8f }, -0.30f, 0.34f, blackbirdEdge);
    AddAntenna((Vector3){ 0, -0.50f, 5.4f }, -0.30f, 0.34f, blackbirdEdge);
    AddBeacon((Vector3){ 0, 1.13f, -0.4f }, 0.07f);
    AddWell(model, whole, -10.4f, -8.6f, 256.0f, 284.0f);
    // Pipes that drop fuel, on both sides of the tail cone, and the triangles that show how to open the canopy.
    SetPaint(&body, darkSteel, 0.6f);
    for (int side = -1; side <= 1; side += 2) AddTube(&body, (Vector3){ 0.10f * (float)side, 0.02f, 13.9f }, (Vector3){ 0.12f * (float)side, 0.02f, 14.40f }, 0.035f, 0.030f, 8, true);
    SetPaint(&body, (Color){ 206, 176, 60, 255 }, 0.3f);
    for (int side = -1; side <= 1; side += 2) AddHullPatch(&body, hull, COUNT_OF(hull), -11.58f, GetSideAngle((float)side, 40.0f), -11.30f, GetSideAngle((float)side, 44.0f));
    AddRetractableLeg(model, (Leg){ { 0, -0.20f, -9.2f }, { 0, -2.22f, -9.4f }, 0.38f, 0.24f, 2, { 1, 0, 0 }, -95.0f, blackbird, { 122, 124, 130, 255 } });
    AddLights(model, (Vector3){ 8.42f, 0.0f, 8.0f }, (Vector3){ 0.0f, 0.12f, 14.68f }, 0.08f);
    SetWheels(model, (Vector3){ 0, -2.60f, -9.4f }, (Vector3){ 2.55f, -2.60f, 3.3f });
}

// --- Airbus A320 -----------------------------------------------------------

static const Color wingGray = { 196, 200, 206, 255 }, bellyGray = { 186, 190, 196, 255 };

static Paint PaintAirbus(Vector3 p, float angle) {
    // Six panes that wrap around the nose.
    float turn = atan2f(fabsf(p.x), -(p.z + 15.9f)), line = (p.z + 17.9f) * 0.10f;
    if (p.z < -16.1f && p.y > 0.42f + line && p.y < 1.02f + line * 1.6f && turn < 1.42f) {
        bool post = turn < 0.025f || fabsf(turn - 0.52f) < 0.030f || fabsf(turn - 0.98f) < 0.030f;
        return post ? Matte(darkSteel) : Glass();
    }
    // The tail color sweeps down over the rear fuselage.
    float sweep = p.z - 10.4f + p.y * 1.35f;
    if (p.z > 17.9f) return (Paint){ steel, 0.7f, 0.0f };
    if (sweep > 1.4f) return Glossy(orange);
    if (sweep > 0.7f) return Glossy(sky);
    if (sinf(angle) < -0.55f) return Glossy(bellyGray);
    return Glossy(ivory);
}

static Paint PaintEngine(Vector3 p, float angle) {
    (void)angle;
    if (p.z < -2.12f) return (Paint){ steel, 0.9f, 0.0f };
    return Glossy(p.z > -0.42f && p.z < -0.36f ? ivory : orange);
}

static Paint PaintAirbusTail(Vector3 p, float angle) {
    (void)angle;
    // A wing in the lighter colors crosses the fin.
    float rise = p.y - 2.2f - (p.z - 13.0f) * 0.62f;
    if (rise > 0.0f && rise < 0.75f) return Glossy(ivory);
    if (rise >= 0.75f && rise < 1.15f) return Glossy(sky);
    return Glossy(orange);
}

static void AddFan(Vector3 center, float radius) {
    body.kind = SHAPE_HIDDEN;      // The hangar shows the real one instead.
    SetPaint(&body, (Color){ 30, 32, 36, 255 }, 0.3f);
    AddDisc(&body, center, (Vector3){ 0, 0, -1 }, radius, 28);
    enum { BLADES = 18 };
    for (int i = 0; i < BLADES; i++) {
        float a = (float)i / (float)BLADES * 2.0f * PI, b = a + 0.16f, c = a + 0.24f;
        SetPaint(&body, (Color){ 96, 100, 108, 255 }, 0.8f);
        AddQuad(&body, (Vector3){ center.x + cosf(a) * radius * 0.30f, center.y + sinf(a) * radius * 0.30f, center.z - 0.10f },
                (Vector3){ center.x + cosf(b) * radius * 0.96f, center.y + sinf(b) * radius * 0.96f, center.z - 0.12f },
                (Vector3){ center.x + cosf(c) * radius * 0.96f, center.y + sinf(c) * radius * 0.96f, center.z - 0.04f },
                (Vector3){ center.x + cosf(b) * radius * 0.30f, center.y + sinf(b) * radius * 0.30f, center.z - 0.04f }, (Vector3){ 0, 0, -1 });
    }
    SetPaint(&body, (Color){ 58, 60, 66, 255 }, 0.7f);
    AddTube(&body, center, Vector3Add(center, (Vector3){ 0, 0, -0.42f }), radius * 0.32f, 0.03f, 16, false);
    SetPaint(&body, ivory, 0.4f);       // The mark that shows if it spins.
    AddTube(&body, Vector3Add(center, (Vector3){ 0.13f, 0.06f, -0.26f }), Vector3Add(center, (Vector3){ 0.20f, -0.10f, -0.14f }), 0.035f, 0.035f, 5, true);
    body.kind = SHAPE_OTHER;
}

static void BuildA320(AircraftModel *model) {
    static const Section hull[] = {
        { -19.1f, -0.42f, 0.05f, 0.05f, 0.05f, 2.0f }, { -18.85f, -0.40f, 0.48f, 0.42f, 0.44f, 2.0f }, { -18.3f, -0.34f, 0.92f, 0.78f, 0.82f, 2.0f },
        { -17.5f, -0.24f, 1.32f, 1.16f, 1.18f, 2.0f }, { -16.5f, -0.12f, 1.63f, 1.66f, 1.50f, 2.0f }, { -15.2f, -0.03f, 1.86f, 1.97f, 1.82f, 2.0f },
        { -13.4f, 0.0f, 1.98f, 2.07f, 2.02f, 2.0f }, { -6.0f, 0.0f, 1.98f, 2.07f, 2.07f, 2.0f }, { 2.0f, 0.0f, 1.98f, 2.07f, 2.07f, 2.0f },
        { 8.0f, 0.0f, 1.98f, 2.07f, 2.05f, 2.0f }, { 10.5f, 0.10f, 1.88f, 1.97f, 1.80f, 2.0f }, { 12.0f, 0.25f, 1.70f, 1.82f, 1.55f, 2.0f },
        { 13.5f, 0.45f, 1.42f, 1.60f, 1.24f, 2.0f }, { 15.5f, 0.78f, 0.98f, 1.22f, 0.86f, 2.0f }, { 17.4f, 1.10f, 0.48f, 0.72f, 0.48f, 2.0f },
        { 18.5f, 1.25f, 0.20f, 0.28f, 0.24f, 2.0f },
    };
    static const Section fairing[] = {
        { -5.2f, -1.55f, 0.4f, 0.2f, 0.3f, 2.2f }, { -2.8f, -1.55f, 1.75f, 0.6f, 0.75f, 2.5f }, { 1.0f, -1.55f, 2.0f, 0.7f, 0.85f, 2.6f },
        { 4.4f, -1.55f, 1.75f, 0.6f, 0.75f, 2.5f }, { 7.4f, -1.50f, 0.4f, 0.2f, 0.3f, 2.2f },
    };
    static const Section engine[] = {
        { -2.35f, 0.0f, 0.97f, 0.97f, 0.97f, 2.0f }, { -2.25f, 0.0f, 1.06f, 1.06f, 1.06f, 2.0f }, { -1.4f, 0.0f, 1.18f, 1.18f, 1.18f, 2.0f },
        { -0.2f, 0.0f, 1.13f, 1.13f, 1.13f, 2.0f }, { 1.05f, 0.0f, 0.88f, 0.88f, 0.88f, 2.0f },
    };
    static const Section core[] = { { 0.2f, 0.0f, 0.66f, 0.66f, 0.66f, 2.0f }, { 1.3f, 0.0f, 0.58f, 0.58f, 0.58f, 2.0f }, { 1.9f, 0.0f, 0.44f, 0.44f, 0.44f, 2.0f } };
    static const Color seam = { 158, 162, 170, 255 };
    static const float rings[] = { -15.4f, -9.445f, -5.105f, 7.295f, 12.6f }, joints[] = { 0.34f, 0.68f };
    const Hull whole = { hull, COUNT_OF(hull) };
    body.slices = 72;
    AddLoft(&body, hull, COUNT_OF(hull), 40, PaintAirbus);
    SetPaint(&body, bellyGray, 0.5f);
    AddLoft(&body, fairing, COUNT_OF(fairing), 28, NULL);
    SetPaint(&body, seam, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.035f);
    static const Color screw = { 172, 176, 184, 255 };
    SetPaint(&body, screw, 0.4f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -88.0f, 262.0f, 64, 0.07f, 0.024f);
    // The radome: its joint, and strips that lead lightning to the hull.
    SetPaint(&body, seam, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -18.05f, 0.0f, -18.05f, 2.0f * PI, 0.030f);
    for (int i = 0; i < 6; i++) AddHullSeam(&body, hull, COUNT_OF(hull), -18.72f, (float)i * PI / 3.0f + 0.5f, -18.08f, (float)i * PI / 3.0f + 0.5f, 0.018f);
    static const Hull belly = { fairing, COUNT_OF(fairing) };
    AddHullSeam(&body, fairing, COUNT_OF(fairing), 0.55f, PI, 0.55f, 2.0f * PI, 0.030f);
    AddHullSeam(&body, fairing, COUNT_OF(fairing), 3.15f, PI, 3.15f, 2.0f * PI, 0.030f);
    AddHullSeam(&body, fairing, COUNT_OF(fairing), 0.55f, PI * 1.5f, 3.15f, PI * 1.5f, 0.030f);
    AddWell(model, belly, 0.95f, 2.75f, 208.0f, 262.0f);
    AddWell(model, belly, 0.95f, 2.75f, 278.0f, 332.0f);
    AddWell(model, whole, -15.0f, -13.1f, 259.0f, 281.0f);
    for (int side = -1; side <= 1; side += 2) {
        // The air conditioning breathes through the belly.
        AddGrille(belly, (float)side, -3.15f, -2.55f, -66.0f, -44.0f, 5, ink, bellyGray);
        AddGrille(belly, (float)side, -1.30f, -0.70f, -70.0f, -48.0f, 6, darkSteel, bellyGray);
    }
    AddGrille(whole, 1.0f, 16.30f, 16.75f, 62.0f, 84.0f, 4, ink, orange);       // Air for the small turbine.
    SetPaint(&body, (Color){ 120, 128, 140, 255 }, 0.3f);
    AddDoor(whole, 1.0f, 15.85f, 17.10f, -88.0f, -40.0f, 0.030f);
    AddDoor(whole, -1.0f, 15.85f, 17.10f, -88.0f, -40.0f, 0.030f);
    // Drain masts, the dome of the satellite link and more antennas.
    AddAntenna((Vector3){ -0.35f, -2.02f, -7.2f }, -0.24f, 0.22f, bellyGray);
    AddAntenna((Vector3){ 0.35f, -1.95f, 8.9f }, -0.24f, 0.22f, bellyGray);
    AddAntenna((Vector3){ 0, -2.04f, -10.4f }, -0.32f, 0.40f, ivory);
    AddAntenna((Vector3){ 0, 2.05f, -11.6f }, 0.16f, 0.20f, ivory);
    SetPaint(&body, ivory, 0.5f);
    AddEllipsoid(&body, (Vector3){ 0, 2.05f, 6.2f }, (Vector3){ 0.30f, 0.17f, 0.95f }, 8, 16);
    AddEllipsoid(&body, (Vector3){ 0, 2.05f, -5.6f }, (Vector3){ 0.16f, 0.07f, 0.36f }, 6, 12);
    SetPaint(&body, ink, 0.2f);
    AddDisc(&body, (Vector3){ 0, 1.27f, 18.515f }, (Vector3){ 0, 0, 1 }, 0.17f, 12);        // Exhaust of the small turbine in the tail.

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        for (int i = 0; i < 38; i++) {      // Cabin windows, with a gap for each door.
            float z = -13.6f + 0.62f * (float)i;
            if ((i >= 16 && i <= 17) || z > 9.3f) continue;
            Vector3 lift = { s * 0.012f, 0, 0 }, frame = { s * 0.006f, 0, 0 };
            SetPaint(&body, (Color){ 188, 190, 194, 255 }, 0.5f);
            AddQuad(&body, Vector3Add(GetHullSide(hull, COUNT_OF(hull), z - 0.045f, 0.39f, s), frame), Vector3Add(GetHullSide(hull, COUNT_OF(hull), z + 0.295f, 0.39f, s), frame),
                    Vector3Add(GetHullSide(hull, COUNT_OF(hull), z + 0.295f, 0.85f, s), frame), Vector3Add(GetHullSide(hull, COUNT_OF(hull), z - 0.045f, 0.85f, s), frame), (Vector3){ s, 0.1f, 0 });
            SetPaint(&body, glass, 0.9f);
            AddQuad(&body, Vector3Add(GetHullSide(hull, COUNT_OF(hull), z, 0.44f, s), lift), Vector3Add(GetHullSide(hull, COUNT_OF(hull), z + 0.25f, 0.44f, s), lift),
                    Vector3Add(GetHullSide(hull, COUNT_OF(hull), z + 0.25f, 0.80f, s), lift), Vector3Add(GetHullSide(hull, COUNT_OF(hull), z, 0.80f, s), lift), (Vector3){ s, 0.1f, 0 });
        }
        SetPaint(&body, (Color){ 120, 128, 140, 255 }, 0.3f);
        AddDoor(whole, s, -14.75f, -13.95f, -13.0f, 38.0f, 0.04f);
        AddDoor(whole, s, 9.75f, 10.50f, -13.0f, 38.0f, 0.04f);
        AddDoor(whole, s, -3.55f, -3.00f, 5.0f, 32.0f, 0.035f);
        // Small windows and handles in the doors, vents and the plates that measure the pressure.
        SetPaint(&body, glass, 0.9f);
        AddHullPatch(&body, hull, COUNT_OF(hull), -14.42f, GetSideAngle(s, 16.0f), -14.28f, GetSideAngle(s, 23.0f));
        AddHullPatch(&body, hull, COUNT_OF(hull), 10.06f, GetSideAngle(s, 16.0f), 10.20f, GetSideAngle(s, 23.0f));
        AddHullPatch(&body, hull, COUNT_OF(hull), -3.40f, GetSideAngle(s, 14.0f), -3.15f, GetSideAngle(s, 23.0f));
        SetPaint(&body, darkSteel, 0.5f);
        AddHullPatch(&body, hull, COUNT_OF(hull), -14.52f, GetSideAngle(s, 4.0f), -14.20f, GetSideAngle(s, 6.0f));
        AddHullPatch(&body, hull, COUNT_OF(hull), 9.96f, GetSideAngle(s, 4.0f), 10.28f, GetSideAngle(s, 6.0f));
        SetPaint(&body, steel, 0.8f);
        AddHullPatch(&body, hull, COUNT_OF(hull), -12.30f, GetSideAngle(s, -24.0f), -12.05f, GetSideAngle(s, -17.0f));
        SetPaint(&body, (Color){ 120, 128, 140, 255 }, 0.3f);
        AddDoor(whole, s, -17.10f, -16.40f, -78.0f, -52.0f, 0.028f);
        AddDoor(whole, s, 7.60f, 8.45f, s > 0.0f ? -56.0f : -70.0f, s > 0.0f ? -28.0f : -46.0f, 0.032f);
        if (s > 0.0f) {      // The holds open on the right side.
            AddDoor(whole, s, -10.60f, -8.75f, -58.0f, -22.0f, 0.04f);
            AddDoor(whole, s, 5.20f, 7.00f, -58.0f, -22.0f, 0.04f);
        }
        SetPaint(&body, ivory, 0.4f);
        AddCenteredText(whole, s, "EC-508", 12.30f, 0.95f, 0.28f);
        // Air sensors and wipers around the nose.
        SetPaint(&body, darkSteel, 0.6f);
        for (int i = 0; i < 2; i++) {
            Vector3 probe = GetHullSide(hull, COUNT_OF(hull), -16.9f + 0.45f * (float)i, -0.35f - 0.28f * (float)i, s);
            AddTube(&body, probe, Vector3Add(probe, (Vector3){ s * 0.13f, -0.02f, -0.02f }), 0.025f, 0.020f, 5, false);
            AddTube(&body, Vector3Add(probe, (Vector3){ s * 0.13f, -0.02f, 0.02f }), Vector3Add(probe, (Vector3){ s * 0.13f, -0.02f, -0.24f }), 0.022f, 0.012f, 5, true);
        }
        Vector3 wiper = GetHullPoint(hull, COUNT_OF(hull), -17.62f, GetSideAngle(s, 66.0f)), blade = GetHullPoint(hull, COUNT_OF(hull), -17.05f, GetSideAngle(s, 82.0f));
        AddTube(&body, Vector3Add(wiper, (Vector3){ 0, 0.03f, -0.03f }), Vector3Add(blade, (Vector3){ 0, 0.03f, -0.03f }), 0.018f, 0.018f, 4, false);
        Wing inner = { { s * 1.6f, -1.25f, -3.6f }, { s * 6.4f, -0.70f, -0.9f }, 7.6f, 4.3f, 0.12f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing outer = { { s * 6.4f, -0.70f, -0.9f }, { s * 16.9f, 0.45f, 5.1f }, 4.3f, 1.55f, 0.10f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing bend = { { s * 16.9f, 0.45f, 5.1f }, { s * 17.42f, 0.86f, 5.55f }, 1.55f, 1.25f, 0.09f, { s * -0.55f, 0.84f, 0 }, 0.0f, 0.0f };
        Wing sharklet = { { s * 17.42f, 0.86f, 5.55f }, { s * 17.80f, 2.75f, 6.75f }, 1.25f, 0.50f, 0.08f, { s * -0.98f, 0.20f, 0 }, 0.0f, 0.0f };
        Wing tail = { { s * 0.6f, 0.95f, 13.6f }, { s * 6.2f, 1.55f, 17.2f }, 3.9f, 1.3f, 0.09f, { 0, 1, 0 }, 0.05f, 0.70f };
        SetPaint(&body, wingGray, 0.5f);
        AddWing(&body, &inner, 0.76f);
        AddWing(&body, &outer, 0.76f);
        AddWing(&body, &tail, 0.70f);
        SetPaint(&body, seam, 0.3f);
        AddWingJoints(&inner, joints, COUNT_OF(joints), 0.74f, 0.035f);
        AddWingJoints(&outer, joints, COUNT_OF(joints), 0.74f, 0.030f);
        AddWingJoints(&tail, joints, 1, 0.68f, 0.030f);
        // Slats on the leading edge and spoilers on top, each one with its joints.
        for (int i = 0; i < 2; i++) {
            const Wing *part = i == 0 ? &inner : &outer;
            float end = i == 0 ? 0.92f : 0.985f, start = i == 0 ? 0.22f : 0.0f, back = i == 0 ? 0.085f : 0.13f;
            AddWingSeam(&body, part, 1.0f, start, back, end, back, 0.040f);
            AddWingSeam(&body, part, -1.0f, start, back * 0.7f, end, back * 0.7f, 0.030f);
        }
        for (int i = 1; i < 5; i++) AddWingSeam(&body, &outer, 1.0f, 0.2f * (float)i, 0.01f, 0.2f * (float)i, 0.13f, 0.040f);
        AddWingDoor(&inner, 1.0f, 0.42f, 0.60f, 0.92f, 0.735f, 0.035f);
        for (int i = 0; i < 4; i++) AddWingDoor(&outer, 1.0f, 0.03f + 0.15f * (float)i, 0.58f, 0.165f + 0.15f * (float)i, 0.735f, 0.032f);
        SetPaint(&body, screw, 0.4f);
        for (int face = -1; face <= 1; face += 2) {
            AddWingRivets(&body, &inner, (float)face, 0.26f, 0.20f, 0.98f, 0.20f, 26, 0.022f);
            AddWingRivets(&body, &inner, (float)face, 0.14f, 0.56f, 0.98f, 0.56f, 30, 0.022f);
            AddWingRivets(&body, &outer, (float)face, 0.02f, 0.20f, 0.98f, 0.20f, 60, 0.020f);
            AddWingRivets(&body, &outer, (float)face, 0.02f, 0.55f, 0.98f, 0.55f, 60, 0.020f);
            AddWingRivets(&body, &tail, (float)face, 0.06f, 0.18f, 0.94f, 0.18f, 34, 0.020f);
            AddWingRivets(&body, &tail, (float)face, 0.06f, 0.62f, 0.94f, 0.62f, 34, 0.020f);
        }
        for (int i = 0; i < 9; i++) {       // Oval covers of the tanks, below.
            Vector3 normal, at = GetWingSkin(&outer, -1.0f, 0.06f + 0.10f * (float)i, 0.38f, &normal);
            SetPaint(&body, seam, 0.3f);
            AddRing(&body, Vector3Add(at, Vector3Scale(normal, 0.004f)), normal, 0.17f, 0.010f, 14, 3);
        }
        // Black lines limit where people may walk, and yellow hooks hold the rope of the emergency exits.
        SetPaint(&body, ink, 0.2f);
        AddWingSeam(&body, &inner, 1.0f, 0.10f, 0.30f, 0.55f, 0.30f, 0.045f);
        AddWingSeam(&body, &inner, 1.0f, 0.55f, 0.30f, 0.55f, 0.57f, 0.045f);
        SetPaint(&body, (Color){ 224, 184, 52, 255 }, 0.4f);
        AddWingRivets(&body, &inner, 1.0f, 0.70f, 0.40f, 0.70f, 0.40f, 1, 0.20f);
        SetPaint(&body, (Color){ 90, 96, 108, 255 }, 0.3f);
        if (s < 0.0f) AddWingText(&body, &outer, -1.0f, "EC-508", 0.24f, 0.44f, (Vector3){ -0.905f, 0, 0.425f }, (Vector3){ -0.425f, 0, -0.905f }, 0.85f);
        SetPaint(&body, orange, 0.55f);
        AddWing(&body, &bend, 1.0f);
        AddWing(&body, &sharklet, 1.0f);
        surfaceLines = (SurfaceLines){ 3, 0.026f, seam, 0.0f, 0.0f };
        AddSurface(model, &inner, 0.12f, 0.98f, 0.76f, PART_FLAP, 30.0f, wingGray, 0.5f);
        AddSurface(model, &outer, 0.0f, 0.64f, 0.76f, PART_FLAP, 30.0f, wingGray, 0.5f);
        AddSurface(model, &outer, 0.65f, 0.97f, 0.76f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 20.0f, wingGray, 0.5f);
        AddSurface(model, &tail, 0.05f, 0.96f, 0.70f, PART_ELEVATOR, 20.0f, wingGray, 0.5f);
        surfaceLines = (SurfaceLines){ 0 };
        AddWicks(&outer, 0.70f, 0.96f, 3, 0.34f);
        AddWicks(&tail, 0.60f, 0.92f, 2, 0.30f);
        AddLandingLight((Vector3){ s * 2.15f, -0.98f, -3.36f }, 0.16f);
        // Covers of the flap rails, below the trailing edge.
        SetPaint(&body, wingGray, 0.5f);
        static const float rails[3] = { 0.06f, 0.32f, 0.58f };
        for (int i = 0; i < 3; i++) {
            Vector3 at = GetWingPoint(&outer, rails[i], 0.78f);
            AddEllipsoid(&body, (Vector3){ at.x, at.y - 0.24f, at.z }, (Vector3){ 0.15f, 0.20f, 1.35f - 0.25f * (float)i }, 8, 10);
        }

        Vector3 center = { s * 5.75f, -2.10f, -2.7f };
        body.openEnds = true;
        body.slices = 24;
        AddPod(center, engine, COUNT_OF(engine), PaintEngine);
        SetPaint(&body, darkSteel, 0.7f);
        AddPod(center, core, COUNT_OF(core), NULL);
        body.openEnds = false;
        // Covers of the engine: the joint of the thrust reverser, the split below with its latches, and an oil hatch.
        body.transform = MatrixTranslate(center.x, center.y, center.z);
        static const float hoops[] = { -1.32f, -0.45f };
        SetPaint(&body, (Color){ 176, 74, 42, 255 }, 0.3f);
        AddHullRings((Hull){ engine, COUNT_OF(engine) }, hoops, COUNT_OF(hoops), 0.0f, 360.0f, 0.028f);
        AddHullSeam(&body, engine, COUNT_OF(engine), -1.32f, -PI * 0.5f, 1.0f, -PI * 0.5f, 0.028f);
        AddHatch((Hull){ engine, COUNT_OF(engine) }, s, -1.15f, -0.72f, 8.0f, 30.0f, 0.020f, 4);
        SetPaint(&body, steel, 0.7f);
        for (int i = 0; i < 4; i++) AddHullPatch(&body, engine, COUNT_OF(engine), -1.10f + 0.50f * (float)i, -PI * 0.5f - 0.05f, -0.98f + 0.50f * (float)i, -PI * 0.5f + 0.05f);
        AddRingRivets((Hull){ engine, COUNT_OF(engine) }, hoops, 1, 0.0f, 352.0f, 40, 0.06f, 0.020f);
        body.transform = MatrixIdentity();
        SetPaint(&body, steel, 0.6f);
        AddDuct(&body, Vector3Add(center, (Vector3){ 0, 0, -2.35f }), Vector3Add(center, (Vector3){ 0, 0, -1.6f }), 0.97f, 0.92f, 28);
        Wing strake = { { center.x - s * 0.80f, center.y + 0.80f, center.z - 1.55f }, { center.x - s * 1.05f, center.y + 1.05f, center.z - 0.95f }, 1.15f, 0.55f, 0.03f, { 0.7f, s * 0.7f, 0 }, 0.0f, 0.0f };
        SetPaint(&body, orange, 0.5f);
        AddWing(&body, &strake, 1.0f);
        AddFan(Vector3Add(center, (Vector3){ 0, 0, -1.6f }), 0.93f);
        body.kind = SHAPE_HIDDEN;           // The hangar shows the real engine behind this disc and the next one.
        SetPaint(&body, ink, 0.2f);
        AddDisc(&body, Vector3Add(center, (Vector3){ 0, 0, 0.95f }), (Vector3){ 0, 0, 1 }, 0.87f, 20);
        body.kind = SHAPE_OTHER;
        SetPaint(&body, (Color){ 110, 98, 90, 255 }, 0.7f);
        AddTube(&body, Vector3Add(center, (Vector3){ 0, 0, 1.6f }), Vector3Add(center, (Vector3){ 0, 0, 2.45f }), 0.30f, 0.03f, 14, false);
        SetPaint(&body, ink, 0.2f);
        body.kind = SHAPE_HIDDEN;
        AddDisc(&body, Vector3Add(center, (Vector3){ 0, 0, 1.85f }), (Vector3){ 0, 0, 1 }, 0.44f, 16);
        body.kind = SHAPE_OTHER;
        Wing pylon = { { center.x, -1.02f, -4.0f }, { center.x, -0.45f, -1.9f }, 5.2f, 3.6f, 0.07f, { 1, 0, 0 }, 0.0f, 0.0f };
        SetPaint(&body, wingGray, 0.5f);
        AddWing(&body, &pylon, 1.0f);
        model->exhausts[model->exhaustCount++] = Vector3Add(center, (Vector3){ 0, 0, 2.3f });
        AddRetractableLeg(model, (Leg){ { s * 3.35f, -1.45f, 1.7f }, { s * 3.75f, -3.14f, 1.9f }, 0.56f, 0.40f, 2, { 0, 0, 1 }, s * -88.0f, bellyGray, rubber });
    }
    Wing fin = { { 0.0f, 1.75f, 11.6f }, { 0.0f, 7.75f, 16.7f }, 5.9f, 2.1f, 0.09f, { 1, 0, 0 }, 0.0f, 0.0f };
    AddPaintedWing(&body, &fin, 0.72f, 14, PaintAirbusTail);
    surfaceLines = (SurfaceLines){ 5, 0.026f, { 178, 76, 44, 255 }, 0.0f, 0.0f };
    AddPaintedSurface(model, &fin, 0.05f, 0.97f, 0.72f, PART_RUDDER, 22.0f, PaintAirbusTail);
    surfaceLines = (SurfaceLines){ 0 };
    SetPaint(&body, (Color){ 178, 76, 44, 255 }, 0.3f);
    for (int face = -1; face <= 1; face += 2) {
        AddWingSeam(&body, &fin, (float)face, 0.0f, 0.12f, 0.98f, 0.12f, 0.028f);
        for (int i = 0; i < 3; i++) AddWingSeam(&body, &fin, (float)face, 0.25f + 0.25f * (float)i, 0.02f, 0.25f + 0.25f * (float)i, 0.70f, 0.024f);
        AddWingRivets(&body, &fin, (float)face, 0.04f, 0.68f, 0.96f, 0.68f, 34, 0.022f);
    }
    Wing dorsal = { { 0.0f, 1.85f, 9.6f }, { 0.0f, 2.75f, 12.4f }, 3.4f, 0.8f, 0.05f, { 1, 0, 0 }, 0.0f, 0.0f };
    SetPaint(&body, orange, 0.55f);
    AddWing(&body, &dorsal, 1.0f);
    AddAntenna((Vector3){ 0, 2.05f, -8.5f }, 0.34f, 0.42f, ivory);
    AddAntenna((Vector3){ 0, 2.05f, 3.6f }, 0.34f, 0.42f, ivory);
    AddBeacon((Vector3){ 0, 2.10f, -1.2f }, 0.10f);
    AddBeacon((Vector3){ 0, -2.42f, 0.6f }, 0.10f);
    AddRetractableLeg(model, (Leg){ { 0, -1.55f, -13.9f }, { 0, -3.30f, -14.0f }, 0.40f, 0.24f, 2, { 1, 0, 0 }, 95.0f, bellyGray, rubber });
    AddLights(model, (Vector3){ 17.0f, 0.50f, 5.35f }, (Vector3){ 0.0f, 1.25f, 18.65f }, 0.13f);
    SetWheels(model, (Vector3){ 0, -3.70f, -14.0f }, (Vector3){ 3.75f, -3.70f, 1.9f });
}

// Rods, plates and blade grips of a main rotor.
static void AddRotorHub(int blades, float radius, float reach) {
    SetPaint(&piece, darkSteel, 0.5f);
    AddTube(&piece, (Vector3){ 0, -0.10f, 0 }, (Vector3){ 0, 0.14f, 0 }, radius, radius * 0.72f, 16, true);
    AddTube(&piece, (Vector3){ 0, -0.42f, 0 }, (Vector3){ 0, -0.34f, 0 }, radius * 1.05f, radius * 1.05f, 16, true);
    for (int i = 0; i < blades; i++) {
        float a = (float)i / (float)blades * 2.0f * PI;
        Vector3 out = { cosf(a), 0, -sinf(a) }, across = { sinf(a), 0, cosf(a) };
        SetPaint(&piece, darkSteel, 0.5f);
        AddTube(&piece, Vector3Scale(out, radius * 0.6f), Vector3Scale(out, reach), 0.085f, 0.055f, 8, true);
        SetPaint(&piece, steel, 0.7f);
        Vector3 rod = Vector3Add(Vector3Scale(out, radius * 1.0f), Vector3Scale(across, 0.12f));
        AddTube(&piece, Vector3Add(rod, (Vector3){ 0, -0.38f, 0 }), rod, 0.020f, 0.020f, 6, false);
    }
}

// --- AH-64 Apache ----------------------------------------------------------

static const Color olive = { 84, 88, 66, 255 }, oliveDark = { 62, 66, 50, 255 };

static Paint PaintApache(Vector3 p, float angle) {
    float side = fabsf(cosf(angle));
    if (p.y > 0.46f && p.z > -3.75f && p.z < 0.20f) {
        bool frame = (p.z > -2.05f && p.z < -1.92f) || (p.z > -0.98f && p.z < -0.86f) || side < 0.13f || (side > 0.86f && p.y < 0.52f);
        return frame ? Matte(oliveDark) : ClearGlass();
    }
    return Matte(olive);
}

static void BuildApache(AircraftModel *model) {
    static const Section hull[] = {
        { -4.95f, -0.10f, 0.30f, 0.22f, 0.26f, 3.0f }, { -4.60f, -0.08f, 0.44f, 0.36f, 0.42f, 3.4f }, { -3.75f, -0.04f, 0.50f, 0.48f, 0.62f, 3.6f },
        { -3.10f, 0.0f, 0.51f, 0.86f, 0.70f, 3.2f }, { -2.05f, 0.0f, 0.52f, 1.02f, 0.76f, 3.2f }, { -1.92f, 0.0f, 0.52f, 1.10f, 0.76f, 3.2f },
        { -0.98f, 0.0f, 0.54f, 1.36f, 0.80f, 3.2f }, { -0.86f, 0.0f, 0.54f, 1.38f, 0.80f, 3.2f }, { 0.20f, 0.02f, 0.56f, 1.34f, 0.80f, 3.2f },
        { 0.30f, 0.05f, 0.56f, 1.28f, 0.80f, 3.6f }, { 2.20f, 0.12f, 0.54f, 1.02f, 0.74f, 3.4f }, { 3.40f, 0.25f, 0.44f, 0.66f, 0.56f, 3.0f },
        { 5.00f, 0.42f, 0.30f, 0.42f, 0.40f, 2.8f }, { 8.00f, 0.62f, 0.20f, 0.30f, 0.28f, 2.6f }, { 9.60f, 0.70f, 0.14f, 0.24f, 0.22f, 2.4f },
    };
    static const Section bay[] = {
        { -3.70f, 0.0f, 0.06f, 0.10f, 0.12f, 4.0f }, { -3.25f, 0.0f, 0.20f, 0.24f, 0.28f, 4.0f }, { -0.60f, 0.0f, 0.23f, 0.26f, 0.30f, 4.0f }, { 0.35f, 0.0f, 0.06f, 0.16f, 0.18f, 4.0f },
    };
    static const float rings[] = { 1.45f, 2.75f, 4.20f, 6.60f };
    AddLoft(&body, hull, COUNT_OF(hull), 32, PaintApache);
    SetPaint(&body, oliveDark, 0.2f);
    const Hull whole = { hull, COUNT_OF(hull) };
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.016f);
    static const Color rivet = { 70, 74, 56, 255 };
    static const float frames[] = { 3.45f, 4.75f, 5.30f, 5.90f, 7.20f, 7.80f, 8.40f };
    SetPaint(&body, rivet, 0.3f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -90.0f, 262.0f, 36, 0.035f, 0.015f);
    for (int i = 0; i < COUNT_OF(frames); i++) AddHullRivets(&body, hull, COUNT_OF(hull), frames[i], -PI * 0.5f, frames[i], PI * 1.45f, 30, 0.014f);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        SetPaint(&body, rivet, 0.3f);
        for (int i = 0; i < 3; i++) AddHullRivets(&body, hull, COUNT_OF(hull), 3.0f, GetSideAngle(s, -46.0f + 40.0f * (float)i), 9.2f, GetSideAngle(s, -46.0f + 40.0f * (float)i), 74, 0.014f);
        SetPaint(&body, oliveDark, 0.2f);
        AddHatch(whole, s, 1.52f, 2.18f, -28.0f, 6.0f, 0.014f, 6);
        AddHatch(whole, s, 2.30f, 2.70f, -28.0f, 2.0f, 0.014f, 4);
        AddHatch(whole, s, 2.85f, 3.30f, -20.0f, 14.0f, 0.014f, 4);
        AddHatch(whole, s, 4.32f, 4.68f, -8.0f, 26.0f, 0.014f, 3);
        AddDoor(whole, s, 0.42f, 1.36f, 16.0f, 48.0f, 0.014f);
        AddDoor(whole, s, -4.55f, -3.85f, -30.0f, 24.0f, 0.014f);
        AddGrille(whole, s, 2.24f, 2.66f, 26.0f, 50.0f, 6, ink, olive);
        // Handles of the canopy, and bolts along its frame.
        SetPaint(&body, steel, 0.5f);
        for (int i = 0; i < 2; i++) AddBox(&body, (Vector3){ s * 0.535f, 0.40f, -2.55f + 1.25f * (float)i }, (Vector3){ 0.020f, 0.024f, 0.13f });
        SetPaint(&body, rivet, 0.3f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -3.70f, GetSideAngle(s, 17.0f), 0.15f, GetSideAngle(s, 15.0f), 34, 0.014f);
    }
    SetPaint(&body, darkSteel, 0.4f);       // Blades that cut wires, in front of the glass and below the nose.
    AddBox(&body, (Vector3){ 0, 0.86f, -3.42f }, (Vector3){ 0.022f, 0.40f, 0.10f });
    AddBox(&body, (Vector3){ 0, -0.86f, -4.05f }, (Vector3){ 0.022f, 0.36f, 0.10f });
    // Wiper of the flat front glass.
    AddTube(&body, (Vector3){ 0.08f, 0.53f, -3.80f }, (Vector3){ 0.22f, 0.80f, -3.28f }, 0.010f, 0.010f, 4, false);
    // Long boxes for the electronics on both sides of the cockpit.
    for (int side = -1; side <= 1; side += 2) {
        SetPaint(&body, olive, 0.22f);
        AddPod((Vector3){ (float)side * 0.60f, -0.36f, 0.0f }, bay, COUNT_OF(bay), NULL);
        SetPaint(&body, oliveDark, 0.2f);
        for (int i = 0; i < 3; i++) AddBox(&body, (Vector3){ (float)side * 0.835f, -0.36f, -2.75f + 0.78f * (float)i }, (Vector3){ 0.012f, 0.36f, 0.016f });
        AddBox(&body, (Vector3){ (float)side * 0.40f, -0.30f, -4.05f }, (Vector3){ 0.18f, 0.012f, 0.30f });
    }
    // Two cockpits: the gunner in front, and the pilot higher behind.
    AddCabin(0.44f, -3.60f, 0.16f, 0.02f, 0.44f, cabin);
    AddBulkhead(0.44f, -0.62f, 0.02f, 1.20f, cabin);
    AddBulkhead(0.44f, -1.96f, 0.02f, 0.80f, cabin);
    AddDashboard((Vector3){ 0, 0.50f, -3.10f }, 0.34f, 0.26f, 2);
    AddDashboard((Vector3){ 0, 0.68f, -1.90f }, 0.36f, 0.26f, 2);
    static const Vector3 heads[2] = { { 0, 0.75f, -2.40f }, { 0, 1.05f, -1.16f } };
    for (int i = 0; i < 2; i++) {
        AddSeat(heads[i], (Color){ 64, 68, 54, 255 }, false);
        AddPerson(heads[i], JET_HELMET, (Color){ 104, 102, 76, 255 }, (Color){ 92, 96, 74, 255 });
    }
    // Night camera above the nose, and the blades that cut wires.
    SetPaint(&body, oliveDark, 0.4f);
    AddEllipsoid(&body, (Vector3){ 0, 0.34f, -4.95f }, (Vector3){ 0.17f, 0.16f, 0.17f }, 8, 14);
    SetPaint(&body, glass, 1.0f);
    AddDisc(&body, (Vector3){ 0, 0.35f, -5.125f }, (Vector3){ 0, 0, -1 }, 0.08f, 12);
    AddAntenna((Vector3){ 0, 1.30f, -0.75f }, 0.34f, 0.26f, oliveDark);
    AddAntenna((Vector3){ 0, 0.62f, 6.2f }, 0.40f, 0.30f, oliveDark);
    // Sensor turret, gun, engines, mast fairing.
    SetPaint(&body, oliveDark, 0.3f);
    AddTube(&body, (Vector3){ -0.34f, -0.05f, -5.15f }, (Vector3){ 0.34f, -0.05f, -5.15f }, 0.27f, 0.27f, 18, true);
    SetPaint(&body, glass, 1.0f);
    AddDisc(&body, (Vector3){ 0.14f, 0.0f, -5.43f }, (Vector3){ 0, 0, -1 }, 0.10f, 14);
    AddDisc(&body, (Vector3){ -0.14f, 0.0f, -5.43f }, (Vector3){ 0, 0, -1 }, 0.10f, 14);
    // The two halves of the turret, day on the left and night on the right, in their rings.
    SetPaint(&body, darkSteel, 0.4f);
    for (int side = -1; side <= 1; side += 2) {
        AddRing(&body, (Vector3){ 0.14f * (float)side, 0.0f, -5.425f }, (Vector3){ 0, 0, 1 }, 0.105f, 0.014f, 16, 5);
        AddRing(&body, (Vector3){ 0.345f * (float)side, -0.05f, -5.15f }, (Vector3){ 1, 0, 0 }, 0.20f, 0.018f, 18, 5);
        AddTube(&body, (Vector3){ 0.34f * (float)side, -0.05f, -5.15f }, (Vector3){ 0.40f * (float)side, -0.05f, -5.15f }, 0.10f, 0.08f, 12, true);
    }
    AddBox(&body, (Vector3){ 0, -0.05f, -5.40f }, (Vector3){ 0.022f, 0.34f, 0.05f });
    AddTube(&body, (Vector3){ 0, 0.10f, -4.98f }, (Vector3){ 0, 0.24f, -4.98f }, 0.16f, 0.13f, 14, true);
    SetPaint(&body, darkSteel, 0.5f);
    AddBox(&body, (Vector3){ 0, -0.88f, -2.9f }, (Vector3){ 0.32f, 0.26f, 0.6f });
    AddTube(&body, (Vector3){ 0, -0.95f, -3.1f }, (Vector3){ 0, -1.02f, -4.5f }, 0.040f, 0.032f, 10, true);
    AddTube(&body, (Vector3){ 0, -0.957f, -3.24f }, (Vector3){ 0, -0.982f, -3.74f }, 0.068f, 0.060f, 10, true);       // Recoil springs.
    AddTube(&body, (Vector3){ 0, -1.012f, -4.36f }, (Vector3){ 0, -1.022f, -4.54f }, 0.052f, 0.052f, 10, true);
    for (int side = -1; side <= 1; side += 2) {      // The fork that aims it, and the chute that feeds it.
        AddTube(&body, (Vector3){ 0.20f * (float)side, -0.72f, -2.72f }, (Vector3){ 0.18f * (float)side, -0.97f, -3.18f }, 0.035f, 0.035f, 6, true);
    }
    SetPaint(&body, steel, 0.4f);
    for (int i = 0; i < 6; i++) {
        float t0 = (float)i / 6.0f * PI * 0.5f, t1 = (float)(i + 1) / 6.0f * PI * 0.5f;
        AddTube(&body, (Vector3){ -0.16f - 0.17f * sinf(t0), -0.95f + 0.30f * (1.0f - cosf(t0)), -2.85f + 0.30f * sinf(t0) }, (Vector3){ -0.16f - 0.17f * sinf(t1), -0.95f + 0.30f * (1.0f - cosf(t1)), -2.85f + 0.30f * sinf(t1) }, 0.050f, 0.050f, 6, false);
    }
    static const Section engine[] = {
        { -1.25f, 0.0f, 0.26f, 0.26f, 0.26f, 3.0f }, { -1.0f, 0.0f, 0.36f, 0.36f, 0.36f, 3.2f }, { 0.6f, 0.0f, 0.38f, 0.38f, 0.38f, 3.2f },
        { 1.2f, 0.0f, 0.32f, 0.32f, 0.32f, 3.0f }, { 1.7f, 0.05f, 0.24f, 0.24f, 0.24f, 3.0f },
    };
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        SetPaint(&body, olive, 0.22f);
        AddPod((Vector3){ s * 0.88f, 0.86f, 1.15f }, engine, COUNT_OF(engine), NULL);
        SetPaint(&body, ink, 0.1f);
        AddDisc(&body, (Vector3){ s * 0.88f, 0.86f, -0.11f }, (Vector3){ 0, 0, -1 }, 0.21f, 16);
        // The cone that spins the sand out of the air, the lip around it and the covers of the engine.
        SetPaint(&body, oliveDark, 0.4f);
        AddEllipsoid(&body, (Vector3){ s * 0.88f, 0.86f, -0.12f }, (Vector3){ 0.105f, 0.105f, 0.16f }, 7, 14);
        AddRing(&body, (Vector3){ s * 0.88f, 0.86f, -0.115f }, (Vector3){ 0, 0, 1 }, 0.22f, 0.022f, 20, 6);
        for (int i = 0; i < 3; i++) {
            float a = ((float)i / 3.0f + 0.08f) * 2.0f * PI;
            AddTube(&body, (Vector3){ s * 0.88f + cosf(a) * 0.09f, 0.86f + sinf(a) * 0.09f, -0.125f }, (Vector3){ s * 0.88f + cosf(a) * 0.21f, 0.86f + sinf(a) * 0.21f, -0.125f }, 0.012f, 0.012f, 4, false);
        }
        body.transform = MatrixTranslate(s * 0.88f, 0.86f, 1.15f);
        static const float hoops[] = { -0.95f, -0.25f, 0.62f };
        SetPaint(&body, oliveDark, 0.2f);
        AddHullRings((Hull){ engine, COUNT_OF(engine) }, hoops, COUNT_OF(hoops), 0.0f, 360.0f, 0.014f);
        AddHullSeam(&body, engine, COUNT_OF(engine), -0.95f, GetSideAngle(s, -28.0f), 0.62f, GetSideAngle(s, -28.0f), 0.014f);
        AddHatch((Hull){ engine, COUNT_OF(engine) }, s, -0.10f, 0.35f, -14.0f, 22.0f, 0.012f, 4);
        AddGrille((Hull){ engine, COUNT_OF(engine) }, s, -0.75f, -0.42f, -12.0f, 16.0f, 5, ink, olive);
        SetPaint(&body, rivet, 0.3f);
        AddRingRivets((Hull){ engine, COUNT_OF(engine) }, hoops, COUNT_OF(hoops), 0.0f, 350.0f, 24, 0.03f, 0.014f);
        body.transform = MatrixIdentity();
        // Three exhausts turned outward, which hide the heat.
        for (int e = 0; e < 3; e++) {
            Vector3 from = { s * 0.92f, 0.90f, 2.20f + 0.22f * (float)e }, to = { s * 1.30f, 1.02f, 2.44f + 0.22f * (float)e };
            SetPaint(&body, oliveDark, 0.3f);
            AddTube(&body, from, to, 0.13f, 0.12f, 10, false);
            SetPaint(&body, ink, 0.1f);
            AddDisc(&body, to, Vector3Subtract(to, from), 0.12f, 10);
        }
        // Pylons of the stub wing.
        SetPaint(&body, oliveDark, 0.25f);
        AddBox(&body, (Vector3){ s * 1.55f, -0.08f, 0.30f }, (Vector3){ 0.10f, 0.22f, 0.80f });
        AddBox(&body, (Vector3){ s * 2.20f, -0.14f, 0.30f }, (Vector3){ 0.10f, 0.42f, 0.90f });
        Wing stub = { { s * 0.45f, 0.10f, -0.15f }, { s * 2.45f, 0.02f, 0.10f }, 1.25f, 0.95f, 0.14f, { 0, 1, 0 }, 0.0f, 0.0f };
        SetPaint(&body, olive, 0.22f);
        AddWing(&body, &stub, 1.0f);
        // Rocket pods and missile racks.
        SetPaint(&body, oliveDark, 0.25f);
        AddTube(&body, (Vector3){ s * 1.55f, -0.36f, -0.55f }, (Vector3){ s * 1.55f, -0.36f, 1.15f }, 0.23f, 0.23f, 18, true);
        SetPaint(&body, ink, 0.1f);
        for (int r = 0; r < 19; r++) {      // One tube in the middle, six around it and twelve outside.
            float a = r < 7 ? (float)r / 6.0f * 2.0f * PI : (float)(r - 7) / 12.0f * 2.0f * PI, d = r == 0 ? 0.0f : r < 7 ? 0.088f : 0.176f;
            Vector3 mouth = { s * 1.55f + cosf(a) * d, -0.36f + sinf(a) * d, -0.556f };
            SetPaint(&body, ink, 0.1f);
            AddDisc(&body, mouth, (Vector3){ 0, 0, -1 }, 0.036f, 8);
            SetPaint(&body, (Color){ 96, 98, 84, 255 }, 0.3f);
            AddDisc(&body, Vector3Add(mouth, (Vector3){ 0, 0, -0.004f }), (Vector3){ 0, 0, -1 }, 0.018f, 6);
        }
        SetPaint(&body, olive, 0.22f);
        for (int i = 0; i < 3; i++) AddTube(&body, (Vector3){ s * 1.55f, -0.36f, -0.50f + 0.76f * (float)i }, (Vector3){ s * 1.55f, -0.36f, -0.44f + 0.76f * (float)i }, 0.238f, 0.238f, 18, false);
        // The rack of the missiles: one cross with four rails.
        SetPaint(&body, darkSteel, 0.3f);
        AddBox(&body, (Vector3){ s * 2.20f, -0.38f, 0.28f }, (Vector3){ 0.05f, 0.42f, 1.15f });
        for (int i = 0; i < 2; i++) AddBox(&body, (Vector3){ s * 2.20f, -0.24f - 0.28f * (float)i, 0.28f }, (Vector3){ 0.16f, 0.035f, 1.30f });
        for (int m = 0; m < 4; m++) {
            Vector3 at = { s * (2.20f + (m % 2 == 0 ? -0.13f : 0.13f)), m < 2 ? -0.24f : -0.52f, -0.5f };
            SetPaint(&body, oliveDark, 0.3f);
            AddTube(&body, at, Vector3Add(at, (Vector3){ 0, 0, 1.5f }), 0.09f, 0.09f, 10, true);
            SetPaint(&body, glass, 1.0f);
            AddEllipsoid(&body, at, (Vector3){ 0.085f, 0.085f, 0.12f }, 6, 10);
            SetPaint(&body, (Color){ 196, 164, 60, 255 }, 0.3f);
            AddTube(&body, Vector3Add(at, (Vector3){ 0, 0, 0.34f }), Vector3Add(at, (Vector3){ 0, 0, 0.38f }), 0.092f, 0.092f, 10, false);
            SetPaint(&body, oliveDark, 0.3f);
            for (int f = 0; f < 8; f++) {       // Four long fins at the back and four small ones in front.
                float a = PI * 0.25f + PI * 0.5f * (float)f, reach = f < 4 ? 0.175f : 0.140f, start = f < 4 ? 0.98f : 0.44f, chord = f < 4 ? 0.46f : 0.16f;
                Vector3 out = { cosf(a), sinf(a), 0.0f };
                Vector3 p = Vector3Add(at, Vector3Scale(out, 0.085f)), q = Vector3Add(at, Vector3Scale(out, reach));
                AddQuad(&body, Vector3Add(p, (Vector3){ 0, 0, start }), Vector3Add(q, (Vector3){ 0, 0, start + chord * 0.3f }), Vector3Add(q, (Vector3){ 0, 0, start + chord }), Vector3Add(p, (Vector3){ 0, 0, start + chord }), (Vector3){ -out.y, out.x, 0 });
                AddQuad(&body, Vector3Add(p, (Vector3){ 0, 0, start }), Vector3Add(q, (Vector3){ 0, 0, start + chord * 0.3f }), Vector3Add(q, (Vector3){ 0, 0, start + chord }), Vector3Add(p, (Vector3){ 0, 0, start + chord }), (Vector3){ out.y, -out.x, 0 });
            }
        }
        SetPaint(&body, oliveDark, 0.4f);
        AddTube(&body, (Vector3){ s * 0.48f, -0.60f, -1.65f }, (Vector3){ s * 1.02f, -1.70f, -1.45f }, 0.08f, 0.06f, 8, false);
        AddTube(&body, (Vector3){ s * 0.48f, -0.10f, -1.95f }, (Vector3){ s * 0.95f, -1.55f, -1.48f }, 0.05f, 0.05f, 8, false);
        AddWheel(&body, (Vector3){ s * 1.06f, -1.80f, -1.45f }, 0.34f, 0.24f);
        // Brake, step on the leg, joints of the stub wing and the light on its end.
        SetPaint(&body, darkSteel, 0.5f);
        AddTube(&body, (Vector3){ s * 0.90f, -1.80f, -1.45f }, (Vector3){ s * 0.95f, -1.80f, -1.45f }, 0.17f, 0.17f, 14, true);
        AddTube(&body, (Vector3){ s * 0.53f, -0.62f, -1.58f }, (Vector3){ s * 0.98f, -1.62f, -1.40f }, 0.010f, 0.010f, 4, false);
        AddBox(&body, (Vector3){ s * 0.80f, -1.12f, -1.62f }, (Vector3){ 0.20f, 0.022f, 0.12f });
        SetPaint(&body, oliveDark, 0.2f);
        static const float ribs[] = { 0.30f, 0.62f, 0.88f }, spars[] = { 0.28f, 0.70f };
        AddWingJoints(&stub, ribs, COUNT_OF(ribs), 0.96f, 0.014f);
        SetPaint(&body, rivet, 0.3f);
        AddSparRivets(&stub, spars, COUNT_OF(spars), 0.06f, 0.96f, 22, 0.014f);
        Wing stabilator = { { 0.0f, 0.42f, 9.05f }, { s * 1.70f, 0.42f, 9.20f }, 0.95f, 0.75f, 0.10f, { 0, 1, 0 }, 0.0f, 0.0f };
        SetPaint(&body, olive, 0.22f);
        AddWing(&body, &stabilator, 1.0f);
        SetPaint(&body, oliveDark, 0.2f);
        AddWingJoints(&stabilator, ribs, COUNT_OF(ribs), 0.96f, 0.014f);
        SetPaint(&body, rivet, 0.3f);
        AddSparRivets(&stabilator, spars, COUNT_OF(spars), 0.10f, 0.96f, 20, 0.014f);
    }
    Wing fin = { { 0.0f, 0.55f, 8.35f }, { 0.0f, 2.95f, 9.70f }, 1.45f, 0.85f, 0.13f, { 1, 0, 0 }, 0.0f, 0.0f };
    SetPaint(&body, olive, 0.22f);
    AddWing(&body, &fin, 1.0f);
    SetPaint(&body, oliveDark, 0.4f);
    AddTube(&body, (Vector3){ 0, 0.50f, 9.15f }, (Vector3){ 0, -1.05f, 9.55f }, 0.055f, 0.045f, 8, false);
    AddWheel(&body, (Vector3){ 0, -1.18f, 9.58f }, 0.20f, 0.13f);
    AddTube(&body, (Vector3){ 0, 1.10f, 0.35f }, (Vector3){ 0, 2.02f, 0.35f }, 0.24f, 0.13f, 14, false);
    AddTube(&body, (Vector3){ 0, 2.0f, 0.35f }, (Vector3){ 0, 2.42f, 0.35f }, 0.07f, 0.07f, 10, false);
    // Drive shaft cover along the tail, and the number of the aircraft.
    AddTube(&body, (Vector3){ 0, 0.92f, 3.2f }, (Vector3){ 0, 0.92f, 8.6f }, 0.09f, 0.07f, 8, true);
    SetPaint(&body, ink, 0.2f);
    for (int side = -1; side <= 1; side += 2) {
        AddCenteredText((Hull){ hull, COUNT_OF(hull) }, (float)side, "508", 7.70f, 0.50f, 0.24f);
        AddCenteredText((Hull){ hull, COUNT_OF(hull) }, (float)side, "UNITED STATES ARMY", 5.45f, 0.40f, 0.17f);
    }
    // Hinges and bands of the shaft cover, joints of the fin and the gearbox of the tail rotor.
    SetPaint(&body, oliveDark, 0.3f);
    for (int i = 0; i < 7; i++) AddTube(&body, (Vector3){ 0, 0.92f, 3.45f + 0.80f * (float)i }, (Vector3){ 0, 0.92f, 3.49f + 0.80f * (float)i }, 0.096f, 0.094f, 8, false);
    for (int face = -1; face <= 1; face += 2) {
        for (int i = 0; i < 3; i++) AddWingSeam(&body, &fin, (float)face, 0.24f + 0.26f * (float)i, 0.04f, 0.24f + 0.26f * (float)i, 0.96f, 0.014f);
        AddWingSeam(&body, &fin, (float)face, 0.0f, 0.30f, 0.98f, 0.30f, 0.014f);
        SetPaint(&body, rivet, 0.3f);
        AddWingRivets(&body, &fin, (float)face, 0.04f, 0.34f, 0.96f, 0.34f, 26, 0.014f);
        AddWingRivets(&body, &fin, (float)face, 0.04f, 0.74f, 0.96f, 0.74f, 26, 0.014f);
        SetPaint(&body, oliveDark, 0.3f);
    }
    AddEllipsoid(&body, (Vector3){ 0.10f, 2.42f, 9.85f }, (Vector3){ 0.17f, 0.15f, 0.20f }, 8, 12);
    AddTube(&body, (Vector3){ 0.10f, 2.42f, 9.85f }, (Vector3){ 0.36f, 2.42f, 9.85f }, 0.055f, 0.045f, 10, true);
    // Ears that hear the radar of others, and the rods that move the main rotor.
    for (int side = -1; side <= 1; side += 2) {
        AddTube(&body, (Vector3){ 0.44f * (float)side, 0.10f, -4.50f }, (Vector3){ 0.52f * (float)side, 0.10f, -4.62f }, 0.055f, 0.045f, 10, true);
        AddTube(&body, (Vector3){ 0.10f * (float)side, 0.94f, 9.62f }, (Vector3){ 0.16f * (float)side, 0.94f, 9.74f }, 0.050f, 0.040f, 10, true);
        AddTube(&body, (Vector3){ 0.26f * (float)side, 1.34f, 0.12f }, (Vector3){ 0.22f * (float)side, 1.80f, 0.30f }, 0.024f, 0.024f, 6, false);
        AddTube(&body, (Vector3){ 0.26f * (float)side, 1.34f, 0.60f }, (Vector3){ 0.22f * (float)side, 1.80f, 0.44f }, 0.024f, 0.024f, 6, false);
    }
    // Launcher of flares, handles to climb and a second antenna below the tail.
    SetPaint(&body, oliveDark, 0.3f);
    AddBox(&body, (Vector3){ -0.30f, 0.36f, 6.95f }, (Vector3){ 0.14f, 0.24f, 0.34f });
    SetPaint(&body, ink, 0.2f);
    for (int i = 0; i < 6; i++) AddBox(&body, (Vector3){ -0.375f, 0.29f + 0.08f * (float)(i / 3), 6.86f + 0.09f * (float)(i % 3) }, (Vector3){ 0.01f, 0.055f, 0.065f });
    SetPaint(&body, steel, 0.4f);
    for (int side = -1; side <= 1; side += 2) for (int i = 0; i < 3; i++) AddBox(&body, (Vector3){ 0.57f * (float)side, 0.32f + 0.26f * (float)i, 0.62f }, (Vector3){ 0.05f, 0.025f, 0.20f });
    AddAntenna((Vector3){ 0, 0.06f, 5.2f }, -0.26f, 0.24f, oliveDark);
    AddBeacon((Vector3){ 0, 1.19f, 1.95f }, 0.05f);
    SetPaint(&body, olive, 0.22f);
    AddEllipsoid(&body, (Vector3){ 0, 2.62f, 0.35f }, (Vector3){ 0.62f, 0.24f, 0.62f }, 10, 24);    // Radar dome.
    SetPaint(&body, oliveDark, 0.3f);
    AddTube(&body, (Vector3){ 0, 2.605f, 0.35f }, (Vector3){ 0, 2.635f, 0.35f }, 0.625f, 0.625f, 28, false);

    AddBlades(4, 7.3f, 0.58f, 0.50f, 7.0f, ink, (Color){ 214, 180, 70, 255 }, false);
    AddRotorHub(4, 0.34f, 1.25f);
    FinishPart(model, PART_MAIN_ROTOR, (Vector3){ 0, 2.16f, 0.35f }, (Vector3){ 0, 1, 0 }, 0.0f);
    piece.transform = MatrixRotateY(90.0f * DEG2RAD);
    AddBlades(4, 1.40f, 0.26f, 0.24f, 10.0f, ink, ivory, true);
    FinishPart(model, PART_TAIL_ROTOR, (Vector3){ 0.32f, 2.42f, 9.85f }, (Vector3){ 1, 0, 0 }, 0.0f);
    model->discCenter = (Vector3){ 0, 2.10f, 0.35f };
    model->discRadius = 7.3f;
    AddLights(model, (Vector3){ 2.48f, 0.05f, 0.55f }, (Vector3){ 0.0f, 3.0f, 10.4f }, 0.06f);
    SetWheels(model, (Vector3){ 0, -1.38f, 9.58f }, (Vector3){ 1.06f, -2.14f, -1.45f });
}

// --- H145 ------------------------------------------------------------------

static Paint PaintH145(Vector3 p, float angle) {
    float side = fabsf(cosf(angle));
    if (p.z < -0.72f && p.y > -0.30f && p.y < 0.92f) {
        bool frame = side < 0.07f || (p.z > -1.32f && p.z < -1.22f);
        if (!frame && p.y > -0.12f) return ClearGlass();
    }
    if (p.z > -0.60f && p.z < 1.75f && p.y > 0.12f && p.y < 0.78f && side > 0.4f) {
        bool frame = p.z > 0.45f && p.z < 0.60f;
        if (!frame) return ClearGlass();
    }
    float sweep = p.y + 0.10f * p.z;
    if (sweep < 0.05f && sweep > -0.12f && p.z > -0.60f) return Glossy(ivory);
    return Glossy(sweep >= 0.05f ? red : (Color){ 226, 196, 60, 255 });
}

static void BuildH145(AircraftModel *model) {
    static const Section hull[] = {
        { -2.95f, -0.22f, 0.10f, 0.10f, 0.12f, 2.2f }, { -2.70f, -0.18f, 0.46f, 0.34f, 0.36f, 2.4f }, { -2.25f, -0.10f, 0.68f, 0.62f, 0.56f, 2.6f },
        { -1.70f, 0.0f, 0.80f, 0.86f, 0.72f, 2.8f }, { -1.32f, 0.02f, 0.84f, 0.96f, 0.78f, 2.9f }, { -1.22f, 0.02f, 0.85f, 0.98f, 0.79f, 2.9f },
        { -0.72f, 0.02f, 0.87f, 1.04f, 0.82f, 3.0f }, { -0.60f, 0.02f, 0.87f, 1.05f, 0.82f, 3.0f }, { 0.45f, 0.02f, 0.87f, 1.06f, 0.82f, 3.0f },
        { 0.60f, 0.02f, 0.87f, 1.06f, 0.82f, 3.0f }, { 1.75f, 0.06f, 0.84f, 1.02f, 0.78f, 3.0f }, { 2.40f, 0.20f, 0.70f, 0.86f, 0.66f, 2.8f },
        { 3.20f, 0.45f, 0.42f, 0.52f, 0.46f, 2.4f }, { 4.40f, 0.60f, 0.26f, 0.32f, 0.30f, 2.2f }, { 6.60f, 0.72f, 0.20f, 0.24f, 0.24f, 2.1f },
        { 7.60f, 0.78f, 0.12f, 0.16f, 0.16f, 2.0f },
    };
    AddLoft(&body, hull, COUNT_OF(hull), 40, PaintH145);
    static const Color seam = { 120, 24, 24, 255 };
    const Hull whole = { hull, COUNT_OF(hull) };
    static const Section cowling[] = {
        { -0.75f, 1.05f, 0.30f, 0.16f, 0.16f, 2.6f }, { -0.30f, 1.12f, 0.62f, 0.34f, 0.28f, 3.0f }, { 1.20f, 1.12f, 0.68f, 0.40f, 0.30f, 3.0f },
        { 2.30f, 1.02f, 0.52f, 0.30f, 0.26f, 2.8f }, { 2.90f, 0.92f, 0.28f, 0.14f, 0.16f, 2.4f },
    };
    SetPaint(&body, red, 0.55f);
    AddLoft(&body, cowling, COUNT_OF(cowling), 28, NULL);
    SetPaint(&body, seam, 0.3f);
    AddHullSeam(&body, cowling, COUNT_OF(cowling), 0.45f, 0.0f, 0.45f, PI, 0.014f);
    AddHullSeam(&body, cowling, COUNT_OF(cowling), 1.45f, 0.0f, 1.45f, PI, 0.014f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 3.25f, -PI * 0.5f, 3.25f, PI * 1.5f, 0.014f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 4.55f, -PI * 0.5f, 4.55f, PI * 1.5f, 0.014f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 6.45f, -PI * 0.5f, 6.45f, PI * 1.5f, 0.014f);
    static const Color rivet = { 142, 34, 32, 255 };
    static const float rings[] = { 3.25f, 4.55f, 6.45f };
    const Hull roof = { cowling, COUNT_OF(cowling) };
    SetPaint(&body, rivet, 0.4f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -90.0f, 262.0f, 28, 0.03f, 0.013f);
    // The two doors at the back, where the stretcher goes in, with their hinges and handle.
    SetPaint(&body, seam, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 1.95f, -84.0f * DEG2RAD, 3.10f, -84.0f * DEG2RAD, 0.014f);
    // Weather radar behind the tip of the nose, tubes that feel the air and the lamp below.
    AddHullSeam(&body, hull, COUNT_OF(hull), -2.66f, 0.0f, -2.66f, 2.0f * PI, 0.014f);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        SetPaint(&body, seam, 0.3f);
        AddDoor(whole, s, 1.95f, 3.05f, -62.0f, 34.0f, 0.014f);
        AddHatch(roof, s, -0.18f, 0.40f, 34.0f, 66.0f, 0.012f, 5);
        AddHatch(roof, s, 0.52f, 1.38f, 34.0f, 66.0f, 0.012f, 6);
        AddHatch(whole, s, 3.40f, 3.80f, -30.0f, 6.0f, 0.012f, 3);
        AddGrille(roof, s, -0.52f, -0.24f, 6.0f, 44.0f, 6, ink, red);       // Air for the engines.
        AddGrille(roof, s, 1.55f, 2.05f, 4.0f, 30.0f, 7, ink, red);
        SetPaint(&body, darkSteel, 0.5f);
        AddTube(&body, (Vector3){ s * 0.40f, -0.24f, -2.66f }, (Vector3){ s * 0.46f, -0.27f, -2.72f }, 0.014f, 0.014f, 5, false);
        AddTube(&body, (Vector3){ s * 0.46f, -0.27f, -2.70f }, (Vector3){ s * 0.46f, -0.27f, -2.95f }, 0.014f, 0.008f, 6, true);
        AddScoop(GetHullSkin(cowling, COUNT_OF(cowling), 1.62f, GetSideAngle(s, 62.0f), &(Vector3){ 0 }), 0.0f, 0.16f, 0.07f, 0.30f, red);
        SetPaint(&body, darkSteel, 0.5f);
        // Handles of the doors, and hinges of the front one.
        AddBox(&body, Vector3Add(GetHullSide(hull, COUNT_OF(hull), 0.36f, 0.02f, s), (Vector3){ s * 0.012f, 0, 0 }), (Vector3){ 0.024f, 0.030f, 0.15f });
        AddBox(&body, Vector3Add(GetHullSide(hull, COUNT_OF(hull), 0.72f, 0.02f, s), (Vector3){ s * 0.012f, 0, 0 }), (Vector3){ 0.024f, 0.030f, 0.15f });
        for (int i = 0; i < 2; i++) AddBox(&body, Vector3Add(GetHullSide(hull, COUNT_OF(hull), -0.70f, -0.36f + 0.40f * (float)i, s), (Vector3){ s * 0.010f, 0, 0 }), (Vector3){ 0.022f, 0.06f, 0.05f });
        for (int i = 0; i < 2; i++) AddBox(&body, Vector3Add(GetHullSide(hull, COUNT_OF(hull), 1.92f, -0.20f + 0.52f * (float)i, s), (Vector3){ s * 0.010f, 0, 0 }), (Vector3){ 0.022f, 0.10f, 0.04f });
        SetPaint(&body, rivet, 0.4f);
        AddHullRivets(&body, hull, COUNT_OF(hull), 3.35f, GetSideAngle(s, 40.0f), 7.30f, GetSideAngle(s, 40.0f), 46, 0.013f);
        AddHullRivets(&body, hull, COUNT_OF(hull), 3.35f, GetSideAngle(s, -40.0f), 7.30f, GetSideAngle(s, -40.0f), 46, 0.013f);
    }
    SetPaint(&body, darkSteel, 0.4f);
    AddBox(&body, (Vector3){ 0, 0.93f, -1.62f }, (Vector3){ 0.022f, 0.32f, 0.12f });       // Blades that cut wires, above and below.
    AddBox(&body, (Vector3){ 0, -0.86f, -1.80f }, (Vector3){ 0.022f, 0.34f, 0.12f });
    // The shaft of the tail rotor runs below a cover on the boom.
    SetPaint(&body, red, 0.55f);
    AddTube(&body, (Vector3){ 0, 0.99f, 2.95f }, (Vector3){ 0, 0.94f, 7.35f }, 0.085f, 0.065f, 10, true);
    SetPaint(&body, seam, 0.3f);
    for (int i = 0; i < 5; i++) AddTube(&body, (Vector3){ 0, 0.985f - 0.0091f * (float)i, 3.50f + 0.80f * (float)i }, (Vector3){ 0, 0.985f - 0.0091f * (float)i, 3.53f + 0.80f * (float)i }, 0.090f - 0.0036f * (float)i, 0.090f - 0.0036f * (float)i, 10, false);
    AddLandingLight((Vector3){ 0.30f, -0.42f, -2.60f }, 0.055f);
    AddBeacon((Vector3){ 0, 1.52f, 1.35f }, 0.045f);
    // Pilot on the right, as in most helicopters, a crew member on the left and seats behind.
    SetPaint(&body, cabin, 0.1f);
    AddQuad(&body, (Vector3){ -0.48f, -0.30f, -2.35f }, (Vector3){ 0.48f, -0.30f, -2.35f }, (Vector3){ 0.74f, -0.30f, -1.40f }, (Vector3){ -0.74f, -0.30f, -1.40f }, (Vector3){ 0, 1, 0 });
    AddCabin(0.77f, -1.40f, 1.75f, -0.30f, 0.10f, cabin);
    AddBulkhead(0.66f, 1.76f, -0.28f, 0.80f, cloth);
    AddDashboard((Vector3){ 0, 0.02f, -1.98f }, 0.42f, 0.30f, 4);
    for (int side = -1; side <= 1; side += 2) {
        Vector3 head = { 0.38f * (float)side, 0.52f, -1.12f };
        AddSeat(head, cloth, false);
        AddPerson(head, JET_HELMET, side > 0 ? (Color){ 204, 62, 40, 255 } : (Color){ 220, 180, 60, 255 }, ivory);
        AddSeat((Vector3){ head.x, 0.48f, 0.35f }, cloth, false);
        AddSeat((Vector3){ head.x, 0.48f, 1.30f }, cloth, false);
    }
    // Wipers, radio antennas, the searchlight and the rescue winch.
    SetPaint(&body, ink, 0.3f);
    for (int side = -1; side <= 1; side += 2) {
        Vector3 low = GetHullPoint(hull, COUNT_OF(hull), -2.55f, (90.0f - 20.0f * (float)side) * DEG2RAD), high = GetHullPoint(hull, COUNT_OF(hull), -2.05f, (90.0f - 38.0f * (float)side) * DEG2RAD);
        AddTube(&body, Vector3Add(low, (Vector3){ 0, 0.03f, -0.03f }), Vector3Add(high, (Vector3){ 0, 0.03f, -0.03f }), 0.012f, 0.012f, 5, false);
    }
    AddAntenna((Vector3){ 0, 0.94f, 3.6f }, 0.30f, 0.24f, ink);
    AddAntenna((Vector3){ 0, 0.86f, 5.0f }, 0.22f, 0.20f, ink);
    SetPaint(&body, darkSteel, 0.6f);
    AddTube(&body, (Vector3){ -0.32f, -0.80f, -1.35f }, (Vector3){ -0.32f, -0.86f, -1.62f }, 0.13f, 0.14f, 12, true);
    SetGlow(&body, (Color){ 255, 246, 222, 255 }, 0.6f);
    AddDisc(&body, (Vector3){ -0.32f, -0.862f, -1.628f }, (Vector3){ 0, -0.2f, -1 }, 0.12f, 12);
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, (Vector3){ 0.78f, 1.02f, 0.10f }, (Vector3){ 1.22f, 1.10f, 0.10f }, 0.05f, 0.05f, 8, true);
    SetPaint(&body, (Color){ 226, 196, 60, 255 }, 0.4f);
    AddTube(&body, (Vector3){ 1.22f, 1.10f, -0.06f }, (Vector3){ 1.22f, 1.10f, 0.26f }, 0.11f, 0.11f, 12, true);
    SetPaint(&body, darkSteel, 0.6f);       // Cable, its weight and the hook.
    AddTube(&body, (Vector3){ 1.22f, 1.00f, 0.10f }, (Vector3){ 1.22f, 0.62f, 0.10f }, 0.006f, 0.006f, 4, false);
    AddTube(&body, (Vector3){ 1.22f, 0.66f, 0.10f }, (Vector3){ 1.22f, 0.56f, 0.10f }, 0.026f, 0.034f, 8, true);
    AddRing(&body, (Vector3){ 1.22f, 0.51f, 0.10f }, (Vector3){ 0, 0, 1 }, 0.032f, 0.008f, 10, 4);
    AddTube(&body, (Vector3){ 0.80f, 0.86f, 0.10f }, (Vector3){ 1.16f, 1.04f, 0.10f }, 0.022f, 0.022f, 6, false);
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        SetPaint(&body, darkSteel, 0.6f);
        AddTube(&body, (Vector3){ s * 0.42f, 1.18f, 1.9f }, (Vector3){ s * 0.72f, 1.32f, 2.6f }, 0.16f, 0.14f, 12, false);
        AddDuct(&body, (Vector3){ s * 0.72f, 1.32f, 2.6f }, (Vector3){ s * 0.60f, 1.264f, 2.32f }, 0.135f, 0.125f, 12);
        SetPaint(&body, ink, 0.1f);
        AddDisc(&body, (Vector3){ s * 0.61f, 1.27f, 2.35f }, (Vector3){ s * 0.38f, 0.18f, 0.90f }, 0.125f, 12);
        model->exhausts[model->exhaustCount++] = (Vector3){ s * 0.72f, 1.32f, 2.65f };
        // Skids.
        SetPaint(&body, steel, 0.5f);
        AddTube(&body, (Vector3){ s * 1.10f, -1.68f, -1.75f }, (Vector3){ s * 1.10f, -1.68f, 1.75f }, 0.065f, 0.065f, 10, true);
        SetPaint(&body, darkSteel, 0.4f);
        for (int i = 0; i < 4; i++) AddBox(&body, (Vector3){ s * 1.10f, -1.728f, -1.35f + 0.90f * (float)i }, (Vector3){ 0.09f, 0.034f, 0.42f });        // Shoes that wear out instead.
        for (int i = 0; i < 2; i++) AddTube(&body, (Vector3){ s * 1.10f, -1.67f, -1.05f + 2.10f * (float)i }, (Vector3){ s * 1.10f, -1.67f, -0.95f + 2.10f * (float)i }, 0.085f, 0.085f, 10, true);
        SetPaint(&body, steel, 0.5f);
        AddTube(&body, (Vector3){ s * 1.10f, -1.68f, -1.75f }, (Vector3){ s * 1.10f, -1.45f, -2.10f }, 0.065f, 0.050f, 10, true);
        AddTube(&body, (Vector3){ s * 0.55f, -0.72f, -1.0f }, (Vector3){ s * 1.10f, -1.66f, -1.0f }, 0.055f, 0.055f, 8, false);
        AddTube(&body, (Vector3){ s * 0.55f, -0.72f, 1.1f }, (Vector3){ s * 1.10f, -1.66f, 1.1f }, 0.055f, 0.055f, 8, false);
        Wing stabilizer = { { s * 0.12f, 0.66f, 5.35f }, { s * 1.35f, 0.66f, 5.45f }, 0.72f, 0.62f, 0.10f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing plate = { { s * 1.35f, 0.25f, 5.45f }, { s * 1.35f, 1.15f, 5.70f }, 0.80f, 0.55f, 0.08f, { 1, 0, 0 }, 0.0f, 0.0f };
        SetPaint(&body, ivory, 0.5f);
        AddWing(&body, &stabilizer, 1.0f);
        SetPaint(&body, red, 0.5f);
        AddWing(&body, &plate, 1.0f);
        static const float ribs[] = { 0.35f, 0.70f }, spars[] = { 0.25f, 0.72f };
        SetPaint(&body, seam, 0.3f);
        AddWingJoints(&plate, ribs, COUNT_OF(ribs), 0.96f, 0.012f);
        SetPaint(&body, (Color){ 176, 172, 164, 255 }, 0.4f);
        AddWingJoints(&stabilizer, ribs, COUNT_OF(ribs), 0.96f, 0.012f);
        AddSparRivets(&stabilizer, spars, COUNT_OF(spars), 0.08f, 0.96f, 18, 0.012f);
        // Doors, their rail and the lettering of the tail.
        SetPaint(&body, seam, 0.3f);
        AddDoor(whole, s, -0.68f, 0.50f, -40.0f, 62.0f, 0.016f);
        AddDoor(whole, s, 0.56f, 1.82f, -40.0f, 62.0f, 0.016f);
        SetPaint(&body, darkSteel, 0.5f);
        AddHullSeam(&body, hull, COUNT_OF(hull), 1.84f, GetSideAngle(s, 4.0f), 2.75f, GetSideAngle(s, 4.0f), 0.030f);
        SetPaint(&body, ivory, 0.4f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "RESCUE", s > 0.0f ? 5.15f : 3.85f, 0.56f, 0.20f);
        // Cross beams that hold the skids, and a step.
        SetPaint(&body, steel, 0.5f);
        AddBox(&body, (Vector3){ s * 1.02f, -1.20f, -0.20f }, (Vector3){ 0.22f, 0.025f, 1.30f });
        AddTube(&body, (Vector3){ s * 0.84f, -1.22f, -0.75f }, (Vector3){ s * 1.02f, -1.20f, -0.75f }, 0.02f, 0.02f, 6, false);
        // A white cross on each door.
        SetPaint(&body, ivory, 0.3f);
        AddBox(&body, (Vector3){ s * 0.868f, -0.42f, 1.15f }, (Vector3){ 0.02f, 0.46f, 0.15f });
        AddBox(&body, (Vector3){ s * 0.868f, -0.42f, 1.15f }, (Vector3){ 0.02f, 0.15f, 0.46f });
    }
    // Shrouded tail rotor.
    SetPaint(&body, red, 0.55f);
    AddRing(&body, (Vector3){ 0, 1.02f, 7.95f }, (Vector3){ 1, 0, 0 }, 0.70f, 0.15f, 32, 10);
    SetPaint(&body, darkSteel, 0.4f);
    for (int i = 0; i < 10; i++) {      // Fixed blades that straighten the air behind the rotor.
        float a = ((float)i + 0.3f) / 10.0f * 2.0f * PI;
        AddTube(&body, (Vector3){ -0.08f, 1.02f + sinf(a) * 0.12f, 7.95f + cosf(a) * 0.12f }, (Vector3){ -0.08f, 1.02f + sinf(a + 0.25f) * 0.60f, 7.95f + cosf(a + 0.25f) * 0.60f }, 0.022f, 0.016f, 5, false);
    }
    SetPaint(&body, red, 0.55f);
    Wing fin = { { 0.0f, 1.55f, 7.60f }, { 0.0f, 2.55f, 8.35f }, 1.05f, 0.62f, 0.12f, { 1, 0, 0 }, 0.0f, 0.0f };
    AddWing(&body, &fin, 1.0f);
    SetPaint(&body, darkSteel, 0.5f);
    AddTube(&body, (Vector3){ -0.10f, 1.02f, 7.95f }, (Vector3){ 0.10f, 1.02f, 7.95f }, 0.14f, 0.14f, 14, true);
    AddTube(&body, (Vector3){ 0, 1.02f, 7.95f }, (Vector3){ 0, 0.42f, 7.75f }, 0.05f, 0.05f, 6, false);
    // The rail that saves the tail in a hard landing, and joints on the shroud and the fin.
    AddTube(&body, (Vector3){ 0, 0.62f, 7.10f }, (Vector3){ 0, 0.02f, 7.75f }, 0.024f, 0.024f, 7, false);
    AddTube(&body, (Vector3){ 0, 0.02f, 7.75f }, (Vector3){ 0, 0.06f, 8.15f }, 0.024f, 0.024f, 7, true);
    AddTube(&body, (Vector3){ 0, 0.02f, 7.78f }, (Vector3){ 0, 0.22f, 7.90f }, 0.018f, 0.018f, 6, false);
    SetPaint(&body, seam, 0.3f);
    for (int face = -1; face <= 1; face += 2) {
        AddWingSeam(&body, &fin, (float)face, 0.30f, 0.04f, 0.30f, 0.96f, 0.012f);
        AddWingSeam(&body, &fin, (float)face, 0.86f, 0.04f, 0.86f, 0.96f, 0.012f);
        AddWingSeam(&body, &fin, (float)face, 0.05f, 0.70f, 0.95f, 0.70f, 0.012f);
        SetPaint(&body, rivet, 0.4f);
        for (int i = 0; i < 20; i++) {      // Screws around the ring.
            float a = (float)i / 20.0f * 2.0f * PI;
            AddDisc(&body, (Vector3){ 0.1525f * (float)face, 1.02f + sinf(a) * 0.70f, 7.95f + cosf(a) * 0.70f }, (Vector3){ (float)face, 0, 0 }, 0.010f, 5);
        }
        SetPaint(&body, seam, 0.3f);
    }
    SetPaint(&body, darkSteel, 0.5f);
    AddTube(&body, (Vector3){ 0, 1.35f, 0.25f }, (Vector3){ 0, 1.92f, 0.25f }, 0.20f, 0.10f, 14, false);

    AddBlades(5, 5.4f, 0.36f, 0.30f, 7.0f, ink, ivory, false);
    AddRotorHub(5, 0.26f, 0.95f);
    FinishPart(model, PART_MAIN_ROTOR, (Vector3){ 0, 1.92f, 0.25f }, (Vector3){ 0, 1, 0 }, 0.0f);
    piece.transform = MatrixRotateY(90.0f * DEG2RAD);
    AddBlades(8, 0.56f, 0.12f, 0.12f, 20.0f, darkSteel, steel, true);
    FinishPart(model, PART_TAIL_ROTOR, (Vector3){ 0, 1.02f, 7.95f }, (Vector3){ 1, 0, 0 }, 0.0f);
    model->discCenter = (Vector3){ 0, 1.88f, 0.25f };
    model->discRadius = 5.4f;
    AddLights(model, (Vector3){ 1.40f, 0.70f, 5.75f }, (Vector3){ 0.0f, 2.58f, 9.0f }, 0.05f);
    SetWheels(model, (Vector3){ 0, -1.745f, -1.75f }, (Vector3){ 1.10f, -1.745f, 1.75f });
}

// --- Cockpits --------------------------------------------------------------

// The pilot's eyes are at the origin.
static void AddGauge(float x, float y, float z, float radius) {
    SetPaint(&body, (Color){ 12, 13, 15, 255 }, 0.3f);
    AddDisc(&body, (Vector3){ x, y, z }, (Vector3){ 0, 0, 1 }, radius, 24);
    SetGlow(&body, (Color){ 150, 156, 150, 255 }, 0.5f);
    for (int i = 0; i < 10; i++) {
        float a = (float)i / 10.0f * 2.0f * PI;
        AddBox(&body, (Vector3){ x + cosf(a) * radius * 0.8f, y + sinf(a) * radius * 0.8f, z + 0.004f }, (Vector3){ 0.005f, 0.005f, 0.004f });
    }
}

typedef struct PanelLayout { float half, top, z, radius; int gauges; } PanelLayout;

static const PanelLayout panels[COCKPIT_COUNT] = {
    [COCKPIT_LIGHT] = { 0.62f, -0.27f, -0.92f, 0.074f, 6 },
    [COCKPIT_FIGHTER] = { 0.42f, -0.30f, -0.80f, 0.066f, 4 },
    [COCKPIT_WIDE] = { 1.05f, -0.27f, -0.92f, 0.074f, 8 },
};

static Vector3 GetGaugeCenter(const PanelLayout *layout, int index) {
    float x = ((float)index + 0.5f) / (float)layout->gauges * 2.0f - 1.0f;
    return (Vector3){ x * layout->half * 0.86f, layout->top - 0.14f, layout->z + 0.055f };
}

static void BuildCockpit(CockpitKind kind) {
    const Color frame = { 44, 46, 52, 255 }, panel = { 30, 32, 37, 255 };
    const PanelLayout *layout = &panels[kind];
    float half = layout->half, top = layout->top, z = layout->z;
    // Panel with a curved glare shield.
    SetPaint(&body, panel, 0.15f);
    AddBox(&body, (Vector3){ 0, top - 0.25f, z }, (Vector3){ half * 2.0f, 0.42f, 0.10f });
    SetPaint(&body, frame, 0.1f);
    for (int i = 0; i < 14; i++) {
        float a = ((float)i / 14.0f - 0.5f) * 2.0f, b = ((float)(i + 1) / 14.0f - 0.5f) * 2.0f;
        float ya = top + 0.05f * (1.0f - a * a), yb = top + 0.05f * (1.0f - b * b);
        AddQuad(&body, (Vector3){ a * half, ya, z + 0.14f }, (Vector3){ b * half, yb, z + 0.14f }, (Vector3){ b * half, yb + 0.012f, z - 0.45f }, (Vector3){ a * half, ya + 0.012f, z - 0.45f }, (Vector3){ 0, 1, 0 });
        AddQuad(&body, (Vector3){ a * half, ya, z + 0.14f }, (Vector3){ b * half, yb, z + 0.14f }, (Vector3){ b * half, yb - 0.03f, z + 0.13f }, (Vector3){ a * half, ya - 0.03f, z + 0.13f }, (Vector3){ 0, 0, 1 });
    }
    for (int i = 0; i < layout->gauges; i++) {
        Vector3 center = GetGaugeCenter(layout, i);
        AddGauge(center.x, center.y, center.z, layout->radius);
    }
    if (kind == COCKPIT_FIGHTER) {
        // Canopy bow and the frame of the head-up display.
        SetPaint(&body, frame, 0.2f);
        AddRing(&body, (Vector3){ 0, -0.22f, -0.62f }, (Vector3){ 0, 0.25f, 1 }, 0.66f, 0.020f, 40, 6);
        for (int side = -1; side <= 1; side += 2) {
            float s = (float)side;
            AddTube(&body, (Vector3){ s * 0.13f, top + 0.03f, z + 0.02f }, (Vector3){ s * 0.13f, top + 0.24f, z - 0.05f }, 0.006f, 0.006f, 6, false);
            AddTube(&body, (Vector3){ s * 0.62f, -0.36f, -0.55f }, (Vector3){ s * 0.52f, -0.40f, 0.6f }, 0.05f, 0.05f, 8, false);
        }
    } else {
        // Windshield pillars and roof.
        float pillar = half * 1.02f, roof = kind == COCKPIT_LIGHT ? 0.40f : 0.52f;
        SetPaint(&body, frame, 0.2f);
        for (int side = -1; side <= 1; side += 2) {
            float s = (float)side;
            AddTube(&body, (Vector3){ s * pillar, top - 0.02f, z - 0.35f }, (Vector3){ s * pillar * 0.92f, roof, -0.42f }, 0.030f, 0.030f, 8, false);
            AddTube(&body, (Vector3){ s * pillar * 0.92f, roof, -0.42f }, (Vector3){ s * pillar * 0.92f, roof, 0.7f }, 0.040f, 0.040f, 8, false);
            AddBox(&body, (Vector3){ s * pillar * 1.04f, top - 0.30f, -0.20f }, (Vector3){ 0.05f, 0.56f, 1.8f });
        }
        AddTube(&body, (Vector3){ -pillar * 0.92f, roof, -0.42f }, (Vector3){ pillar * 0.92f, roof, -0.42f }, 0.035f, 0.035f, 8, false);
        AddBox(&body, (Vector3){ 0, roof + 0.05f, 0.20f }, (Vector3){ pillar * 1.9f, 0.04f, 1.2f });
        if (kind == COCKPIT_WIDE) AddTube(&body, (Vector3){ 0, top + 0.05f, z - 0.45f }, (Vector3){ 0, roof, -0.42f }, 0.022f, 0.022f, 8, false);
    }
}

static CockpitKind GetCockpitKind(AircraftId id) {
    switch (id) {
        case AIRCRAFT_EXTRA: case AIRCRAFT_SPITFIRE: case AIRCRAFT_F16: case AIRCRAFT_SR71: return COCKPIT_FIGHTER;
        case AIRCRAFT_A320: case AIRCRAFT_H145: return COCKPIT_WIDE;
        case AIRCRAFT_CESSNA: case AIRCRAFT_APACHE: case AIRCRAFT_COUNT: default: return COCKPIT_LIGHT;
    }
}

void DrawCockpitModel(const Flight *flight, Matrix transform, void (*render)(Mesh mesh, Matrix transform)) {
    CockpitKind kind = GetCockpitKind(flight->id);
    const PanelLayout *layout = &panels[kind];
    render(cockpits[kind], transform);
    // Every reading goes from 0 to 1: speed, power, altitude, climb, load, bank, oil and fuel.
    const float readings[8] = {
        flight->airspeed / flight->spec->maxSpeed, flight->power, fmodf(flight->altitude, 1000.0f) / 1000.0f, 0.5f + flight->verticalSpeed / 60.0f,
        0.3f + flight->gLoad / 14.0f, 0.5f + flight->bank / (2.0f * PI), 0.72f, 0.60f,
    };
    for (int i = 0; i < layout->gauges; i++) {
        Vector3 center = GetGaugeCenter(layout, i);
        float angle = (225.0f - 270.0f * Saturate(readings[i])) * DEG2RAD;
        Matrix local = MatrixMultiply(MatrixMultiply(MatrixScale(layout->radius, layout->radius, layout->radius), MatrixRotateZ(angle)), MatrixTranslate(center.x, center.y, center.z + 0.006f));
        render(needleMesh, MatrixMultiply(local, transform));
    }
}

// --- Public functions ------------------------------------------------------

static bool building;

static void (*const builders[AIRCRAFT_COUNT])(AircraftModel *) = {
    BuildCessna, BuildExtra, BuildSpitfire, BuildF16, BuildSR71, BuildA320, BuildApache, BuildH145,
};

static void BuildAircraft(AircraftId id, AircraftModel *model) {
    *model = (AircraftModel){ 0 };
    ResetBuilder(&body);
    ResetBuilder(&piece);
    surfaceLines = (SurfaceLines){ 0 };
    builders[id](model);
}

// Runs in the worker: it only fills memory.
static void BuildModels(void) {
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        BuildAircraft((AircraftId)i, &models[i]);
        models[i].glass = TakeGlass(&body);
        models[i].body = TakeMesh(&body);
    }
    for (int i = 0; i < COCKPIT_COUNT; i++) {
        ResetBuilder(&body);
        BuildCockpit((CockpitKind)i);
        cockpits[i] = TakeMesh(&body);
    }
    ResetBuilder(&body);
    SetGlow(&body, (Color){ 236, 132, 84, 255 }, 0.7f);
    AddTube(&body, (Vector3){ -0.15f, 0, 0 }, (Vector3){ 0.78f, 0, 0 }, 0.06f, 0.02f, 4, false);
    needleMesh = TakeMesh(&body);
    FreeBuilder(&body);
    FreeBuilder(&piece);
}

void CollectAircraft(AircraftId id, MeshBuilder *to, ShapeLog *log, Vector3 wheels[3]) {
    static const ShapeKind kinds[] = {
        [PART_PROPELLER] = SHAPE_PROPELLER, [PART_MAIN_ROTOR] = SHAPE_ROTOR, [PART_TAIL_ROTOR] = SHAPE_TAIL_ROTOR,
        [PART_AILERON_LEFT] = SHAPE_AILERON, [PART_AILERON_RIGHT] = SHAPE_AILERON, [PART_FLAP] = SHAPE_FLAP, [PART_ELEVATOR] = SHAPE_ELEVATOR,
        [PART_RUDDER] = SHAPE_RUDDER, [PART_GEAR] = SHAPE_GEAR, [PART_FLAME] = SHAPE_HIDDEN, [PART_WELL] = SHAPE_HIDDEN, [PART_LAMP] = SHAPE_OTHER,
    };
    static AircraftModel model;
    *log = (ShapeLog){ 0 };
    body.log = log;
    BuildAircraft(id, &model);
    body.log = NULL;
    *to = body;
    body = (MeshBuilder){ 0 };
    for (int i = 0; i < model.partCount; i++) {
        const ModelPart *part = &model.parts[i];
        AppendMesh(to, part->mesh, part->pivot, kinds[part->kind]);
        FreeMeshCopy(&model.parts[i].mesh);
    }
    for (int i = 0; i < 3; i++) wheels[i] = model.wheels[i];
    FreeBuilder(&piece);
}

void StartAircraftModels(void) {
    building = true;
    StartWork(BuildModels);
}

void LoadAircraftModels(void) {
    if (!building) StartAircraftModels();
    while (!IsWorkDone()) {
        AnswerSystem();
        WaitTime(0.002);
    }
    FinishWork();
    building = false;
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        SendMesh(&models[i].body);
        SendMesh(&models[i].glass);
        for (int p = 0; p < models[i].partCount; p++) SendMesh(&models[i].parts[p].mesh);
        AnswerSystem();
    }
    for (int i = 0; i < COCKPIT_COUNT; i++) SendMesh(&cockpits[i]);
    SendMesh(&needleMesh);
}

void UnloadAircraftModels(void) {
    for (int i = 0; i < COCKPIT_COUNT; i++) UnloadMesh(cockpits[i]);
    UnloadMesh(needleMesh);
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        UnloadMesh(models[i].body);
        if (models[i].glass.vertexCount > 0) UnloadMesh(models[i].glass);
        for (int p = 0; p < models[i].partCount; p++) UnloadMesh(models[i].parts[p].mesh);
        models[i] = (AircraftModel){ 0 };
    }
}

const AircraftModel *GetAircraftModel(AircraftId id) { return &models[(int)id >= 0 && id < AIRCRAFT_COUNT ? id : AIRCRAFT_CESSNA]; }

int CountAircraftTriangles(AircraftId id) {
    const AircraftModel *model = GetAircraftModel(id);
    int count = model->body.triangleCount + model->glass.triangleCount;
    for (int p = 0; p < model->partCount; p++) count += model->parts[p].mesh.triangleCount;
    return count;
}

AircraftPose GetFlightPose(const Flight *flight) {
    AircraftPose pose = { .gear = flight->gear, .flaps = flight->flaps, .elevator = flight->elevator, .aileron = flight->aileron,
                          .rudder = flight->rudder, .power = flight->power, .rotorAngle = flight->rotorAngle };
    Matrix rotation = QuaternionToMatrix(flight->attitude);
    float lift = 0.0f;
    if (flight->onGround) {
        // Rest the lowest wheel exactly on the surface, whatever the attitude.
        const AircraftModel *model = GetAircraftModel(flight->id);
        float lowest = 1.0e6f;
        for (int i = 0; i < 3; i++) lowest = fminf(lowest, Vector3Transform(model->wheels[i], rotation).y);
        lift = flight->ground.height - (flight->position.y + lowest);
    }
    pose.transform = MatrixMultiply(rotation, MatrixTranslate(flight->position.x, flight->position.y + lift, flight->position.z));
    return pose;
}

void DrawAircraftGlass(AircraftId id, const AircraftPose *pose, void (*render)(Mesh mesh, Matrix transform)) {
    const AircraftModel *model = GetAircraftModel(id);
    if (model->glass.vertexCount > 0) render(model->glass, pose->transform);
}

void DrawAircraftModel(AircraftId id, const AircraftPose *pose, void (*render)(Mesh mesh, Matrix transform)) {
    const AircraftModel *model = GetAircraftModel(id);
    render(model->body, pose->transform);
    for (int i = 0; i < model->partCount; i++) {
        const ModelPart *part = &model->parts[i];
        float angle = 0.0f;
        Vector3 scale = { 1, 1, 1 };
        switch (part->kind) {
            case PART_PROPELLER: angle = pose->rotorAngle; break;
            case PART_MAIN_ROTOR: angle = pose->rotorAngle; break;
            case PART_TAIL_ROTOR: angle = pose->rotorAngle * 4.0f; break;
            case PART_AILERON_RIGHT: angle = -pose->aileron * part->travel * DEG2RAD; break;
            case PART_AILERON_LEFT: angle = pose->aileron * part->travel * DEG2RAD; break;
            case PART_FLAP: angle = pose->flaps * part->travel * DEG2RAD; break;
            case PART_ELEVATOR: angle = -pose->elevator * part->travel * DEG2RAD; break;
            case PART_RUDDER: angle = pose->rudder * part->travel * DEG2RAD; break;
            case PART_GEAR:
                if (pose->gear < 0.03f) continue;
                angle = (1.0f - pose->gear) * part->travel * DEG2RAD;
                break;
            case PART_FLAME: {
                float strength = SmoothStep(0.72f, 1.0f, pose->power);
                if (strength < 0.02f) continue;
                float flicker = 0.92f + 0.08f * sinf(pose->rotorAngle * 7.0f);
                scale = (Vector3){ 0.7f + 0.3f * strength, 0.7f + 0.3f * strength, strength * flicker };
            } break;
            case PART_WELL:
                if (pose->gear < 0.03f) continue;
                break;
            case PART_LAMP: default: break;
        }
        Matrix local = MatrixMultiply(MatrixScale(scale.x, scale.y, scale.z), MatrixRotate(part->axis, angle));
        local = MatrixMultiply(local, MatrixTranslate(part->pivot.x, part->pivot.y, part->pivot.z));
        render(part->mesh, MatrixMultiply(local, pose->transform));
    }
}
