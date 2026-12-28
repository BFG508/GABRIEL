#include "airframe.h"

#include <math.h>
#include <stddef.h>

#include "canvas.h"

MeshBuilder body, piece;
SurfaceLines surfaceLines;
float surfaceCross;

Paint Matte(Color color) { return (Paint){ color, 0.22f, 0.0f }; }
Paint Glossy(Color color) { return (Paint){ color, 0.55f, 0.0f }; }
Paint Glass(void) { return (Paint){ glass, 1.0f, 0.0f }; }          // Dark, for windows with nothing behind.
Paint ClearGlass(void) { return (Paint){ { 44, 66, 80, 92 }, 1.0f, 0.0f }; }
Paint Hole(void) { return (Paint){ { 0, 0, 0, 0 }, 0.0f, 0.0f }; }

// --- Shared pieces ---------------------------------------------------------

ModelPart *FinishPart(AircraftModel *model, PartKind kind, Vector3 pivot, Vector3 axis, float travel) {
    ModelPart *part = &model->parts[model->partCount];
    if (model->partCount < MAX_MODEL_PARTS - 1) model->partCount++;
    *part = (ModelPart){ .kind = kind, .mesh = TakeMesh(&piece), .pivot = pivot, .axis = axis, .travel = travel };
    return part;
}

