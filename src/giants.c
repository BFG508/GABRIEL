// The heavy aircraft that came in version 2.1: Boeing 747, BelugaXL and An-225.
#include "airframe.h"

#include <math.h>
#include <stddef.h>

#include "canvas.h"

static const Color doorLine = { 120, 128, 140, 255 }, skinLine = { 164, 168, 176, 255 }, skinScrew = { 178, 182, 190, 255 };

// Covers of the flap rails, below the trailing edge.
static void AddRails(const Wing *wing, const float *places, int count, float cut, float size) {
    SetPaint(&body, wingGray, 0.5f);
    for (int i = 0; i < count; i++) {
        Vector3 at = GetWingPoint(wing, places[i], cut + 0.02f);
        AddEllipsoid(&body, (Vector3){ at.x, at.y - size * 1.2f, at.z }, (Vector3){ size * 0.7f, size, size * 7.0f }, 7, 9);
    }
}

// Two halves of a wing with everything that moves: flaps inside, ailerons outside.
static void AddBigWing(AircraftModel *model, const Wing *inner, const Wing *outer, int side, float cut, float flapEnd) {
    SetPaint(&body, wingGray, 0.5f);
    AddWing(&body, inner, cut);
    AddWing(&body, outer, cut);
    AddSkinLines(inner, 2, cut, 12, skinLine, skinScrew, 0.040f);
    AddSkinLines(outer, 5, cut, 22, skinLine, skinScrew, 0.036f);
    SetPaint(&body, skinLine, 0.3f);
    for (int face = -1; face <= 1; face += 2) {
        AddWingSeam(&body, inner, (float)face, 0.12f, 0.08f, 0.99f, 0.09f, 0.045f);
        AddWingSeam(&body, outer, (float)face, 0.0f, 0.10f, 0.97f, 0.14f, 0.045f);
    }
    AddWingDoor(inner, 1.0f, 0.35f, 0.58f, 0.90f, cut - 0.02f, 0.040f);
    for (int i = 0; i < 4; i++) AddWingDoor(outer, 1.0f, 0.03f + 0.14f * (float)i, 0.56f, 0.155f + 0.14f * (float)i, cut - 0.02f, 0.036f);
    for (int i = 0; i < 7; i++) {
        Vector3 normal, at = GetWingSkin(outer, -1.0f, 0.06f + 0.12f * (float)i, 0.38f, &normal);
        AddRing(&body, Vector3Add(at, Vector3Scale(normal, 0.006f)), normal, 0.24f, 0.014f, 8, 3);
    }
    surfaceLines = (SurfaceLines){ 3, 0.034f, skinLine, 0.0f, 0.0f };
    AddSurface(model, inner, 0.10f, 0.98f, cut, PART_FLAP, 32.0f, wingGray, 0.5f);
    AddSurface(model, outer, 0.01f, flapEnd, cut, PART_FLAP, 32.0f, wingGray, 0.5f);
    AddSurface(model, outer, flapEnd + 0.01f, 0.97f, cut, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 20.0f, wingGray, 0.5f);
    surfaceLines = (SurfaceLines){ 0 };
    AddWicks(outer, 0.72f, 0.97f, 4, 0.40f);
}

static void AddBigDoor(Hull hull, float side, float z, float width, float low, float high) {
    SetPaint(&body, doorLine, 0.3f);
    AddDoor(hull, side, z, z + width, low, high, 0.050f);
    SetPaint(&body, glass, 0.9f);
    float middle = Lerp(low, high, 0.66f);
    AddHullPatch(&body, hull.sections, hull.count, z + width * 0.38f, GetSideAngle(side, middle - 3.0f), z + width * 0.62f, GetSideAngle(side, middle + 3.0f));
}

// --- Boeing 747 ------------------------------------------------------------

// The colors that Iberia flew from 1977: a band that burns from red to yellow.
static const Color iberiaRed = { 204, 38, 32, 255 }, iberiaOrange = { 232, 122, 34, 255 }, iberiaYellow = { 246, 190, 48, 255 };

static Paint PaintJumbo(Vector3 p, float angle) {
    float turn = atan2f(fabsf(p.x), -(p.z + 25.4f));
    float base = 3.00f + (p.z + 29.0f) * 0.08f;
    if (p.z < -25.3f && p.y > base && p.y < base + 0.66f && turn < 1.50f) {
        bool post = turn < 0.030f || fabsf(turn - 0.45f) < 0.040f || fabsf(turn - 0.95f) < 0.040f;
        return post ? Matte(darkSteel) : Glass();
    }
    if (p.z > 37.2f) return (Paint){ steel, 0.7f, 0.0f };
    float lift = p.y - fmaxf(p.z - 14.0f, 0.0f) * 0.085f;
    if (p.z > -32.0f) {
        if (lift > 0.62f && lift < 1.30f) return Glossy(iberiaRed);
        if (lift > 0.02f && lift <= 0.62f) return Glossy(iberiaOrange);
        if (lift > -0.42f && lift <= 0.02f) return Glossy(iberiaYellow);
    }
    if (sinf(angle) < -0.35f) return (Paint){ bellyGray, 0.6f, 0.0f };
    return Glossy(ivory);
}

static Paint PaintJumboFin(Vector3 p, float angle) {
    (void)angle;
    float dy = p.y - 8.55f, dz = p.z - 30.6f;
    return Glossy(dy * dy + dz * dz < 2.05f * 2.05f ? iberiaYellow : ivory);
}