static void AddSurfaceLines(const Wing *wing, float from, float to, float cut, Vector3 pivot) {
    const SurfaceLines *lines = &surfaceLines;
    if (lines->ribs <= 0 && surfaceCross <= 0.0f) return;
    piece.transform = MatrixTranslate(-pivot.x, -pivot.y, -pivot.z);
    SetPaint(&piece, lines->color, 0.3f);
    float start = Lerp(cut, 1.0f, 0.12f), tab = Lerp(cut, 1.0f, 0.55f);
    for (int face = -1; face <= 1; face += 2) {
        float side = (float)face;
        if (surfaceCross > 0.0f) {
            SetPaint(&piece, ink, 0.3f);
            float middle = (from + to) * 0.5f, arm = (to - from) * 0.20f;
            AddWingSeam(&piece, wing, side, middle - arm, start, middle + arm, 0.97f, surfaceCross);
            AddWingSeam(&piece, wing, side, middle + arm, start, middle - arm, 0.97f, surfaceCross);
        }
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

void AddSurface(AircraftModel *model, const Wing *wing, float from, float to, float cut, PartKind kind, float travel, Color color, float gloss) {
    Vector3 pivot, axis;
    SetPaint(&piece, color, gloss);
    AddFlap(&piece, wing, from, to, cut, NULL, &pivot, &axis);
    AddSurfaceLines(wing, from, to, cut, pivot);
    FinishPart(model, kind, pivot, axis, travel);
}

void AddPaintedSurface(AircraftModel *model, const Wing *wing, float from, float to, float cut, PartKind kind, float travel, PaintFunction paint) {
    Vector3 pivot, axis;
    AddFlap(&piece, wing, from, to, cut, paint, &pivot, &axis);
    AddSurfaceLines(wing, from, to, cut, pivot);
    FinishPart(model, kind, pivot, axis, travel);
}

void AddTire(MeshBuilder *builder, Vector3 center, float radius, float width, Color tire) { AddRoundTire(builder, center, radius, width, tire, 18); }

void AddRoundTire(MeshBuilder *builder, Vector3 center, float radius, float width, Color tire, int sides) {
    Vector3 side = { width * 0.5f, 0.0f, 0.0f }, flat = { width * 0.28f, 0.0f, 0.0f };
    SetPaint(builder, tire, 0.15f);
    AddTube(builder, Vector3Subtract(center, flat), Vector3Add(center, flat), radius, radius, sides, false);
    for (int i = 0; i < 2; i++) {       // Rounded shoulders, the rim and the hub.
        float s = i == 0 ? 1.0f : -1.0f;
        Vector3 shoulder = Vector3Add(center, Vector3Scale(flat, s)), wall = Vector3Add(center, Vector3Scale(side, s));
        SetPaint(builder, tire, 0.15f);
        AddTube(builder, shoulder, wall, radius, radius * 0.84f, sides, true);
        SetPaint(builder, steel, 0.6f);
        AddDisc(builder, Vector3Add(center, Vector3Scale(side, s * 1.02f)), (Vector3){ s, 0, 0 }, radius * 0.56f, sides * 3 / 4);
        SetPaint(builder, darkSteel, 0.5f);
        AddTube(builder, wall, Vector3Add(center, Vector3Scale(side, s * 1.22f)), radius * 0.24f, radius * 0.16f, sides * 4 / 9, true);
    }
}

void AddWheel(MeshBuilder *builder, Vector3 center, float radius, float width) { AddTire(builder, center, radius, width, rubber); }

void AddRetractableLeg(AircraftModel *model, Leg leg) {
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

void SetWheels(AircraftModel *model, Vector3 nose, Vector3 main) {
    model->wheels[0] = nose;
    model->wheels[1] = main;
    model->wheels[2] = (Vector3){ -main.x, main.y, main.z };
}

void AddBlades(int count, float length, float chordRoot, float chordTip, float twist, Color color, Color tipColor, bool vertical) {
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

void AddSpinner(float radius, float length, Color color) {
    SetPaint(&piece, color, 0.8f);
    AddEllipsoid(&piece, (Vector3){ 0, 0, 0 }, (Vector3){ radius, radius, length }, 10, 16);
}

// Navigation lights glow at the wingtips and the tail.
void AddLights(AircraftModel *model, Vector3 right, Vector3 tail, float size) {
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

void AddFlame(AircraftModel *model, Vector3 nozzle, float radius, float length) {
    static const Color colors[4] = { { 255, 244, 214, 255 }, { 255, 190, 110, 255 }, { 255, 120, 60, 255 }, { 180, 60, 60, 255 } };
    for (int i = 0; i < 4; i++) {
        float t0 = (float)i / 4.0f, t1 = (float)(i + 1) / 4.0f;
        SetGlow(&piece, colors[i], 1.0f);
        AddTube(&piece, (Vector3){ 0, 0, length * t0 }, (Vector3){ 0, 0, length * t1 }, radius * (1.0f - t0), radius * (1.0f - t1), 14, false);
    }
    FinishPart(model, PART_FLAME, nozzle, (Vector3){ 0, 0, 1 }, 0.0f);
    if (model->exhaustCount < MAX_EXHAUSTS) model->exhausts[model->exhaustCount++] = nozzle;
}

// A nacelle or a pod: a loft moved to its place.
void AddPod(Vector3 center, const Section *sections, int count, PaintFunction paint) {
    Matrix saved = body.transform;
    body.transform = MatrixTranslate(center.x, center.y, center.z);
    AddLoft(&body, sections, count, 20, paint);
    body.transform = saved;
}

// --- Details that every aircraft shares --------------------------------------

float GetSideAngle(float side, float degrees) { return (side > 0.0f ? degrees : 180.0f - degrees) * DEG2RAD; }

// Joints between panels that go around the hull.
void AddHullRings(Hull hull, const float *places, int count, float fromDegrees, float toDegrees, float width) {
    for (int i = 0; i < count; i++) AddHullSeam(&body, hull.sections, hull.count, places[i], fromDegrees * DEG2RAD, places[i], toDegrees * DEG2RAD, width);
}

// The outline of a door or a hatch, between two angles from the horizontal.
void AddDoor(Hull hull, float side, float zFrom, float zTo, float low, float high, float width) {
    float a = GetSideAngle(side, low), b = GetSideAngle(side, high);
    AddHullSeam(&body, hull.sections, hull.count, zFrom, a, zFrom, b, width);
    AddHullSeam(&body, hull.sections, hull.count, zTo, a, zTo, b, width);
    AddHullSeam(&body, hull.sections, hull.count, zFrom, a, zTo, a, width);
    AddHullSeam(&body, hull.sections, hull.count, zFrom, b, zTo, b, width);
}

// Joints across a wing at some points of the span, on both faces, and one line along the spar.
void AddWingJoints(const Wing *wing, const float *places, int count, float cut, float width) {
    for (int face = -1; face <= 1; face += 2) {
        for (int i = 0; i < count; i++) AddWingSeam(&body, wing, (float)face, places[i], 0.04f, places[i], cut, width);
        AddWingSeam(&body, wing, (float)face, 0.0f, 0.16f, 1.0f - wing->round, 0.16f, width);
    }
}

// A dark patch with ribs across it: a grille, a gill or a vent.
void AddGrille(Hull hull, float side, float zFrom, float zTo, float low, float high, int slats, Color hole, Color slat) {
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
void AddHatch(Hull hull, float side, float zFrom, float zTo, float low, float high, float width, int screws) {
    AddDoor(hull, side, zFrom, zTo, low, high, width);
    float inset = width * 2.2f, turn = (high - low) * 0.10f;
    for (int i = 0; i < 2; i++) {
        float angle = GetSideAngle(side, i == 0 ? low + turn : high - turn);
        AddHullRivets(&body, hull.sections, hull.count, zFrom + inset, angle, zTo - inset, angle, screws, width * 1.3f);
    }
}

// Rivets on both sides of every joint around the hull.
void AddRingRivets(Hull hull, const float *places, int count, float fromDegrees, float toDegrees, int number, float gap, float size) {
    for (int i = 0; i < count; i++) {
        for (int k = -1; k <= 1; k += 2) {
            float z = places[i] + gap * (float)k;
            AddHullRivets(&body, hull.sections, hull.count, z, fromDegrees * DEG2RAD, z, toDegrees * DEG2RAD, number, size);
        }
    }
}

// Rivets along the spars of a wing, on both faces.
void AddSparRivets(const Wing *wing, const float *chords, int count, float from, float to, int number, float size) {
    for (int face = -1; face <= 1; face += 2) for (int i = 0; i < count; i++) AddWingRivets(&body, wing, (float)face, from, chords[i], to, chords[i], number, size);
}

// The outline of a panel on a wing.
void AddWingDoor(const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo, float width) {
    AddWingSeam(&body, wing, side, spanFrom, chordFrom, spanTo, chordFrom, width);
    AddWingSeam(&body, wing, side, spanFrom, chordTo, spanTo, chordTo, width);
    AddWingSeam(&body, wing, side, spanFrom, chordFrom, spanFrom, chordTo, width);
    AddWingSeam(&body, wing, side, spanTo, chordFrom, spanTo, chordTo, width);
}

// The cap of a tank: a ring around a disc.
void AddCap(Vector3 at, Vector3 normal, float radius, Color ring, Color cap) {
    SetPaint(&body, ring, 0.5f);
    AddDisc(&body, Vector3Add(at, Vector3Scale(normal, 0.004f)), normal, radius, 14);
    SetPaint(&body, cap, 0.5f);
    AddDisc(&body, Vector3Add(at, Vector3Scale(normal, 0.008f)), normal, radius * 0.72f, 14);
    SetPaint(&body, ink, 0.3f);
    AddRing(&body, Vector3Add(at, Vector3Scale(normal, 0.006f)), normal, radius * 0.72f, radius * 0.06f, 14, 3);
}

// A small intake that stands on the skin, open to the front.
void AddScoop(Vector3 at, float side, float width, float height, float length, Color color) {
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
void AddWell(AircraftModel *model, Hull hull, float zFrom, float zTo, float fromDegrees, float toDegrees) {
    SetPaint(&piece, (Color){ 30, 31, 34, 255 }, 0.1f);
    AddHullPatch(&piece, hull.sections, hull.count, zFrom, fromDegrees * DEG2RAD, zTo, toDegrees * DEG2RAD);
    SetPaint(&piece, (Color){ 92, 96, 88, 255 }, 0.2f);
    for (int i = 0; i < 3; i++) {
        float z = Lerp(zFrom, zTo, ((float)i + 0.5f) / 3.0f);
        AddHullSeam(&piece, hull.sections, hull.count, z, fromDegrees * DEG2RAD, z, toDegrees * DEG2RAD, (zTo - zFrom) * 0.05f);
    }
    FinishPart(model, PART_WELL, (Vector3){ 0 }, (Vector3){ 0, 1, 0 }, 0.0f);
}

void AddWingWell(AircraftModel *model, const Wing *wing, float spanFrom, float chordFrom, float spanTo, float chordTo) {
    SetPaint(&piece, (Color){ 30, 31, 34, 255 }, 0.1f);
    AddWingPatch(&piece, wing, -1.0f, spanFrom, chordFrom, spanTo, chordTo);
    FinishPart(model, PART_WELL, (Vector3){ 0 }, (Vector3){ 0, 1, 0 }, 0.0f);
}

// A thin blade that sticks out of the skin.
void AddAntenna(Vector3 base, float height, float chord, Color color) {
    Wing blade = { base, { base.x, base.y + height, base.z + chord * 0.6f }, chord, chord * 0.55f, 0.12f, { 1, 0, 0 }, 0.0f, 0.0f };
    SetPaint(&body, color, 0.4f);
    AddWing(&body, &blade, 1.0f);
}

// The hot end of a jet: petals around a dark hole.
void AddNozzle(Vector3 center, float radiusFrom, float radiusTo, float length, int petals) {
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
void AddWicks(const Wing *wing, float from, float to, int count, float length) {
    SetPaint(&body, ink, 0.2f);
    for (int i = 0; i < count; i++) {
        Vector3 at = GetWingPoint(wing, Lerp(from, to, count > 1 ? (float)i / (float)(count - 1) : 0.0f), 0.995f);
        AddTube(&body, at, Vector3Add(at, (Vector3){ 0, 0, length }), length * 0.035f, length * 0.02f, 3, false);
    }
}

// Lettering around a point of the side, the same on both sides.
void AddCenteredText(Hull hull, float side, const char *text, float z, float y, float height) {
    float width = MeasureLabel(text, 10.0f, WEIGHT_REGULAR) * height / 7.0f;
    AddHullText(&body, hull.sections, hull.count, side, text, z + side * width * 0.5f, y, height);
}

// --- Crew and cabins -------------------------------------------------------

bool IsOpening(Vector3 p, float angle, float half, float from, float to) {
    return sinf(angle) > 0.0f && fabsf(p.x) < half && p.z > from && p.z < to;
}

// The tub of a cockpit below a hole in the hull. Its walls reach the skin.
void AddTub(Hull hull, float half, float from, float to, float floorHeight) {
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

// Everything about a person hangs from the head, which has to fit below the glass.
void AddPerson(Vector3 head, Headgear gear, Color suit, Color helmet) {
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
void AddSeat(Vector3 head, Color color, bool ejects) {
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
void AddDashboard(Vector3 center, float half, float height, int gauges) {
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
void AddCabin(float half, float from, float to, float low, float high, Color wall) {
    SetPaint(&body, cabin, 0.1f);
    AddQuad(&body, (Vector3){ -half, low, from }, (Vector3){ half, low, from }, (Vector3){ half, low, to }, (Vector3){ -half, low, to }, (Vector3){ 0, 1, 0 });
    SetPaint(&body, wall, 0.1f);
    for (int side = -1; side <= 1; side += 2) {
        float x = (float)side * half;
        AddQuad(&body, (Vector3){ x, low, from }, (Vector3){ x, low, to }, (Vector3){ x, high, to }, (Vector3){ x, high, from }, (Vector3){ -(float)side, 0, 0 });
    }
}

void AddBulkhead(float half, float z, float low, float high, Color color) {
    SetPaint(&body, color, 0.1f);
    AddQuad(&body, (Vector3){ -half, low, z }, (Vector3){ half, low, z }, (Vector3){ half, high, z }, (Vector3){ -half, high, z }, (Vector3){ 0, 0, -1 });
}

void AddLandingLight(Vector3 at, float radius) {
    SetPaint(&body, steel, 0.8f);
    AddDisc(&body, at, (Vector3){ 0, 0, -1 }, radius * 1.25f, 12);
    SetGlow(&body, (Color){ 255, 248, 226, 255 }, 0.6f);
    AddDisc(&body, Vector3Add(at, (Vector3){ 0, 0, -0.008f }), (Vector3){ 0, 0, -1 }, radius, 12);
}

// The flashing red light on the spine or the belly.
void AddBeacon(Vector3 at, float radius) {
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, Vector3Add(at, (Vector3){ 0, -radius * 0.6f, 0 }), Vector3Add(at, (Vector3){ 0, radius * 0.6f, 0 }), radius * 1.15f, radius * 1.15f, 10, true);
    SetGlow(&body, (Color){ 232, 48, 36, 255 }, 0.7f);
    AddEllipsoid(&body, at, (Vector3){ radius, radius * 1.7f, radius }, 6, 10);
}

// --- Turning machines ---------------------------------------------------------

void AddFan(Vector3 center, float radius) {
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

// Rods, plates and blade grips of a main rotor.
void AddRotorHub(int blades, float radius, float reach) {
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

// --- Big and fast aircraft --------------------------------------------------

// Joints, a spar line and rivets on both faces of a wing, up to the hinge.
void AddSkinLines(const Wing *wing, int joints, float cut, int rivets, Color seam, Color screw, float width) {
    for (int face = -1; face <= 1; face += 2) {
        float f = (float)face, last = 0.99f - wing->round;
        SetPaint(&body, seam, 0.25f);
        for (int i = 1; i <= joints; i++) {
            float span = last * (float)i / (float)(joints + 1);
            AddWingSeam(&body, wing, f, span, 0.03f, span, cut - 0.01f, width);
        }
        AddWingSeam(&body, wing, f, 0.01f, 0.15f, last, 0.15f, width);
        SetPaint(&body, screw, 0.35f);
        AddWingRivets(&body, wing, f, 0.03f, 0.19f, last, 0.19f, rivets, width);
        AddWingRivets(&body, wing, f, 0.03f, cut - 0.04f, last, cut - 0.04f, rivets, width);
    }
}

// Windows of a cabin between two heights, each one in its frame. Doors leave gaps.
void AddWindows(Hull hull, float side, float zFrom, float zTo, float pitch, float low, float high, float width, const float *gaps, int gapCount) {
    int count = (int)((zTo - zFrom) / pitch);
    for (int i = 0; i <= count; i++) {
        float z = zFrom + pitch * (float)i;
        bool covered = false;
        for (int k = 0; k < gapCount; k++) covered = covered || fabsf(z + width * 0.5f - gaps[k]) < pitch * 1.6f;
        if (covered) continue;
        for (int layer = 0; layer < 2; layer++) {
            float grow = layer == 0 ? width * 0.16f : 0.0f, lift = side * (layer == 0 ? 0.008f : 0.016f);
            Vector3 p[4] = {
                GetHullSide(hull.sections, hull.count, z - grow, low - grow, side), GetHullSide(hull.sections, hull.count, z + width + grow, low - grow, side),
                GetHullSide(hull.sections, hull.count, z + width + grow, high + grow, side), GetHullSide(hull.sections, hull.count, z - grow, high + grow, side),
            };
            for (int k = 0; k < 4; k++) p[k].x += lift;
            if (layer == 0) SetPaint(&body, (Color){ 188, 190, 194, 255 }, 0.5f);
            else SetPaint(&body, glass, 0.9f);
            AddQuad(&body, p[0], p[1], p[2], p[3], (Vector3){ side, 0.1f, 0 });
        }
    }
}

// The engine of an airliner, with its fan and its cone. A scale of 1 is the one of the A320.
void AddTurbofan(AircraftModel *model, Vector3 center, float scale, float side, PaintFunction paint, Color seam, Color strakeColor) {
    static const Section cover[] = {
        { -2.35f, 0.0f, 0.97f, 0.97f, 0.97f, 2.0f }, { -2.25f, 0.0f, 1.06f, 1.06f, 1.06f, 2.0f }, { -1.4f, 0.0f, 1.18f, 1.18f, 1.18f, 2.0f },
        { -0.2f, 0.0f, 1.13f, 1.13f, 1.13f, 2.0f }, { 1.05f, 0.0f, 0.88f, 0.88f, 0.88f, 2.0f },
    };
    static const Section core[] = { { 0.2f, 0.0f, 0.66f, 0.66f, 0.66f, 2.0f }, { 1.3f, 0.0f, 0.58f, 0.58f, 0.58f, 2.0f }, { 1.9f, 0.0f, 0.44f, 0.44f, 0.44f, 2.0f } };
    static const float hoops[] = { -1.32f, -0.45f };
    const Hull whole = { cover, COUNT_OF(cover) };
    Matrix saved = body.transform;
    int slices = body.slices;
    body.transform = MatrixMultiply(MatrixScale(scale, scale, scale), MatrixTranslate(center.x, center.y, center.z));
    body.openEnds = true;
    body.slices = 14;
    AddLoft(&body, cover, COUNT_OF(cover), 18, paint);
    SetPaint(&body, darkSteel, 0.7f);
    body.slices = 5;
    AddLoft(&body, core, COUNT_OF(core), 14, NULL);
    body.openEnds = false;
    body.slices = slices;
    SetPaint(&body, seam, 0.3f);
    AddHullRings(whole, hoops, COUNT_OF(hoops), 0.0f, 360.0f, 0.028f);
    AddHullSeam(&body, cover, COUNT_OF(cover), -1.32f, -PI * 0.5f, 1.0f, -PI * 0.5f, 0.028f);
    AddDoor(whole, side, -1.15f, -0.72f, 8.0f, 30.0f, 0.020f);
    SetPaint(&body, steel, 0.7f);
    for (int i = 0; i < 4; i++) AddHullPatch(&body, cover, COUNT_OF(cover), -1.10f + 0.50f * (float)i, -PI * 0.5f - 0.05f, -0.98f + 0.50f * (float)i, -PI * 0.5f + 0.05f);
        AddDuct(&body, (Vector3){ 0, 0, -2.35f }, (Vector3){ 0, 0, -1.6f }, 0.97f, 0.92f, 20);
    if (strakeColor.a > 0) {
        Wing strake = { { -side * 0.80f, 0.80f, -1.55f }, { -side * 1.05f, 1.05f, -0.95f }, 1.15f, 0.55f, 0.03f, { 0.7f, side * 0.7f, 0 }, 0.0f, 0.0f };
        SetPaint(&body, strakeColor, 0.5f);
        AddWing(&body, &strake, 1.0f);
    }
    AddFan((Vector3){ 0, 0, -1.6f }, 0.93f);
    body.kind = SHAPE_HIDDEN;
    SetPaint(&body, ink, 0.2f);
    AddDisc(&body, (Vector3){ 0, 0, 0.95f }, (Vector3){ 0, 0, 1 }, 0.87f, 18);
    AddDisc(&body, (Vector3){ 0, 0, 1.85f }, (Vector3){ 0, 0, 1 }, 0.44f, 14);
    body.kind = SHAPE_OTHER;
    SetPaint(&body, (Color){ 110, 98, 90, 255 }, 0.7f);
    AddTube(&body, (Vector3){ 0, 0, 1.6f }, (Vector3){ 0, 0, 2.45f }, 0.30f, 0.03f, 12, false);
    body.transform = saved;
    if (model->exhaustCount < MAX_EXHAUSTS) model->exhausts[model->exhaustCount++] = Vector3Add(center, (Vector3){ 0, 0, 2.3f * scale });
}

// Several axles on one beam. `wheel` is the center of the middle of them.
void AddBogie(AircraftModel *model, Bogie bogie) {
    Vector3 local = Vector3Subtract(bogie.wheel, bogie.top), middle = Vector3Scale(local, 0.6f);
    float r = bogie.radius, gap = bogie.width * 1.5f, half = gap * (float)(bogie.wheels - 1) * 0.5f;
    float reach = bogie.pitch * (float)(bogie.axles - 1) * 0.5f;
    SetPaint(&piece, ivory, 0.4f);
    AddTube(&piece, (Vector3){ 0, 0, 0 }, middle, r * 0.32f, r * 0.32f, 12, true);
    SetPaint(&piece, steel, 0.9f);
    AddTube(&piece, middle, local, r * 0.20f, r * 0.20f, 10, false);
    SetPaint(&piece, darkSteel, 0.5f);
    AddTube(&piece, (Vector3){ local.x, local.y, local.z - reach - r * 0.2f }, (Vector3){ local.x, local.y, local.z + reach + r * 0.2f }, r * 0.17f, r * 0.17f, 8, true);
    AddTube(&piece, Vector3Scale(middle, 0.9f), (Vector3){ 0, 0, -r * 2.2f }, r * 0.12f, r * 0.12f, 6, false);
    AddTube(&piece, Vector3Scale(middle, 0.9f), (Vector3){ -local.x * 0.2f + (bogie.top.x > 0.0f ? -r : r), 0, 0 }, r * 0.12f, r * 0.12f, 6, false);
    for (int a = 0; a < bogie.axles; a++) {
        float z = local.z - reach + bogie.pitch * (float)a;
        SetPaint(&piece, darkSteel, 0.5f);
        AddTube(&piece, (Vector3){ local.x - half, local.y, z }, (Vector3){ local.x + half, local.y, z }, r * 0.13f, r * 0.13f, 8, false);
        for (int i = 0; i < bogie.wheels; i++) AddRoundTire(&piece, (Vector3){ local.x - half + gap * (float)i, local.y, z }, r, bogie.width, rubber, 12);
    }
    if (bogie.door.a > 0) {
        SetPaint(&piece, bogie.door, 0.35f);
        AddBox(&piece, (Vector3){ local.x * 0.4f + (bogie.top.x > 0.0f ? 1.0f : -1.0f) * r * 0.7f, local.y * 0.34f, 0 }, (Vector3){ r * 0.08f, -local.y * 0.5f, r * 2.0f });
    }
    FinishPart(model, PART_GEAR, bogie.top, bogie.axis, bogie.travel);
}

// Between these two, everything that would go to the body goes to a part that moves around `pivot`.
void BeginMovingPart(Vector3 pivot) {
    MeshBuilder rest = body;
    body = piece;
    piece = rest;
    body.log = piece.log;
    body.transform = MatrixTranslate(-pivot.x, -pivot.y, -pivot.z);
}

ModelPart *EndMovingPart(AircraftModel *model, PartKind kind, Vector3 pivot, Vector3 axis, float travel) {
    body.log = NULL;
    MeshBuilder moving = body;
    body = piece;
    piece = moving;
    return FinishPart(model, kind, pivot, axis, travel);
}

// Rings of color, from the outside in, painted on a flat place of the skin.
void AddRoundel(Vector3 at, Vector3 normal, float radius, const Color *rings, const float *shares, int count) {
    for (int i = 0; i < count; i++) {
        SetPaint(&body, rings[i], 0.3f);
        AddDisc(&body, Vector3Add(at, Vector3Scale(normal, 0.010f + 0.004f * (float)i)), normal, radius * shares[i], 22);
    }
}

// The dark throat of an intake with any outline, seen from the front. The first section is its mouth.
void AddThroat(const Section *throat, int count, int slices, Color wall, Color deep) {
    Vector3 back = { 0.0f, throat[count - 1].y, throat[count - 1].z }, front = { 0, 0, -1 };
    for (int i = 0; i < slices; i++) {
        float a0 = (float)i / (float)slices * 2.0f * PI, a1 = (float)(i + 1) / (float)slices * 2.0f * PI;
        for (int k = 0; k < count - 1; k++) {
            Vector3 a = GetHullPoint(throat, count, throat[k].z, a0), b = GetHullPoint(throat, count, throat[k].z, a1), c = GetHullPoint(throat, count, throat[k + 1].z, a1), d = GetHullPoint(throat, count, throat[k + 1].z, a0);
            SetPaint(&body, k == 0 ? wall : deep, 0.2f);
            AddQuad(&body, a, b, c, d, (Vector3){ -cosf(a0), -sinf(a0), -0.2f });
        }
        SetPaint(&body, ink, 0.1f);
        AddTriangle(&body, back, GetHullPoint(throat, count, back.z, a0), GetHullPoint(throat, count, back.z, a1), front, front, front);
    }
}

// A missile or a bomb with four fins at the back, and four more in front if `canards`.
void AddMissile(Vector3 nose, float length, float radius, float finSpan, bool canards, Color paint, Color tip) {
    float shoulder = length * 0.09f;
    SetPaint(&body, tip, 0.4f);
    AddTube(&body, nose, (Vector3){ nose.x, nose.y, nose.z + shoulder }, radius * 0.25f, radius, 10, false);
    SetPaint(&body, paint, 0.3f);
    AddTube(&body, (Vector3){ nose.x, nose.y, nose.z + shoulder }, (Vector3){ nose.x, nose.y, nose.z + length }, radius, radius, 10, true);
    static const Color bands[2] = { { 196, 164, 60, 255 }, { 116, 78, 46, 255 } };
    for (int i = 0; i < 2; i++) {       // Yellow marks the charge and brown the motor.
        float z = nose.z + length * (0.28f + 0.22f * (float)i);
        SetPaint(&body, bands[i], 0.3f);
        AddTube(&body, (Vector3){ nose.x, nose.y, z }, (Vector3){ nose.x, nose.y, z + length * 0.02f }, radius * 1.04f, radius * 1.04f, 10, false);
    }
    SetPaint(&body, paint, 0.3f);
    for (int f = 0; f < (canards ? 8 : 4); f++) {
        float a = PI * 0.25f + PI * 0.5f * (float)f, start = length * (f < 4 ? 0.86f : 0.14f), reach = finSpan * (f < 4 ? 1.0f : 0.75f);
        Vector3 out = { cosf(a), sinf(a), 0.0f };
        Wing blade = { { nose.x + out.x * radius * 0.8f, nose.y + out.y * radius * 0.8f, nose.z + start }, { nose.x + out.x * reach, nose.y + out.y * reach, nose.z + start + length * 0.05f }, length * 0.11f, length * 0.05f, 0.05f, { -out.y, out.x, 0 }, 0.0f, 0.0f };
        AddWing(&body, &blade, 1.0f);
    }
}