static Paint PaintJumboEngine(Vector3 p, float angle) {
    (void)angle;
    return p.z < -2.05f ? (Paint){ steel, 0.9f, 0.0f } : Glossy(wingGray);
}

void BuildJumbo(AircraftModel *model) {
    static const Section hull[] = {
        { -32.7f, -0.90f, 0.05f, 0.05f, 0.05f, 2.0f }, { -32.2f, -0.84f, 0.78f, 0.74f, 0.76f, 2.0f }, { -31.2f, -0.62f, 1.56f, 1.72f, 1.52f, 2.0f }, { -29.9f, -0.36f, 2.22f, 3.00f, 2.24f, 2.0f },
        { -28.4f, -0.16f, 2.70f, 4.10f, 2.76f, 2.0f }, { -26.6f, -0.02f, 3.05f, 4.86f, 3.12f, 2.0f }, { -24.0f, 0.0f, 3.24f, 5.20f, 3.36f, 2.0f }, { -17.0f, 0.0f, 3.25f, 5.22f, 3.40f, 2.0f },
        { -13.0f, 0.0f, 3.25f, 4.72f, 3.40f, 2.0f }, { -9.0f, 0.0f, 3.25f, 3.78f, 3.40f, 2.0f }, { -5.5f, 0.0f, 3.25f, 3.30f, 3.40f, 2.0f }, { 12.0f, 0.0f, 3.25f, 3.25f, 3.38f, 2.0f },
        { 18.0f, 0.20f, 3.06f, 3.04f, 2.98f, 2.0f }, { 24.0f, 0.72f, 2.50f, 2.52f, 2.20f, 2.0f }, { 30.0f, 1.34f, 1.62f, 1.72f, 1.34f, 2.0f }, { 35.0f, 1.86f, 0.76f, 0.86f, 0.64f, 2.0f }, { 37.8f, 2.10f, 0.22f, 0.26f, 0.22f, 2.0f },
    };
    static const Section fairing[] = {
        { -13.5f, -2.50f, 0.6f, 0.3f, 0.5f, 2.2f }, { -9.5f, -2.50f, 3.0f, 0.9f, 1.25f, 2.5f }, { 0.0f, -2.50f, 3.4f, 1.1f, 1.42f, 2.6f }, { 7.0f, -2.50f, 3.0f, 0.9f, 1.25f, 2.5f }, { 12.0f, -2.40f, 0.6f, 0.3f, 0.5f, 2.2f },
    };
    static const float rings[] = { -29.4f, -22.4f, -15.6f, -8.0f, -0.5f, 7.0f, 14.2f, 21.0f, 27.4f }, gaps[] = { -25.45f, -17.05f, -6.05f, 5.95f, 19.45f }, rails[] = { 0.10f, 0.34f, 0.58f }, close[] = { 0.55f };
    const Hull whole = { hull, COUNT_OF(hull) }, belly = { fairing, COUNT_OF(fairing) };
    body.slices = 60;
    AddLoft(&body, hull, COUNT_OF(hull), 38, PaintJumbo);
    SetPaint(&body, bellyGray, 0.5f);
    AddLoft(&body, fairing, COUNT_OF(fairing), 28, NULL);
    SetPaint(&body, skinLine, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.040f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -31.4f, 0.0f, -31.4f, 2.0f * PI, 0.040f);
    SetPaint(&body, skinScrew, 0.4f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -88.0f, 262.0f, 30, 0.09f, 0.032f);
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        AddWindows(whole, s, -27.2f, 26.6f, 0.62f, 0.72f, 1.10f, 0.26f, gaps, COUNT_OF(gaps));
        AddWindows(whole, s, -23.4f, -14.6f, 0.62f, 3.24f, 3.58f, 0.26f, NULL, 0);
        for (int i = 0; i < COUNT_OF(gaps); i++) AddBigDoor(whole, s, gaps[i] - 0.55f, 1.10f, -4.0f, 34.0f);
        SetPaint(&body, doorLine, 0.3f);
        AddDoor(whole, s, -20.4f, -19.5f, 47.0f, 64.0f, 0.045f);
        if (s > 0.0f) {
            AddDoor(whole, s, -21.8f, -19.0f, -58.0f, -22.0f, 0.050f);
            AddDoor(whole, s, 14.6f, 17.4f, -58.0f, -22.0f, 0.050f);
        }
        SetPaint(&body, iberiaRed, 0.4f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "IBERIA", s > 0.0f ? -5.2f : -13.8f, 1.78f, 1.15f);
        SetPaint(&body, ink, 0.4f);
        AddCenteredText(whole, s, "EC-DIA", 23.6f, 2.00f, 0.42f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "TIRSO DE MOLINA", s > 0.0f ? -24.8f : -27.6f, 1.72f, 0.20f);
        SetPaint(&body, darkSteel, 0.6f);
        for (int i = 0; i < 2; i++) {
            Vector3 probe = GetHullSide(hull, COUNT_OF(hull), -30.6f + 0.6f * (float)i, -0.9f - 0.35f * (float)i, s);
            AddTube(&body, probe, Vector3Add(probe, (Vector3){ s * 0.18f, 0, -0.02f }), 0.030f, 0.024f, 5, false);
            AddTube(&body, Vector3Add(probe, (Vector3){ s * 0.18f, 0, 0 }), Vector3Add(probe, (Vector3){ s * 0.18f, 0, -0.32f }), 0.028f, 0.014f, 5, true);
        }
        AddGrille(belly, s, -8.6f, -7.4f, -62.0f, -36.0f, 6, ink, bellyGray);
        Wing inner = { { s * 2.6f, -2.05f, -11.2f }, { s * 11.7f, -1.10f, -4.0f }, 15.2f, 9.0f, 0.115f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing outer = { { s * 11.7f, -1.10f, -4.0f }, { s * 29.8f, 1.35f, 10.6f }, 9.0f, 3.9f, 0.095f, { 0, 1, 0 }, 0.015f, 0.76f };
        AddBigWing(model, &inner, &outer, side, 0.76f, 0.62f);
        AddRails(&inner, close, 1, 0.76f, 0.34f);
        AddRails(&outer, rails, COUNT_OF(rails), 0.76f, 0.28f);
        // The long antenna of the old jumbos points back from the wingtip.
        SetPaint(&body, steel, 0.6f);
        AddTube(&body, (Vector3){ s * 29.6f, 1.36f, 14.2f }, (Vector3){ s * 29.6f, 1.36f, 16.0f }, 0.045f, 0.015f, 6, true);
        for (int i = 0; i < 2; i++) {
            Vector3 center = i == 0 ? (Vector3){ s * 11.75f, -3.15f, -6.4f } : (Vector3){ s * 20.9f, -1.95f, 1.0f };
            AddTurbofan(model, center, 1.16f, s, PaintJumboEngine, skinLine, (Color){ 0 });
            Wing pylon = { { center.x, center.y + 1.18f, center.z - 0.9f }, { center.x, center.y + (i == 0 ? 1.95f : 2.05f), center.z + 1.9f }, 6.6f, 5.0f, 0.075f, { 1, 0, 0 }, 0.0f, 0.0f };
            SetPaint(&body, wingGray, 0.5f);
            AddWing(&body, &pylon, 1.0f);
        }
        Wing tail = { { s * 0.9f, 1.75f, 26.4f }, { s * 11.0f, 2.85f, 34.0f }, 9.4f, 2.6f, 0.090f, { 0, 1, 0 }, 0.02f, 0.72f };
        SetPaint(&body, wingGray, 0.5f);
        AddWing(&body, &tail, 0.72f);
        AddSkinLines(&tail, 3, 0.72f, 14, skinLine, skinScrew, 0.034f);
        surfaceLines = (SurfaceLines){ 4, 0.034f, skinLine, 0.0f, 0.0f };
        AddSurface(model, &tail, 0.10f, 0.97f, 0.72f, PART_ELEVATOR, 20.0f, wingGray, 0.5f);
        surfaceLines = (SurfaceLines){ 0 };
        AddLandingLight((Vector3){ s * 3.75f, -1.92f, -10.3f }, 0.20f);
        // Sixteen wheels hold it: a truck below each wing and two below the body.
        AddWell(model, belly, 0.6f, 6.8f, s > 0.0f ? 282.0f : 214.0f, s > 0.0f ? 326.0f : 258.0f);
        AddBogie(model, (Bogie){ { s * 4.90f, -2.10f, 1.40f }, { s * 5.50f, -5.08f, 1.70f }, 0.62f, 0.44f, 2, 2, 1.47f, { 0, 0, 1 }, s * -86.0f, bellyGray });
        AddBogie(model, (Bogie){ { s * 1.90f, -3.00f, 4.60f }, { s * 1.92f, -5.08f, 4.80f }, 0.62f, 0.44f, 2, 2, 1.47f, { 1, 0, 0 }, -84.0f, bellyGray });
    }
    Wing fin = { { 0.0f, 3.00f, 20.6f }, { 0.0f, 13.6f, 31.6f }, 12.8f, 4.3f, 0.090f, { 1, 0, 0 }, 0.01f, 0.72f };
    AddPaintedWing(&body, &fin, 0.72f, 26, PaintJumboFin);
    AddSkinLines(&fin, 4, 0.72f, 18, skinLine, skinScrew, 0.036f);
    surfaceLines = (SurfaceLines){ 5, 0.034f, skinLine, 0.0f, 0.0f };
    AddSurface(model, &fin, 0.03f, 0.47f, 0.72f, PART_RUDDER, 22.0f, ivory, 0.55f);
    AddSurface(model, &fin, 0.49f, 0.97f, 0.72f, PART_RUDDER, 22.0f, ivory, 0.55f);
    surfaceLines = (SurfaceLines){ 0 };
    for (int face = -1; face <= 1; face += 2) {
        float f = (float)face;
        SetPaint(&body, iberiaRed, 0.4f);
        AddWingText(&body, &fin, f, "IB", 0.44f, f > 0.0f ? 0.585f : 0.385f, (Vector3){ 0, 0, -f }, (Vector3){ 0, 1, 0 }, 1.70f);
    }
    AddWicks(&fin, 0.30f, 0.95f, 4, 0.40f);
    AddAntenna((Vector3){ 0, 5.16f, -19.0f }, 0.42f, 0.55f, ivory);
    AddAntenna((Vector3){ 0, 3.24f, 2.0f }, 0.42f, 0.55f, ivory);
    AddAntenna((Vector3){ 0, -3.38f, -16.0f }, -0.42f, 0.55f, bellyGray);
    AddBeacon((Vector3){ 0, 3.34f, 6.0f }, 0.13f);
    AddBeacon((Vector3){ 0, -3.98f, 0.0f }, 0.13f);
    AddWell(model, whole, -26.4f, -22.6f, 258.0f, 282.0f);
    AddRetractableLeg(model, (Leg){ { 0, -2.70f, -23.9f }, { 0, -5.08f, -24.2f }, 0.62f, 0.40f, 2, { 1, 0, 0 }, -90.0f, bellyGray, rubber });
    AddLights(model, (Vector3){ 29.75f, 1.40f, 12.0f }, (Vector3){ 0.0f, 2.10f, 37.95f }, 0.12f);
    SetWheels(model, (Vector3){ 0, -5.70f, -24.2f }, (Vector3){ 5.50f, -5.70f, 2.60f });
}

// --- BelugaXL --------------------------------------------------------------

static const Color whaleBlue = { 26, 62, 128, 255 }, whaleSky = { 96, 160, 212, 255 };

static Paint PaintBelugaBody(Vector3 p, float angle) {
    float turn = atan2f(fabsf(p.x), -(p.z + 25.8f)), base = -1.72f + (p.z + 29.6f) * 0.10f;
    if (p.z < -26.6f && p.y > base && p.y < base + 0.72f && turn < 1.40f) {
        bool post = turn < 0.028f || fabsf(turn - 0.50f) < 0.036f || fabsf(turn - 0.98f) < 0.036f;
        return post ? Matte(darkSteel) : Glass();
    }
    // The mouth: a line that rises toward the back of the head.
    float along = p.z + 30.0f, smile = -2.62f + along * along * 0.0125f - along * 0.03f;
    if (p.z < -17.4f && p.z > -30.2f && fabsf(p.y - smile) < 0.10f) return Glossy(whaleBlue);
    if (sinf(angle) < -0.80f && p.z > -16.0f) return Glossy(bellyGray);
    return Glossy(ivory);
}

static Paint PaintBelugaHead(Vector3 p, float angle) {
    // The big eye, half closed, above the end of the mouth.
    float dz = p.z + 21.2f, dy = p.y - 1.55f, eye = dz * dz + dy * dy * 1.7f;
    if (sinf(angle) < 0.75f) {
        if (eye < 0.10f) return Glossy(ivory);
        if (eye < 0.95f && dy < 0.44f) return Glossy(whaleBlue);
        if (eye < 1.45f && dy >= 0.30f) return Glossy(whaleSky);
    }
    // Waves of water run along the rear of the back.
    float wave = p.y - 2.4f + sinf(p.z * 0.22f) * 1.1f - (p.z - 6.0f) * 0.20f;
    if (p.z > -2.0f && wave < 0.0f && wave > -0.55f) return Glossy(whaleSky);
    if (p.z > -2.0f && wave <= -0.55f && wave > -0.95f) return Glossy(whaleBlue);
    return Glossy(ivory);
}

static Paint PaintBelugaEngine(Vector3 p, float angle) {
    (void)angle;
    if (p.z < -2.12f) return (Paint){ steel, 0.9f, 0.0f };
    return Glossy(p.z > -0.42f && p.z < -0.30f ? whaleSky : ivory);
}

static Paint PaintBelugaFin(Vector3 p, float angle) {
    (void)angle;
    float rise = p.y - 5.6f - (p.z - 20.0f) * 0.40f;
    if (rise > 1.4f) return Glossy(whaleBlue);
    return Glossy(rise > 0.5f ? whaleSky : ivory);
}

void BuildBeluga(AircraftModel *model) {
    static const Section hull[] = {
        { -30.9f, -2.40f, 0.05f, 0.05f, 0.05f, 2.0f }, { -30.5f, -2.36f, 0.70f, 0.62f, 0.66f, 2.0f }, { -29.6f, -2.22f, 1.40f, 1.30f, 1.24f, 2.0f }, { -28.2f, -2.02f, 2.05f, 1.98f, 1.84f, 2.0f },
        { -26.4f, -1.80f, 2.50f, 2.40f, 2.28f, 2.0f }, { -23.6f, -1.62f, 2.80f, 2.60f, 2.62f, 2.0f }, { -16.0f, -1.60f, 2.82f, 2.60f, 2.82f, 2.0f }, { 9.0f, -1.60f, 2.82f, 2.60f, 2.82f, 2.0f },
        { 15.0f, -1.10f, 2.60f, 2.50f, 2.30f, 2.0f }, { 21.0f, -0.10f, 2.10f, 2.20f, 1.70f, 2.0f }, { 26.0f, 0.85f, 1.35f, 1.60f, 1.10f, 2.0f }, { 30.4f, 1.62f, 0.50f, 0.66f, 0.46f, 2.0f }, { 32.0f, 1.90f, 0.12f, 0.16f, 0.14f, 2.0f },
    };
    static const Section head[] = {
        { -26.9f, -0.20f, 1.05f, 0.80f, 0.8f, 2.0f }, { -26.2f, 0.50f, 2.10f, 1.90f, 1.6f, 2.0f }, { -24.8f, 1.30f, 3.15f, 3.30f, 2.5f, 2.0f }, { -22.6f, 1.95f, 3.95f, 4.28f, 3.2f, 2.0f }, { -19.6f, 2.30f, 4.35f, 4.64f, 3.6f, 2.0f },
        { -14.0f, 2.40f, 4.40f, 4.70f, 3.8f, 2.0f }, { 6.0f, 2.40f, 4.40f, 4.70f, 3.8f, 2.0f }, { 12.0f, 2.36f, 4.16f, 4.36f, 3.5f, 2.0f }, { 18.0f, 2.30f, 3.30f, 3.40f, 2.7f, 2.0f }, { 23.0f, 2.26f, 2.10f, 2.20f, 1.7f, 2.0f }, { 28.0f, 2.20f, 0.70f, 0.80f, 0.6f, 2.0f },
    };
    static const Section fairing[] = {
        { -11.5f, -3.55f, 0.6f, 0.3f, 0.4f, 2.2f }, { -8.0f, -3.55f, 2.6f, 0.8f, 0.98f, 2.5f }, { 1.0f, -3.55f, 3.0f, 1.0f, 1.12f, 2.6f }, { 6.5f, -3.55f, 2.6f, 0.8f, 0.98f, 2.5f }, { 11.0f, -3.45f, 0.6f, 0.3f, 0.4f, 2.2f },
    };
    static const float rings[] = { -13.6f, -7.4f, -1.2f, 5.0f, 11.2f, 17.0f }, low[] = { -24.6f, -16.0f, -8.0f, 6.0f, 14.0f, 21.0f }, rails[] = { 0.05f, 0.30f, 0.54f };
    const Hull whole = { hull, COUNT_OF(hull) }, back = { head, COUNT_OF(head) }, belly = { fairing, COUNT_OF(fairing) };
    body.slices = 90;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintBelugaBody);
    AddLoft(&body, head, COUNT_OF(head), 44, PaintBelugaHead);
    SetPaint(&body, bellyGray, 0.5f);
    AddLoft(&body, fairing, COUNT_OF(fairing), 26, NULL);
    SetPaint(&body, skinLine, 0.3f);
    AddHullRings(back, rings, COUNT_OF(rings), -24.0f, 204.0f, 0.045f);
    AddHullRings(whole, low, COUNT_OF(low), 190.0f, 350.0f, 0.040f);
    // The whole forehead opens upward. This is the joint of the largest door that flies.
    SetPaint(&body, doorLine, 0.3f);
    AddHullSeam(&body, head, COUNT_OF(head), -16.6f, -20.0f * DEG2RAD, -16.6f, 200.0f * DEG2RAD, 0.090f);
    AddHullSeam(&body, head, COUNT_OF(head), -16.6f, 172.0f * DEG2RAD, -25.6f, 176.0f * DEG2RAD, 0.070f);
    AddHullSeam(&body, head, COUNT_OF(head), -16.6f, 8.0f * DEG2RAD, -25.6f, 4.0f * DEG2RAD, 0.070f);
    SetPaint(&body, skinScrew, 0.4f);
    AddRingRivets(back, rings, COUNT_OF(rings), -20.0f, 200.0f, 32, 0.09f, 0.034f);
    SetPaint(&body, steel, 0.5f);       // Hinges of the door.
    for (int i = -2; i <= 2; i++) AddBox(&body, (Vector3){ (float)i * 0.62f, 7.02f - 0.10f * (float)(i * i) * 0.4f, -16.5f }, (Vector3){ 0.26f, 0.16f, 0.62f });
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        AddBigDoor(whole, s, -25.6f, 0.95f, -14.0f, 24.0f);
        SetPaint(&body, doorLine, 0.3f);
        AddDoor(whole, s, 10.6f, 11.6f, -20.0f, 16.0f, 0.045f);
        SetPaint(&body, whaleBlue, 0.4f);
        AddHullText(&body, head, COUNT_OF(head), s, "BELUGAXL", s > 0.0f ? -2.4f : -13.6f, 3.35f, 1.75f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "AIRBUS", s > 0.0f ? -8.9f : -12.7f, -1.98f, 0.72f);
        AddCenteredText(whole, s, "F-GXLG", 23.0f, 0.18f, 0.40f);
        SetPaint(&body, darkSteel, 0.6f);
        for (int i = 0; i < 2; i++) {
            Vector3 probe = GetHullSide(hull, COUNT_OF(hull), -29.0f + 0.5f * (float)i, -2.35f - 0.30f * (float)i, s);
            AddTube(&body, probe, Vector3Add(probe, (Vector3){ s * 0.17f, 0, 0 }), 0.028f, 0.022f, 5, false);
            AddTube(&body, Vector3Add(probe, (Vector3){ s * 0.17f, 0, 0 }), Vector3Add(probe, (Vector3){ s * 0.17f, 0, -0.30f }), 0.026f, 0.013f, 5, true);
        }
        AddGrille(belly, s, -7.2f, -6.2f, -62.0f, -36.0f, 6, ink, bellyGray);
        Wing inner = { { s * 2.3f, -3.25f, -9.4f }, { s * 9.4f, -2.55f, -4.6f }, 11.8f, 7.6f, 0.120f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing outer = { { s * 9.4f, -2.55f, -4.6f }, { s * 29.2f, -0.05f, 7.9f }, 7.6f, 2.7f, 0.100f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing winglet = { { s * 29.2f, -0.05f, 7.9f }, { s * 30.1f, 2.15f, 10.3f }, 2.7f, 0.9f, 0.080f, { s * -0.92f, 0.38f, 0 }, 0.02f, 0.5f };
        AddBigWing(model, &inner, &outer, side, 0.76f, 0.64f);
        AddRails(&outer, rails, COUNT_OF(rails), 0.76f, 0.24f);
        SetPaint(&body, whaleBlue, 0.5f);
        AddWing(&body, &winglet, 1.0f);
        Vector3 center = { s * 9.45f, -4.05f, -7.3f };
        AddTurbofan(model, center, 1.24f, s, PaintBelugaEngine, skinLine, ivory);
        Wing pylon = { { center.x, center.y + 1.28f, center.z - 0.9f }, { center.x, center.y + 1.75f, center.z + 2.2f }, 6.4f, 4.6f, 0.075f, { 1, 0, 0 }, 0.0f, 0.0f };
        SetPaint(&body, wingGray, 0.5f);
        AddWing(&body, &pylon, 1.0f);
        // The head spoils the air for the fin, so the tail has two more at its ends.
        Wing tail = { { s * 0.9f, 1.15f, 22.2f }, { s * 10.6f, 2.15f, 28.6f }, 7.0f, 2.9f, 0.090f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing plate = { { s * 10.62f, 0.15f, 28.1f }, { s * 10.62f, 5.35f, 30.2f }, 3.6f, 2.0f, 0.080f, { 1, 0, 0 }, 0.02f, 0.5f };
        SetPaint(&body, wingGray, 0.5f);
        AddWing(&body, &tail, 0.72f);
        AddSkinLines(&tail, 3, 0.72f, 14, skinLine, skinScrew, 0.034f);
        SetPaint(&body, whaleBlue, 0.55f);
        AddWing(&body, &plate, 1.0f);
        surfaceLines = (SurfaceLines){ 4, 0.034f, skinLine, 0.0f, 0.0f };
        AddSurface(model, &tail, 0.06f, 0.96f, 0.72f, PART_ELEVATOR, 20.0f, wingGray, 0.5f);
        surfaceLines = (SurfaceLines){ 0 };
        AddLandingLight((Vector3){ s * 3.35f, -3.12f, -8.72f }, 0.18f);
        AddWell(model, belly, 0.8f, 3.8f, s > 0.0f ? 282.0f : 214.0f, s > 0.0f ? 326.0f : 258.0f);
        AddBogie(model, (Bogie){ { s * 4.70f, -3.20f, 2.10f }, { s * 5.34f, -5.50f, 2.30f }, 0.70f, 0.50f, 2, 2, 1.98f, { 0, 0, 1 }, s * -86.0f, bellyGray });
    }
    Wing fin = { { 0.0f, 4.40f, 15.0f }, { 0.0f, 12.7f, 25.6f }, 11.2f, 4.2f, 0.090f, { 1, 0, 0 }, 0.01f, 0.72f };
    Wing keel = { { 0.0f, -0.60f, 25.0f }, { 0.0f, -2.10f, 27.4f }, 4.2f, 2.2f, 0.060f, { 1, 0, 0 }, 0.0f, 0.0f };
    AddPaintedWing(&body, &fin, 0.72f, 18, PaintBelugaFin);
    AddSkinLines(&fin, 4, 0.72f, 18, skinLine, skinScrew, 0.036f);
    surfaceLines = (SurfaceLines){ 5, 0.034f, skinLine, 0.0f, 0.0f };
    AddPaintedSurface(model, &fin, 0.06f, 0.97f, 0.72f, PART_RUDDER, 22.0f, PaintBelugaFin);
    surfaceLines = (SurfaceLines){ 0 };
    SetPaint(&body, ivory, 0.5f);
    AddWing(&body, &keel, 1.0f);
    AddWicks(&fin, 0.30f, 0.95f, 4, 0.40f);
    AddAntenna((Vector3){ 0, 7.08f, -8.0f }, 0.42f, 0.55f, ivory);
    AddAntenna((Vector3){ 0, 7.08f, 2.0f }, 0.42f, 0.55f, ivory);
    AddAntenna((Vector3){ 0, -4.40f, -14.0f }, -0.42f, 0.55f, bellyGray);
    AddBeacon((Vector3){ 0, 7.16f, -2.6f }, 0.13f);
    AddBeacon((Vector3){ 0, -4.72f, 0.0f }, 0.12f);
    AddWell(model, whole, -25.4f, -22.4f, 256.0f, 284.0f);
    AddRetractableLeg(model, (Leg){ { 0, -3.55f, -23.3f }, { 0, -5.67f, -23.6f }, 0.53f, 0.36f, 2, { 1, 0, 0 }, -90.0f, bellyGray, rubber });
    AddLights(model, (Vector3){ 29.3f, 0.02f, 9.0f }, (Vector3){ 0.0f, 1.90f, 32.15f }, 0.12f);
    SetWheels(model, (Vector3){ 0, -6.20f, -23.6f }, (Vector3){ 5.34f, -6.20f, 3.29f });
}

// --- Antonov An-225 --------------------------------------------------------

static const Color flagBlue = { 26, 92, 178, 255 }, flagYellow = { 250, 206, 36, 255 };

static Paint PaintMriya(Vector3 p, float angle) {
    float turn = atan2f(fabsf(p.x), -(p.z + 33.0f)), base = 1.72f + (p.z + 37.4f) * 0.12f;
    if (p.z < -33.4f && p.y > base && p.y < base + 0.86f && turn < 1.48f) {
        bool post = turn < 0.030f || fabsf(turn - 0.42f) < 0.036f || fabsf(turn - 0.88f) < 0.036f;
        return post ? Matte(darkSteel) : Glass();
    }
    // Blue over yellow, and both lines climb toward the tail.
    float rise = p.y + 1.5f - fmaxf(p.z - 6.0f, 0.0f) * 0.13f - fmaxf(-p.z - 30.0f, 0.0f) * 0.10f;
    if (rise < 0.0f) return Glossy(flagYellow);
    if (rise < 1.05f) return Glossy(flagBlue);
    (void)angle;
    return Glossy(ivory);
}

static Paint PaintMriyaFin(Vector3 p, float angle) {
    (void)angle;
    return Glossy(p.y > 9.7f ? flagBlue : p.y > 8.7f ? flagYellow : ivory);
}

static Paint PaintMriyaEngine(Vector3 p, float angle) {
    (void)angle;
    return p.z < -2.05f ? (Paint){ steel, 0.9f, 0.0f } : Glossy(p.z > -0.6f ? wingGray : ivory);
}

void BuildMriya(AircraftModel *model) {
    static const Section hull[] = {
        { -39.6f, -0.90f, 0.05f, 0.05f, 0.05f, 2.0f }, { -39.0f, -0.86f, 0.92f, 0.86f, 0.90f, 2.0f }, { -37.6f, -0.62f, 1.86f, 1.90f, 1.76f, 2.1f }, { -35.6f, -0.34f, 2.62f, 3.00f, 2.56f, 2.2f },
        { -33.0f, -0.12f, 3.06f, 3.78f, 3.18f, 2.3f }, { -29.0f, 0.0f, 3.20f, 3.95f, 3.56f, 2.4f }, { -14.0f, 0.0f, 3.22f, 3.95f, 3.66f, 2.4f }, { 12.0f, 0.0f, 3.22f, 3.95f, 3.62f, 2.4f },
        { 20.0f, 0.36f, 3.02f, 3.56f, 2.84f, 2.3f }, { 28.0f, 1.10f, 2.42f, 2.78f, 1.86f, 2.2f }, { 36.0f, 1.92f, 1.46f, 1.80f, 1.06f, 2.0f }, { 42.0f, 2.52f, 0.56f, 0.74f, 0.44f, 2.0f }, { 44.4f, 2.76f, 0.10f, 0.12f, 0.10f, 2.0f },
    };
    static const Section spine[] = {
        { -17.0f, 3.50f, 0.9f, 0.4f, 0.5f, 2.2f }, { -13.0f, 3.60f, 2.9f, 1.05f, 0.9f, 2.6f }, { 0.0f, 3.60f, 3.1f, 1.15f, 1.0f, 2.6f }, { 7.0f, 3.50f, 2.6f, 0.85f, 0.9f, 2.4f }, { 14.0f, 3.40f, 0.9f, 0.4f, 0.5f, 2.2f },
    };
    static const Section sponson[] = {
        { -8.6f, 0.0f, 0.10f, 0.20f, 0.20f, 2.0f }, { -6.2f, 0.0f, 0.62f, 0.95f, 0.80f, 2.4f }, { 0.0f, 0.0f, 0.72f, 1.10f, 0.95f, 2.6f }, { 5.6f, 0.0f, 0.62f, 0.95f, 0.80f, 2.4f }, { 8.8f, 0.0f, 0.10f, 0.20f, 0.20f, 2.0f },
    };
    static const float rings[] = { -30.6f, -22.6f, -14.6f, -6.6f, 1.4f, 9.4f, 17.4f, 27.0f }, rails[] = { 0.10f, 0.36f, 0.60f }, close[] = { 0.6f };
    const Hull whole = { hull, COUNT_OF(hull) };
    body.slices = 58;
    AddLoft(&body, hull, COUNT_OF(hull), 30, PaintMriya);
    SetPaint(&body, ivory, 0.5f);
    AddLoft(&body, spine, COUNT_OF(spine), 20, NULL);
    SetPaint(&body, skinLine, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.045f);
    // The nose turns up like a visor to let the cargo in.
    SetPaint(&body, doorLine, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -31.8f, 128.0f * DEG2RAD, -31.8f, 412.0f * DEG2RAD, 0.085f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -31.8f, 52.0f * DEG2RAD, -36.4f, 38.0f * DEG2RAD, 0.085f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -31.8f, 128.0f * DEG2RAD, -36.4f, 142.0f * DEG2RAD, 0.085f);
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        SetPaint(&body, skinScrew, 0.4f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -29.0f, GetSideAngle(s, 52.0f), 26.0f, GetSideAngle(s, 52.0f), 34, 0.036f);
        AddHullRivets(&body, hull, COUNT_OF(hull), -29.0f, GetSideAngle(s, -20.0f), 26.0f, GetSideAngle(s, -20.0f), 34, 0.036f);
        AddWindows(whole, s, -30.4f, -21.4f, 1.50f, 2.30f, 2.66f, 0.30f, NULL, 0);
        AddBigDoor(whole, s, -28.9f, 1.0f, -22.0f, 12.0f);
        AddBigDoor(whole, s, 16.4f, 1.0f, -18.0f, 12.0f);
        SetPaint(&body, flagBlue, 0.4f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "ANTONOV", s > 0.0f ? -9.6f : -19.6f, 1.12f, 1.50f);
        SetPaint(&body, ink, 0.4f);
        AddCenteredText(whole, s, "UR-82060", 24.0f, 2.05f, 0.62f);
        AddCenteredText(whole, s, "AN-225", -33.6f, 0.92f, 0.44f);
        SetPaint(&body, darkSteel, 0.6f);
        for (int i = 0; i < 2; i++) {
            Vector3 probe = GetHullSide(hull, COUNT_OF(hull), -36.8f + 0.6f * (float)i, 0.35f - 0.35f * (float)i, s);
            AddTube(&body, probe, Vector3Add(probe, (Vector3){ s * 0.20f, 0, 0 }), 0.032f, 0.026f, 5, false);
            AddTube(&body, Vector3Add(probe, (Vector3){ s * 0.20f, 0, 0 }), Vector3Add(probe, (Vector3){ s * 0.20f, 0, -0.34f }), 0.030f, 0.015f, 5, true);
        }
        body.transform = MatrixTranslate(s * 3.30f, -2.75f, 1.6f);
        SetPaint(&body, ivory, 0.5f);
        AddLoft(&body, sponson, COUNT_OF(sponson), 18, NULL);
        body.transform = MatrixIdentity();

        Wing inner = { { s * 2.4f, 3.75f, -13.2f }, { s * 15.6f, 2.72f, -3.6f }, 18.0f, 11.6f, 0.115f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing outer = { { s * 15.6f, 2.72f, -3.6f }, { s * 44.2f, -0.30f, 14.4f }, 11.6f, 4.4f, 0.095f, { 0, 1, 0 }, 0.012f, 0.76f };
        AddBigWing(model, &inner, &outer, side, 0.76f, 0.66f);
        AddRails(&inner, close, 1, 0.76f, 0.40f);
        AddRails(&outer, rails, COUNT_OF(rails), 0.76f, 0.32f);
        for (int i = 0; i < 3; i++) {
            float x = i == 0 ? 10.2f : i == 1 ? 18.6f : 27.4f;
            Vector3 edge = i == 0 ? GetWingPoint(&inner, (x - 2.4f) / 13.2f, 0.0f) : GetWingPoint(&outer, (x - 15.6f) / 28.6f, 0.0f);
            Vector3 center = { s * x, edge.y - 2.25f, edge.z - 1.9f };
            AddTurbofan(model, center, 1.18f, s, PaintMriyaEngine, skinLine, (Color){ 0 });
            Wing pylon = { { center.x, center.y + 1.22f, center.z - 0.9f }, { center.x, edge.y - 0.10f, center.z + 1.9f }, 7.0f, 5.4f, 0.075f, { 1, 0, 0 }, 0.0f, 0.0f };
            SetPaint(&body, wingGray, 0.5f);
            AddWing(&body, &pylon, 1.0f);
        }
        // The fins stand at the ends, so that a shuttle on the back does not hide them.
        Wing tail = { { s * 0.8f, 2.75f, 31.4f }, { s * 16.2f, 3.90f, 36.4f }, 9.6f, 6.6f, 0.095f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing fin = { { s * 16.3f, 0.60f, 34.2f }, { s * 16.3f, 11.9f, 39.6f }, 9.0f, 4.8f, 0.085f, { 1, 0, 0 }, 0.02f, 0.72f };
        SetPaint(&body, wingGray, 0.5f);
        AddWing(&body, &tail, 0.72f);
        AddSkinLines(&tail, 4, 0.72f, 16, skinLine, skinScrew, 0.040f);
        AddPaintedWing(&body, &fin, 0.72f, 12, PaintMriyaFin);
        AddSkinLines(&fin, 3, 0.72f, 14, skinLine, skinScrew, 0.036f);
        surfaceLines = (SurfaceLines){ 4, 0.038f, skinLine, 0.0f, 0.0f };
        AddSurface(model, &tail, 0.08f, 0.97f, 0.72f, PART_ELEVATOR, 20.0f, wingGray, 0.5f);
        AddPaintedSurface(model, &fin, 0.03f, 0.97f, 0.72f, PART_RUDDER, 22.0f, PaintMriyaFin);
        surfaceLines = (SurfaceLines){ 0 };
        AddWicks(&fin, 0.30f, 0.95f, 3, 0.40f);
        AddLandingLight((Vector3){ s * 3.10f, -2.55f, -6.95f }, 0.22f);
        AddBogie(model, (Bogie){ { s * 3.35f, -3.10f, 1.60f }, { s * 3.85f, -5.05f, 1.70f }, 0.65f, 0.46f, 7, 2, 1.42f, { 0, 0, 1 }, s * -70.0f, (Color){ 0 } });
    }
    AddAntenna((Vector3){ 0, 3.92f, -22.0f }, 0.46f, 0.60f, ivory);
    AddAntenna((Vector3){ 0, 3.92f, -27.0f }, 0.46f, 0.60f, ivory);
    AddAntenna((Vector3){ 0, -3.60f, -18.0f }, -0.46f, 0.60f, flagYellow);
    AddBeacon((Vector3){ 0, 4.86f, 0.0f }, 0.15f);
    AddBeacon((Vector3){ 0, -3.76f, -10.0f }, 0.15f);
    AddWell(model, whole, -29.6f, -26.4f, 250.0f, 290.0f);
    for (int k = -1; k <= 1; k += 2) AddRetractableLeg(model, (Leg){ { 0.80f * (float)k, -2.70f, -27.9f }, { 0.95f * (float)k, -5.12f, -28.2f }, 0.58f, 0.40f, 2, { 1, 0, 0 }, -88.0f, (Color){ 0 }, rubber });
    AddLights(model, (Vector3){ 44.2f, -0.26f, 16.6f }, (Vector3){ 0.0f, 2.76f, 44.55f }, 0.15f);
    SetWheels(model, (Vector3){ 0, -5.70f, -28.2f }, (Vector3){ 3.85f, -5.70f, 5.90f });
}
