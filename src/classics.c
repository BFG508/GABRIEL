// The slow aircraft that came in version 2.1: Fokker Dr.I, Mi-26 and Hindenburg.
#include "airframe.h"

#include <math.h>
#include <stddef.h>

#include "canvas.h"

// --- Fokker Dr.I -----------------------------------------------------------

static const Color baronRed = { 178, 28, 30, 255 }, baronDark = { 132, 20, 24, 255 }, ash = { 158, 118, 72, 255 };

static Paint PaintFokker(Vector3 p, float angle) {
    if (IsOpening(p, angle, 0.27f, 0.28f, 1.02f)) return Hole();
    return Matte(baronRed);
}

// A black cross with white edges, such as the ones of 1918. It follows the skin of a wing.
static void AddWingCross(const Wing *wing, float face, float span, float chord, float size) {
    float across = 1.0f / fabsf(wing->tip.x - wing->root.x), along = 1.0f / Lerp(wing->rootChord, wing->tipChord, span);
    float half = size * 0.5f, black = size * 0.20f, edge = size * 0.055f, beside = (black + edge) * 0.5f;
    SetPaint(&body, ink, 0.2f);
    AddWingSeam(&body, wing, face, span - half * across, chord, span + half * across, chord, black);
    AddWingSeam(&body, wing, face, span, chord - half * along, span, chord + half * along, black);
    SetPaint(&body, ivory, 0.2f);
    for (int i = 0; i < 4; i++) {
        float s = i < 2 ? 1.0f : -1.0f, c = i % 2 == 0 ? 1.0f : -1.0f;
        AddWingSeam(&body, wing, face, span + s * beside * across, chord + c * beside * along, span + s * half * across, chord + c * beside * along, edge);
        AddWingSeam(&body, wing, face, span + s * beside * across, chord + c * beside * along, span + s * beside * across, chord + c * half * along, edge);
    }
}

void BuildFokker(AircraftModel *model) {
    static const Section hull[] = {
        { -1.34f, 0.0f, 0.44f, 0.44f, 0.42f, 2.1f }, { -0.95f, 0.0f, 0.42f, 0.46f, 0.43f, 2.6f }, { -0.30f, 0.0f, 0.40f, 0.48f, 0.43f, 3.2f }, { 0.50f, 0.0f, 0.38f, 0.48f, 0.42f, 3.4f },
        { 1.05f, 0.0f, 0.35f, 0.44f, 0.40f, 3.4f }, { 1.80f, 0.02f, 0.27f, 0.30f, 0.34f, 3.6f }, { 2.70f, 0.05f, 0.16f, 0.19f, 0.24f, 3.8f }, { 3.55f, 0.08f, 0.035f, 0.10f, 0.13f, 3.8f },
    };
    static const Section cowl[] = {
        { -1.98f, 0.0f, 0.40f, 0.40f, 0.40f, 2.0f }, { -1.94f, 0.0f, 0.47f, 0.47f, 0.47f, 2.0f }, { -1.84f, 0.0f, 0.515f, 0.515f, 0.515f, 2.0f }, { -1.32f, 0.0f, 0.525f, 0.525f, 0.525f, 2.0f },
    };
    static const Color seam = { 126, 18, 22, 255 }, screw = { 206, 190, 176, 255 };
    const Hull whole = { hull, COUNT_OF(hull) }, ring = { cowl, COUNT_OF(cowl) };
    body.slices = 60;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintFokker);
    SetPaint(&body, baronRed, 0.45f);
    body.openEnds = true;
    AddLoft(&body, cowl, COUNT_OF(cowl), 36, NULL);
    body.openEnds = false;
    AddDisc(&body, (Vector3){ 0, 0, -1.98f }, (Vector3){ 0, 0, -1 }, 0.405f, 36);
    // Two holes let the air reach the cylinders, and the lower part stays open.
    SetPaint(&body, ink, 0.1f);
    for (int side = -1; side <= 1; side += 2) AddDisc(&body, (Vector3){ 0.215f * (float)side, 0.07f, -1.985f }, (Vector3){ 0, 0, -1 }, 0.125f, 20);
    AddDisc(&body, (Vector3){ 0, 0, -1.985f }, (Vector3){ 0, 0, -1 }, 0.10f, 18);
    for (int i = 0; i < 14; i++) {
        float a0 = PI * (1.12f + 0.76f * (float)i / 14.0f), a1 = PI * (1.12f + 0.76f * (float)(i + 1) / 14.0f);
        AddQuad(&body, (Vector3){ cosf(a0) * 0.22f, sinf(a0) * 0.22f, -1.985f }, (Vector3){ cosf(a1) * 0.22f, sinf(a1) * 0.22f, -1.985f }, (Vector3){ cosf(a1) * 0.40f, sinf(a1) * 0.40f, -1.985f }, (Vector3){ cosf(a0) * 0.40f, sinf(a0) * 0.40f, -1.985f }, (Vector3){ 0, 0, -1 });
    }
    for (int i = 0; i < 4; i++) {       // The cylinders that show there.
        float a = PI * (1.23f + 0.18f * (float)i);
        SetPaint(&body, steel, 0.6f);
        for (int k = 0; k < 5; k++) {
            float r = 0.24f + 0.032f * (float)k;
            AddTube(&body, (Vector3){ cosf(a) * r, sinf(a) * r, -1.995f }, (Vector3){ cosf(a) * (r + 0.016f), sinf(a) * (r + 0.016f), -1.995f }, 0.052f, 0.052f, 8, true);
        }
    }
    SetPaint(&body, seam, 0.2f);
    AddHullSeam(&body, cowl, COUNT_OF(cowl), -1.78f, 0.0f, -1.78f, 2.0f * PI, 0.010f);
    AddHullSeam(&body, cowl, COUNT_OF(cowl), -1.40f, 0.0f, -1.40f, 2.0f * PI, 0.010f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -0.72f, -0.3f, -0.72f, PI + 0.3f, 0.010f);
    SetPaint(&body, screw, 0.5f);
    AddHullRivets(&body, cowl, COUNT_OF(cowl), -1.36f, 0.0f, -1.36f, 6.2f, 34, 0.010f);
    AddHullRivets(&body, hull, COUNT_OF(hull), -0.75f, 0.1f, -0.75f, 3.0f, 26, 0.010f);
    // The cloth is stretched over steel tubes, and they show below it.
    SetPaint(&body, seam, 0.2f);
    static const float frames[] = { 1.30f, 1.75f, 2.20f, 2.62f, 3.00f, 3.32f };
    AddHullRings(whole, frames, COUNT_OF(frames), -90.0f, 270.0f, 0.012f);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        AddHullSeam(&body, hull, COUNT_OF(hull), 1.15f, GetSideAngle(s, 0.0f), 3.45f, GetSideAngle(s, 0.0f), 0.010f);
        AddHatch(ring, s, -1.72f, -1.44f, 20.0f, 48.0f, 0.008f, 3);
        AddHatch(whole, s, -1.22f, -0.80f, -20.0f, 30.0f, 0.008f, 5);
        // The step to climb in, and the lacing of the cloth.
        SetPaint(&body, darkSteel, 0.4f);
        if (s < 0.0f) {
            AddTube(&body, (Vector3){ -0.30f, -0.40f, 0.98f }, (Vector3){ -0.40f, -0.66f, 0.98f }, 0.012f, 0.012f, 6, false);
            AddTube(&body, (Vector3){ -0.47f, -0.66f, 0.98f }, (Vector3){ -0.33f, -0.66f, 0.98f }, 0.014f, 0.014f, 6, true);
        }
        SetPaint(&body, screw, 0.2f);
        AddHullRivets(&body, hull, COUNT_OF(hull), 1.30f, GetSideAngle(s, -58.0f), 3.30f, GetSideAngle(s, -58.0f), 30, 0.012f);
        // The cross on the side.
        SetPaint(&body, ink, 0.2f);
        AddHullSeam(&body, hull, COUNT_OF(hull), 1.76f, GetSideAngle(s, 0.0f), 2.32f, GetSideAngle(s, 0.0f), 0.105f);
        AddHullSeam(&body, hull, COUNT_OF(hull), 2.04f, GetSideAngle(s, -50.0f), 2.04f, GetSideAngle(s, 50.0f), 0.105f);
        SetPaint(&body, ivory, 0.2f);
        for (int i = 0; i < 4; i++) {
            float z = i < 2 ? 1.0f : -1.0f, up = i % 2 == 0 ? 1.0f : -1.0f;
            AddHullSeam(&body, hull, COUNT_OF(hull), 2.04f + z * 0.067f, GetSideAngle(s, up * 15.0f), 2.04f + z * 0.28f, GetSideAngle(s, up * 15.0f), 0.030f);
            AddHullSeam(&body, hull, COUNT_OF(hull), 2.04f + z * 0.067f, GetSideAngle(s, up * 15.0f), 2.04f + z * 0.067f, GetSideAngle(s, up * 50.0f), 0.030f);
        }
    }
    // Three wings of wood. They need no wires, only one strut at each side.
    static const float height[3] = { -0.36f, 0.30f, 1.02f }, lead[3] = { -0.62f, -0.90f, -1.22f }, reach[3] = { 2.86f, 3.11f, 3.60f };
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        for (int w = 0; w < 3; w++) {
            Wing wing = { { s * (w == 2 ? 0.0f : 0.20f), height[w], lead[w] }, { s * reach[w], height[w], lead[w] }, 1.00f, 1.00f, 0.125f, { 0, 1, 0 }, 0.05f, 0.30f };
            SetPaint(&body, baronRed, 0.3f);
            AddWing(&body, &wing, w == 2 ? 0.76f : 1.0f);
            SetPaint(&body, baronDark, 0.2f);
            for (int face = -1; face <= 1; face += 2) {       // Ribs below the cloth.
                for (int i = 1; i < 12; i++) AddWingSeam(&body, &wing, (float)face, 0.94f * (float)i / 12.0f, 0.02f, 0.94f * (float)i / 12.0f, w == 2 ? 0.75f : 0.97f, 0.012f);
                AddWingSeam(&body, &wing, (float)face, 0.0f, 0.30f, 0.94f, 0.30f, 0.016f);
            }
            if (w == 2) {
                AddWingCross(&wing, 1.0f, 0.78f, 0.40f, 0.66f);
                surfaceLines = (SurfaceLines){ 4, 0.012f, baronDark, 0.0f, 0.0f };
                AddSurface(model, &wing, 0.66f, 0.99f, 0.76f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 22.0f, baronRed, 0.3f);
                AddSurface(model, &wing, 0.0f, 0.655f, 0.76f, PART_LAMP, 0.0f, baronRed, 0.3f);
                surfaceLines = (SurfaceLines){ 0 };
            }
            if (w == 0) AddWingCross(&wing, -1.0f, 0.74f, 0.50f, 0.66f);
            SetPaint(&body, darkSteel, 0.3f);       // Skids that protect the tips.
            if (w == 0) AddRing(&body, (Vector3){ s * 2.70f, -0.45f, -0.10f }, (Vector3){ 1, 0, 0 }, 0.13f, 0.010f, 14, 5);
        }
        for (int w = 0; w < 2; w++) {
            Wing strut = { { s * 2.08f, height[w] + 0.03f, lead[w] + 0.22f }, { s * 2.08f, height[w + 1] - 0.03f, lead[w + 1] + 0.22f }, 0.20f, 0.20f, 0.24f, { 1, 0, 0 }, 0.0f, 0.0f };
            SetPaint(&body, baronRed, 0.35f);
            AddWing(&body, &strut, 1.0f);
        }
        SetPaint(&body, darkSteel, 0.4f);       // The struts in front of the pilot.
        AddTube(&body, (Vector3){ s * 0.36f, 0.34f, -1.02f }, (Vector3){ s * 0.40f, 0.98f, -0.92f }, 0.020f, 0.020f, 7, false);
        AddTube(&body, (Vector3){ s * 0.36f, 0.34f, -0.30f }, (Vector3){ s * 0.40f, 0.98f, -0.88f }, 0.020f, 0.020f, 7, false);
        AddTube(&body, (Vector3){ s * 0.40f, 0.98f, -0.90f }, (Vector3){ s * -0.36f, 0.34f, -1.02f }, 0.005f, 0.005f, 4, false);
        // Undercarriage: two V struts, wheels with cloth covers and a small wing around the axle.
        AddTube(&body, (Vector3){ s * 0.34f, -0.38f, -1.05f }, (Vector3){ s * 0.70f, -1.02f, -0.78f }, 0.022f, 0.022f, 7, false);
        AddTube(&body, (Vector3){ s * 0.34f, -0.38f, -0.30f }, (Vector3){ s * 0.70f, -1.02f, -0.74f }, 0.022f, 0.022f, 7, false);
        AddTube(&body, (Vector3){ s * 0.34f, -0.38f, -1.05f }, (Vector3){ s * -0.70f, -1.02f, -0.78f }, 0.005f, 0.005f, 4, false);
        AddTire(&body, (Vector3){ s * 0.84f, -1.02f, -0.76f }, 0.38f, 0.10f, (Color){ 74, 72, 70, 255 });
        SetPaint(&body, baronRed, 0.3f);
        for (int face = -1; face <= 1; face += 2) AddTube(&body, (Vector3){ s * 0.84f + 0.052f * (float)face, -1.02f, -0.76f }, (Vector3){ s * 0.84f + 0.095f * (float)face, -1.02f, -0.76f }, 0.315f, 0.05f, 22, false);
        Wing tail = { { 0.0f, 0.22f, 2.28f }, { s * 1.28f, 0.22f, 2.92f }, 1.22f, 0.52f, 0.05f, { 0, 1, 0 }, 0.12f, 0.6f };
        SetPaint(&body, baronRed, 0.3f);
        AddWing(&body, &tail, 0.62f);
        surfaceLines = (SurfaceLines){ 5, 0.012f, baronDark, 0.0f, 0.0f };
        AddSurface(model, &tail, 0.06f, 0.98f, 0.62f, PART_ELEVATOR, 24.0f, baronRed, 0.3f);
        surfaceLines = (SurfaceLines){ 0 };
        SetPaint(&body, darkSteel, 0.4f);
        AddTube(&body, (Vector3){ s * 0.10f, -0.06f, 2.85f }, (Vector3){ s * 0.72f, 0.20f, 2.95f }, 0.012f, 0.012f, 6, false);
        // Two Spandau machine guns, with holes to cool the barrels, fire through the propeller.
        SetPaint(&body, darkSteel, 0.5f);
        AddTube(&body, (Vector3){ s * 0.13f, 0.56f, -1.45f }, (Vector3){ s * 0.13f, 0.56f, -0.62f }, 0.036f, 0.036f, 10, true);
        AddTube(&body, (Vector3){ s * 0.13f, 0.56f, -1.58f }, (Vector3){ s * 0.13f, 0.56f, -1.45f }, 0.014f, 0.014f, 7, true);
        AddBox(&body, (Vector3){ s * 0.13f, 0.555f, -0.36f }, (Vector3){ 0.075f, 0.135f, 0.54f });
        AddTube(&body, (Vector3){ s * 0.13f, 0.62f, -0.12f }, (Vector3){ s * 0.13f, 0.72f, -0.12f }, 0.006f, 0.006f, 5, true);
        SetPaint(&body, ink, 0.1f);
        for (int i = 0; i < 7; i++) for (int k = 0; k < 3; k++) {
            float a = PI * (0.25f + 0.25f * (float)k);
            AddDisc(&body, (Vector3){ s * 0.13f + cosf(a) * 0.0365f, 0.56f + sinf(a) * 0.0365f, -1.38f + 0.11f * (float)i }, (Vector3){ cosf(a), sinf(a), 0 }, 0.013f, 6);
        }
        SetPaint(&body, (Color){ 176, 140, 66, 255 }, 0.5f);       // The belt of cartridges.
        for (int i = 0; i < 5; i++) AddTube(&body, (Vector3){ s * (0.17f + 0.028f * (float)i), 0.55f - 0.008f * (float)(i * i), -0.48f }, (Vector3){ s * (0.17f + 0.028f * (float)i), 0.55f - 0.008f * (float)(i * i), -0.40f }, 0.010f, 0.010f, 6, true);
    }
    Wing axle = { { -0.72f, -1.02f, -1.02f }, { 0.72f, -1.02f, -1.02f }, 0.55f, 0.55f, 0.13f, { 0, 1, 0 }, 0.0f, 0.0f };
    SetPaint(&body, baronRed, 0.3f);
    AddWing(&body, &axle, 1.0f);
    // No fin: only a rudder with the shape of a comma, on a white ground.
    Wing rudder = { { 0.0f, 0.02f, 3.22f }, { 0.0f, 1.00f, 3.18f }, 0.72f, 0.66f, 0.055f, { 1, 0, 0 }, 0.45f, 0.55f };
    surfaceCross = 0.0f;
    AddSurface(model, &rudder, 0.0f, 1.0f, 0.02f, PART_RUDDER, 26.0f, ivory, 0.3f);
    ModelPart *tailPart = &model->parts[model->partCount - 1];
    BeginMovingPart(tailPart->pivot);
    body.kind = SHAPE_RUDDER;
    for (int face = -1; face <= 1; face += 2) {
        SetPaint(&body, ink, 0.2f);
        AddWingSeam(&body, &rudder, (float)face, 0.52f, 0.20f, 0.52f, 0.86f, 0.095f);
        AddWingSeam(&body, &rudder, (float)face, 0.26f, 0.53f, 0.80f, 0.53f, 0.095f);
    }
    EndMovingPart(model, PART_RUDDER, tailPart->pivot, tailPart->axis, 26.0f);
    // The skid of the tail turns with a cord of rubber.
    SetPaint(&body, ash, 0.3f);
    AddTube(&body, (Vector3){ 0, 0.02f, 3.02f }, (Vector3){ 0, -0.38f, 3.44f }, 0.024f, 0.030f, 8, true);
    SetPaint(&body, steel, 0.4f);
    AddBox(&body, (Vector3){ 0, -0.385f, 3.45f }, (Vector3){ 0.07f, 0.02f, 0.12f });
    // An open cockpit, with its leather edge and a small windshield.
    AddTub(whole, 0.27f, 0.28f, 1.02f, -0.30f);
    SetPaint(&body, (Color){ 74, 46, 30, 255 }, 0.4f);
    for (int i = 0; i < 24; i++) {
        float a0 = (float)i / 24.0f * 2.0f * PI, a1 = (float)(i + 1) / 24.0f * 2.0f * PI;
        Vector3 a = { cosf(a0) * 0.285f, 0, 0.65f + sinf(a0) * 0.39f }, b = { cosf(a1) * 0.285f, 0, 0.65f + sinf(a1) * 0.39f };
        a.y = 0.485f - a.x * a.x * 1.1f;
        b.y = 0.485f - b.x * b.x * 1.1f;
        AddTube(&body, a, b, 0.026f, 0.026f, 6, false);
    }
    SetPaint(&body, (Color){ 150, 190, 200, 80 }, 1.0f);
    AddQuad(&body, (Vector3){ -0.15f, 0.49f, 0.20f }, (Vector3){ 0.15f, 0.49f, 0.20f }, (Vector3){ 0.12f, 0.67f, 0.28f }, (Vector3){ -0.12f, 0.67f, 0.28f }, (Vector3){ 0, 0.4f, -1 });
    AddDashboard((Vector3){ 0, 0.26f, 0.32f }, 0.22f, 0.20f, 3);
    AddSeat((Vector3){ 0, 0.68f, 0.74f }, (Color){ 116, 84, 54, 255 }, false);
    AddPerson((Vector3){ 0, 0.68f, 0.74f }, LEATHER_CAP, (Color){ 62, 48, 38, 255 }, (Color){ 84, 56, 36, 255 });
    AddBlades(2, 1.31f, 0.24f, 0.17f, 34.0f, ash, (Color){ 138, 98, 58, 255 }, true);
    SetPaint(&piece, steel, 0.6f);
    AddTube(&piece, (Vector3){ 0, 0, -0.05f }, (Vector3){ 0, 0, 0.06f }, 0.095f, 0.105f, 16, true);
    SetPaint(&piece, darkSteel, 0.5f);
    for (int i = 0; i < 8; i++) {
        float a = (float)i / 8.0f * 2.0f * PI;
        AddTube(&piece, (Vector3){ cosf(a) * 0.068f, sinf(a) * 0.068f, -0.065f }, (Vector3){ cosf(a) * 0.068f, sinf(a) * 0.068f, -0.04f }, 0.012f, 0.012f, 6, true);
    }
    FinishPart(model, PART_PROPELLER, (Vector3){ 0, 0, -2.10f }, (Vector3){ 0, 0, 1 }, 0.0f);
    model->discCenter = (Vector3){ 0, 0, -2.11f };
    model->discRadius = 1.31f;
    // It never had lamps. These points only tell where the game puts the trails.
    model->lights[0] = (Vector3){ -3.58f, 1.02f, -0.8f };
    model->lights[1] = (Vector3){ 3.58f, 1.02f, -0.8f };
    model->lights[2] = (Vector3){ 0, 0.6f, 3.9f };
    SetWheels(model, (Vector3){ 0, -0.40f, 3.46f }, (Vector3){ 0.84f, -1.40f, -0.76f });
}

// --- Mil Mi-26 -------------------------------------------------------------

static const Color aeroBlue = { 30, 86, 158, 255 }, aeroWhite = { 232, 234, 236, 255 }, aeroGray = { 158, 166, 174, 255 }, doorShade = { 112, 120, 132, 255 };

static Paint PaintHalo(Vector3 p, float angle) {
    float side = fabsf(cosf(angle));
    if (p.z < -10.35f && p.z > -12.75f && p.y > 0.05f - (p.z + 11.5f) * 0.10f && p.y < 1.28f && sinf(angle) > 0.0f) {
        float turn = atan2f(fabsf(p.x), -(p.z + 9.6f));
        bool post = turn < 0.030f || fabsf(turn - 0.42f) < 0.032f || fabsf(turn - 0.92f) < 0.040f;
        return post ? Matte(aeroWhite) : Glass();
    }
    if (p.z < -11.0f && p.y < -0.55f && p.y > -1.15f && side > 0.35f && p.z > -12.4f) return Glass();      // They look down to place the load.
    float line = p.y + 0.62f - fmaxf(p.z - 4.5f, 0.0f) * 0.155f;
    if (line > 0.0f && line < 0.80f) return Glossy(aeroBlue);
    return Glossy(line <= 0.0f ? aeroGray : aeroWhite);
}

static Paint PaintHaloFin(Vector3 p, float angle) {
    (void)angle;
    return Glossy(p.y > 4.55f ? aeroBlue : p.y > 4.25f ? aeroWhite : p.y > 3.95f ? aeroBlue : aeroWhite);
}

void BuildMi26(AircraftModel *model) {
    static const Section hull[] = {
        { -13.10f, -0.66f, 0.10f, 0.10f, 0.10f, 2.0f }, { -12.80f, -0.64f, 0.72f, 0.66f, 0.66f, 2.0f }, { -12.10f, -0.58f, 1.30f, 1.46f, 1.20f, 2.1f }, { -11.10f, -0.50f, 1.66f, 2.06f, 1.62f, 2.3f },
        { -9.60f, -0.42f, 1.84f, 2.34f, 1.84f, 2.7f }, { -6.0f, -0.40f, 1.88f, 2.38f, 1.90f, 2.9f }, { 3.6f, -0.40f, 1.88f, 2.38f, 1.90f, 2.9f }, { 6.6f, -0.12f, 1.62f, 2.10f, 1.52f, 2.7f },
        { 9.6f, 0.52f, 1.10f, 1.42f, 1.04f, 2.4f }, { 13.0f, 1.06f, 0.76f, 0.94f, 0.74f, 2.2f }, { 17.2f, 1.46f, 0.52f, 0.66f, 0.54f, 2.1f }, { 19.0f, 1.66f, 0.26f, 0.36f, 0.28f, 2.0f },
    };
    static const Section housing[] = {
        { -8.70f, 2.30f, 0.62f, 0.60f, 0.50f, 2.6f }, { -8.0f, 2.36f, 1.18f, 0.92f, 0.60f, 3.0f }, { -4.6f, 2.40f, 1.34f, 1.10f, 0.70f, 3.2f }, { 0.8f, 2.40f, 1.34f, 1.30f, 0.70f, 3.0f },
        { 3.6f, 2.30f, 1.10f, 1.06f, 0.70f, 2.8f }, { 7.4f, 2.00f, 0.44f, 0.46f, 0.50f, 2.4f },
    };
    static const Color seam = { 150, 156, 164, 255 }, screw = { 168, 174, 182, 255 }, stencil = { 40, 46, 58, 255 };
    static const float rings[] = { -9.4f, -6.4f, -3.4f, -0.4f, 2.6f, 5.6f, 9.4f, 12.6f, 15.6f }, joints[] = { -6.9f, -5.0f, -2.6f, 0.4f, 2.8f };
    const Hull whole = { hull, COUNT_OF(hull) }, roof = { housing, COUNT_OF(housing) };
    body.slices = 70;
    AddLoft(&body, hull, COUNT_OF(hull), 42, PaintHalo);
    SetPaint(&body, aeroWhite, 0.5f);
    AddLoft(&body, housing, COUNT_OF(housing), 32, NULL);
    SetPaint(&body, seam, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.028f);
    AddHullRings(roof, joints, COUNT_OF(joints), 0.0f, 180.0f, 0.026f);
    SetPaint(&body, screw, 0.4f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -88.0f, 262.0f, 44, 0.06f, 0.022f);
    // The two big doors of the tail, and the ramp below them.
    SetPaint(&body, seam, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 3.7f, -PI * 0.5f, 9.2f, -PI * 0.5f, 0.040f);
    AddHullSeam(&body, hull, COUNT_OF(hull), 9.2f, -PI * 0.86f, 9.2f, -PI * 0.14f, 0.040f);
    // A fan cools the oil of the gearbox through this mouth, above the cockpit.
    SetPaint(&body, darkSteel, 0.4f);
    AddTube(&body, (Vector3){ 0, 3.12f, -8.62f }, (Vector3){ 0, 3.10f, -7.3f }, 0.44f, 0.46f, 22, false);
    AddDuct(&body, (Vector3){ 0, 3.12f, -8.62f }, (Vector3){ 0, 3.12f, -8.2f }, 0.42f, 0.38f, 22);
    AddFan((Vector3){ 0, 3.12f, -8.2f }, 0.38f);
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        // The round filters keep dust and stones out of the engines.
        SetPaint(&body, aeroWhite, 0.5f);
        AddTube(&body, (Vector3){ s * 0.78f, 2.62f, -8.35f }, (Vector3){ s * 0.78f, 2.62f, -7.7f }, 0.44f, 0.50f, 22, false);
        SetPaint(&body, aeroGray, 0.5f);
        AddEllipsoid(&body, (Vector3){ s * 0.78f, 2.62f, -8.72f }, (Vector3){ 0.50f, 0.50f, 0.34f }, 9, 20);
        SetPaint(&body, ink, 0.2f);
        AddTube(&body, (Vector3){ s * 0.78f, 2.62f, -8.62f }, (Vector3){ s * 0.78f, 2.62f, -8.35f }, 0.43f, 0.43f, 20, false);
        SetPaint(&body, (Color){ 96, 88, 82, 255 }, 0.6f);
        AddTube(&body, (Vector3){ s * 1.05f, 2.66f, -2.9f }, (Vector3){ s * 1.86f, 2.80f, -2.2f }, 0.40f, 0.42f, 18, false);
        AddDuct(&body, (Vector3){ s * 1.86f, 2.80f, -2.2f }, (Vector3){ s * 1.46f, 2.73f, -2.55f }, 0.40f, 0.36f, 18);
        SetPaint(&body, ink, 0.1f);
        AddDisc(&body, (Vector3){ s * 1.50f, 2.74f, -2.52f }, (Vector3){ s * 0.75f, 0.12f, 0.65f }, 0.36f, 16);
        model->exhausts[model->exhaustCount++] = (Vector3){ s * 1.90f, 2.80f, -2.15f };
        SetPaint(&body, seam, 0.3f);
        AddHatch(roof, s, -6.6f, -5.2f, 14.0f, 48.0f, 0.020f, 8);
        AddHatch(roof, s, -4.8f, -3.4f, 14.0f, 48.0f, 0.020f, 8);
        AddHatch(roof, s, -1.6f, 0.2f, 14.0f, 52.0f, 0.020f, 8);
        AddGrille(roof, s, 0.9f, 2.2f, 10.0f, 34.0f, 8, ink, aeroWhite);
        AddWindows(whole, s, -8.8f, 2.2f, 1.72f, 0.42f, 0.86f, 0.44f, NULL, 0);
        SetPaint(&body, doorShade, 0.3f);
        AddDoor(whole, s, s > 0.0f ? 1.0f : -8.6f, s > 0.0f ? 2.1f : -7.5f, -36.0f, 20.0f, 0.036f);
        AddDoor(whole, s, -12.0f, -11.2f, -24.0f, 4.0f, 0.030f);
        SetPaint(&body, stencil, 0.4f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "AEROFLOT", s > 0.0f ? 0.4f : -6.4f, 1.16f, 0.72f);
        AddCenteredText(whole, s, "RA-06031", 10.9f, 1.02f, 0.40f);
        // Main wheels on long legs, with a strut that feels the weight of the load.
        SetPaint(&body, aeroGray, 0.5f);
        AddTube(&body, (Vector3){ s * 1.70f, -1.55f, 2.25f }, (Vector3){ s * 3.35f, -2.95f, 2.25f }, 0.15f, 0.12f, 12, true);
        AddTube(&body, (Vector3){ s * 1.70f, -1.60f, 0.80f }, (Vector3){ s * 3.30f, -2.92f, 2.10f }, 0.09f, 0.08f, 9, false);
        AddTube(&body, (Vector3){ s * 1.86f, 0.55f, 2.25f }, (Vector3){ s * 3.35f, -2.75f, 2.25f }, 0.15f, 0.15f, 12, true);
        SetPaint(&body, steel, 0.8f);
        AddTube(&body, (Vector3){ s * 2.85f, -1.64f, 2.25f }, (Vector3){ s * 3.37f, -2.80f, 2.25f }, 0.09f, 0.09f, 10, false);
        for (int k = 0; k < 2; k++) AddTire(&body, (Vector3){ s * (3.18f + 0.62f * (float)k), -3.14f, 2.25f }, 0.56f, 0.38f, rubber);
        AddTire(&body, (Vector3){ s * 0.24f, -3.25f, -6.90f }, 0.45f, 0.26f, rubber);
        Wing stabilizer = { { s * 0.15f, 2.50f, 15.8f }, { s * 3.05f, 2.50f, 16.6f }, 1.90f, 1.20f, 0.12f, { 0, 1, 0 }, 0.03f, 0.5f };
        SetPaint(&body, aeroWhite, 0.5f);
        AddWing(&body, &stabilizer, 1.0f);
        AddSkinLines(&stabilizer, 3, 0.97f, 14, seam, screw, 0.022f);
        SetPaint(&body, ink, 0.3f);         // Wipers.
        Vector3 low = GetHullPoint(hull, COUNT_OF(hull), -12.55f, GetSideAngle(s, 64.0f)), high = GetHullPoint(hull, COUNT_OF(hull), -11.95f, GetSideAngle(s, 74.0f));
        AddTube(&body, Vector3Add(low, (Vector3){ 0, 0.04f, -0.05f }), Vector3Add(high, (Vector3){ 0, 0.04f, -0.05f }), 0.016f, 0.016f, 5, false);
        AddLandingLight((Vector3){ s * 0.55f, -1.28f, -12.55f }, 0.13f);
    }
    SetPaint(&body, aeroGray, 0.5f);
    AddTube(&body, (Vector3){ 0, -2.10f, -6.70f }, (Vector3){ 0, -3.20f, -6.90f }, 0.13f, 0.11f, 12, true);
    AddTube(&body, (Vector3){ 0, -2.15f, -5.70f }, (Vector3){ 0, -2.95f, -6.80f }, 0.07f, 0.06f, 8, false);
    // The hook hangs in the middle, right below the rotor.
    SetPaint(&body, darkSteel, 0.6f);
    AddTube(&body, (Vector3){ 0, -2.28f, 0.0f }, (Vector3){ 0, -2.62f, 0.0f }, 0.05f, 0.05f, 8, false);
    AddRing(&body, (Vector3){ 0, -2.76f, 0.0f }, (Vector3){ 1, 0, 0 }, 0.13f, 0.035f, 14, 5);
    // The tail fin leans back, and one of its sides is rounder: in fast flight it helps the tail rotor.
    Wing fin = { { 0.0f, 1.30f, 15.0f }, { 0.0f, 5.55f, 19.0f }, 4.3f, 2.1f, 0.15f, { 1, 0, 0 }, 0.02f, 0.5f };
    AddPaintedWing(&body, &fin, 1.0f, 14, PaintHaloFin);
    AddSkinLines(&fin, 4, 0.97f, 20, seam, screw, 0.024f);
    SetPaint(&body, aeroWhite, 0.5f);
    AddTube(&body, (Vector3){ 0, 3.42f, 5.8f }, (Vector3){ 0, 2.14f, 16.8f }, 0.17f, 0.15f, 10, true);      // The shaft of the tail rotor.
    AddTube(&body, (Vector3){ 0.02f, 5.05f, 19.75f }, (Vector3){ 0.74f, 5.05f, 19.75f }, 0.34f, 0.26f, 16, true);
    SetPaint(&body, darkSteel, 0.4f);
    AddTube(&body, (Vector3){ 0, 1.15f, 18.0f }, (Vector3){ 0, 0.30f, 18.9f }, 0.05f, 0.04f, 7, true);
    AddTube(&body, (Vector3){ 0, 3.4f, 0.0f }, (Vector3){ 0, 4.42f, 0.0f }, 0.42f, 0.30f, 20, false);
    AddAntenna((Vector3){ 0, 1.96f, -9.6f }, 0.40f, 0.40f, aeroGray);
    AddAntenna((Vector3){ 0, -2.28f, -3.6f }, -0.36f, 0.40f, aeroGray);
    AddBeacon((Vector3){ 0, 3.50f, 3.1f }, 0.10f);
    AddBeacon((Vector3){ 0, -2.36f, -1.8f }, 0.10f);
    AddBlades(8, 16.0f, 1.00f, 0.76f, 8.0f, (Color){ 62, 68, 76, 255 }, (Color){ 226, 176, 40, 255 }, false);
    AddRotorHub(8, 0.62f, 2.20f);
    FinishPart(model, PART_MAIN_ROTOR, (Vector3){ 0, 4.55f, 0.0f }, (Vector3){ 0, 1, 0 }, 0.0f);
    piece.transform = MatrixRotateY(90.0f * DEG2RAD);
    AddBlades(5, 3.8f, 0.52f, 0.44f, 12.0f, (Color){ 62, 68, 76, 255 }, (Color){ 226, 176, 40, 255 }, true);
    AddSpinner(0.30f, 0.26f, darkSteel);
    FinishPart(model, PART_TAIL_ROTOR, (Vector3){ 0.84f, 5.05f, 19.75f }, (Vector3){ 1, 0, 0 }, 0.0f);
    model->discCenter = (Vector3){ 0, 4.50f, 0.0f };
    model->discRadius = 16.0f;
    AddLights(model, (Vector3){ 3.08f, 2.50f, 17.2f }, (Vector3){ 0.0f, 5.60f, 21.0f }, 0.08f);
    SetWheels(model, (Vector3){ 0, -3.70f, -6.90f }, (Vector3){ 3.50f, -3.70f, 2.25f });
}

// --- LZ 129 Hindenburg -----------------------------------------------------

static const Color dope = { 156, 160, 165, 255 }, dopeDark = { 132, 137, 143, 255 };

static Paint PaintAirship(Vector3 p, float angle) {
    // The cloth on the upper side carries iron oxide against the sun, so it looks a little darker.
    (void)p;
    return (Paint){ sinf(angle) > 0.82f ? (Color){ 146, 149, 153, 255 } : dope, 0.45f, 0.0f };
}

static Paint PaintPlainFin(Vector3 p, float angle) {
    (void)p;
    (void)angle;
    return (Paint){ dope, 0.45f, 0.0f };
}

static bool flagShown = true;       // What the player wants, in the edition that has the flag.

void ShowFlagOf1936(bool shown) { flagShown = shown; }

// There are two editions of the game. The historical one has the flag that the
// German state of 1936 made every aircraft wear, and the story of the tail in
// the hangar tells it. The settings of that edition can take it off. The usual
// one leaves the fins without a flag, because some countries and stores do not
// accept its symbol, so nothing of it is even compiled there.
#if defined(GABRIEL_HISTORICAL)
bool HasFlagOf1936(void) { return true; }
bool IsFlagOf1936Shown(void) { return flagShown; }

#define EMBLEM_Z 90.0f
#define EMBLEM_Y 15.2f

static Paint PaintFlagFin(Vector3 p, float angle) {
    (void)angle;
    float y = fabsf(p.y), dy = y - EMBLEM_Y, dz = p.z - EMBLEM_Z;
    if (dy * dy + dz * dz < 3.55f * 3.55f) return Matte(ivory);
    return y > 10.6f && y < 19.8f ? Matte((Color){ 188, 32, 36, 255 }) : (Paint){ dope, 0.45f, 0.0f };
}

// A line on a vertical fin, between two points of the space.
static void AddFinLine(const Wing *fin, float face, Vector2 from, Vector2 to, float width) {
    Vector2 ends[2] = { from, to };
    float span[2], chord[2];
    for (int i = 0; i < 2; i++) {
        span[i] = (ends[i].y - fin->root.y) / (fin->tip.y - fin->root.y);
        chord[i] = (ends[i].x - Lerp(fin->root.z, fin->tip.z, span[i])) / Lerp(fin->rootChord, fin->tipChord, span[i]);
    }
    AddWingSeam(&body, fin, face, span[0], chord[0], span[1], chord[1], width);
}

// Every side shows it with the same turn.
static void AddFinFlag(const Wing *fin, float up) {
    const float arm = 2.15f, width = 0.86f;
    SetPaint(&body, ink, 0.3f);
    for (int i = 0; i < 8; i++) {
        float face = i < 4 ? -1.0f : 1.0f, a = (45.0f + 90.0f * (float)i) * DEG2RAD;
        Vector2 out = { cosf(a), sinf(a) }, turn = { out.y, -out.x };       // Clockwise for whoever looks at it.
        Vector2 end = Vector2Scale(out, arm), hook = Vector2Add(end, Vector2Scale(turn, arm));
        Vector2 start = Vector2Subtract(end, Vector2Scale(turn, width * 0.5f));
        #define ON_FIN(v) ((Vector2){ EMBLEM_Z - face * (v).x, up * EMBLEM_Y + (v).y })
        AddFinLine(fin, face, ON_FIN(((Vector2){ 0, 0 })), ON_FIN(end), width);
        AddFinLine(fin, face, ON_FIN(start), ON_FIN(hook), width);
        #undef ON_FIN
    }
}

static PaintFunction GetFinPaint(bool flag) { return flag ? PaintFlagFin : PaintPlainFin; }
#else
bool HasFlagOf1936(void) { return false; }
bool IsFlagOf1936Shown(void) { return flagShown && HasFlagOf1936(); }
static void AddFinFlag(const Wing *fin, float up) { (void)fin; (void)up; }
static PaintFunction GetFinPaint(bool flag) { (void)flag; return PaintPlainFin; }
#endif

void BuildHindenburg(AircraftModel *model, bool flag) {
    static const Section hull[] = {
        { -122.4f, 0.0f, 0.5f, 0.5f, 0.5f, 2.0f }, { -121.4f, 0.0f, 2.9f, 2.9f, 2.9f, 2.0f }, { -118.0f, 0.0f, 6.4f, 6.4f, 6.4f, 2.0f }, { -111.0f, 0.0f, 10.6f, 10.6f, 10.6f, 2.0f }, { -100.0f, 0.0f, 14.6f, 14.6f, 14.6f, 2.0f },
        { -86.0f, 0.0f, 17.6f, 17.6f, 17.6f, 2.0f }, { -68.0f, 0.0f, 19.6f, 19.6f, 19.6f, 2.0f }, { -44.0f, 0.0f, 20.5f, 20.5f, 20.5f, 2.0f }, { -10.0f, 0.0f, 20.6f, 20.6f, 20.6f, 2.0f }, { 20.0f, 0.0f, 19.9f, 19.9f, 19.9f, 2.0f },
        { 48.0f, 0.0f, 17.7f, 17.7f, 17.7f, 2.0f }, { 72.0f, 0.0f, 14.2f, 14.2f, 14.2f, 2.0f }, { 92.0f, 0.0f, 9.9f, 9.9f, 9.9f, 2.0f }, { 108.0f, 0.0f, 5.7f, 5.7f, 5.7f, 2.0f }, { 118.0f, 0.0f, 2.6f, 2.6f, 2.6f, 2.0f }, { 122.5f, 0.0f, 0.5f, 0.5f, 0.5f, 2.0f },
    };
    static const Section car[] = {
        { -4.6f, 0.0f, 0.25f, 0.25f, 0.25f, 2.0f }, { -4.1f, 0.0f, 0.85f, 0.85f, 0.85f, 2.0f }, { -2.6f, 0.0f, 1.25f, 1.30f, 1.30f, 2.2f }, { 0.4f, 0.0f, 1.32f, 1.38f, 1.38f, 2.2f }, { 2.6f, 0.0f, 0.95f, 1.0f, 1.0f, 2.0f }, { 3.6f, 0.0f, 0.42f, 0.42f, 0.42f, 2.0f },
    };
    static const Section gondola[] = {
        { -77.4f, -20.9f, 0.4f, 0.9f, 0.35f, 2.2f }, { -76.4f, -20.9f, 1.15f, 1.6f, 1.0f, 2.4f }, { -74.6f, -20.9f, 1.45f, 2.0f, 1.45f, 2.8f }, { -71.0f, -20.9f, 1.45f, 1.9f, 1.45f, 2.8f }, { -68.6f, -20.9f, 1.05f, 1.6f, 1.05f, 2.4f }, { -67.4f, -20.8f, 0.4f, 0.8f, 0.4f, 2.0f },
    };
    static const Color rib = { 128, 133, 139, 255 }, doorSeam = { 96, 101, 108, 255 }, gothic = { 172, 30, 34, 255 };
    const Hull whole = { hull, COUNT_OF(hull) }, bridge = { gondola, COUNT_OF(gondola) };
    // Thirty-six flat strips of cloth over the girders.
    body.slices = 46;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintAirship);
    SetPaint(&body, rib, 0.35f);
    for (int i = 0; i < 18; i++) {
        float a = (float)i * 20.0f * DEG2RAD;
        for (int k = 0; k < 5; k++) AddHullSeam(&body, hull, COUNT_OF(hull), -116.0f + 45.6f * (float)k, a, -70.4f + 45.6f * (float)k, a, 0.17f);
    }
    static const float mains[] = { -108.0f, -93.0f, -78.0f, -63.0f, -48.0f, -33.0f, -18.0f, -3.0f, 12.0f, 27.0f, 42.0f, 57.0f, 71.0f, 84.0f, 97.0f, 109.0f };
    AddHullRings(whole, mains, COUNT_OF(mains), 0.0f, 360.0f, 0.20f);
    SetPaint(&body, dopeDark, 0.35f);
    for (int i = 0; i < COUNT_OF(mains) - 1; i++) {      // Vents on the back let the hydrogen of the valves go.
        float z = (mains[i] + mains[i + 1]) * 0.5f;
        AddHullPatch(&body, hull, COUNT_OF(hull), z - 1.2f, 86.0f * DEG2RAD, z + 1.2f, 94.0f * DEG2RAD);
    }
    // The cone that locks into the mast, with its reinforced plates.
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, (Vector3){ 0, 0, -123.6f }, (Vector3){ 0, 0, -121.9f }, 0.35f, 1.1f, 18, true);
    AddTube(&body, (Vector3){ 0, 0, -124.4f }, (Vector3){ 0, 0, -123.6f }, 0.14f, 0.14f, 10, true);
    SetPaint(&body, doorSeam, 0.4f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -119.4f, 0.0f, -119.4f, 2.0f * PI, 0.14f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -115.6f, 0.0f, -115.6f, 2.0f * PI, 0.14f);

    // The car of the officers. The passengers live inside the hull.
    SetPaint(&body, dope, 0.5f);
    AddLoft(&body, gondola, COUNT_OF(gondola), 26, NULL);
    SetPaint(&body, doorSeam, 0.4f);
    AddHullSeam(&body, gondola, COUNT_OF(gondola), -74.8f, PI, -74.8f, 2.0f * PI, 0.05f);
    AddHullSeam(&body, gondola, COUNT_OF(gondola), -71.4f, PI, -71.4f, 2.0f * PI, 0.05f);
    SetPaint(&body, darkSteel, 0.5f);
    AddTube(&body, (Vector3){ 0, -22.2f, -71.6f }, (Vector3){ 0, -23.8f, -71.6f }, 0.20f, 0.16f, 12, true);
    AddTire(&body, (Vector3){ 0, -23.95f, -71.6f }, 0.65f, 0.42f, rubber);
    AddTube(&body, (Vector3){ 0, -22.4f, 92.6f }, (Vector3){ 0, -23.8f, 92.6f }, 0.20f, 0.16f, 12, true);
    AddTire(&body, (Vector3){ 0, -23.95f, 92.6f }, 0.65f, 0.42f, rubber);

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        for (int i = 0; i < 9; i++) {
            float z = -76.3f + 0.92f * (float)i;
            SetPaint(&body, glass, 0.9f);
            AddHullPatch(&body, gondola, COUNT_OF(gondola), z, GetSideAngle(s, -14.0f), z + 0.72f, GetSideAngle(s, 26.0f));
        }
        SetPaint(&body, doorSeam, 0.4f);
        AddDoor(bridge, s, -70.2f, -69.2f, -60.0f, 24.0f, 0.05f);
        // The slanted windows of the two promenades, where the passengers looked straight down.
        for (int i = 0; i < 14; i++) {
            float z = -45.0f + 1.05f * (float)i;
            if (i == 6 || i == 7) continue;
            for (int row = 0; row < 2; row++) {
                float low = row == 0 ? -58.0f : -51.0f;
                SetPaint(&body, glass, 0.9f);
                AddHullPatch(&body, hull, COUNT_OF(hull), z, GetSideAngle(s, low), z + 0.80f, GetSideAngle(s, low + 4.2f));
            }
        }
        SetPaint(&body, doorSeam, 0.4f);
        AddDoor(whole, s, -46.0f, -29.0f, -60.5f, -44.5f, 0.14f);
        SetPaint(&body, gothic, 0.3f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "Hindenburg", s > 0.0f ? -73.0f : -98.0f, 3.2f, 3.3f);
        SetPaint(&body, ink, 0.3f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "D-LZ129", s > 0.0f ? 14.0f : -14.0f, 0.4f, 4.6f);
        // Four diesels, each one in a car with its mechanic, push with wooden propellers.
        for (int i = 0; i < 2; i++) {
            Vector3 center = i == 0 ? (Vector3){ s * 19.4f, -13.6f, -4.0f } : (Vector3){ s * 16.6f, -13.9f, 37.0f };
            Vector3 inside = { center.x * 0.80f, center.y * 0.80f, center.z };
            body.transform = MatrixTranslate(center.x, center.y, center.z);
            SetPaint(&body, dope, 0.5f);
            AddLoft(&body, car, COUNT_OF(car), 24, NULL);
            const Hull shell = { car, COUNT_OF(car) };
            SetPaint(&body, doorSeam, 0.4f);
            static const float hoops[] = { -2.9f, -0.6f, 1.5f };
            AddHullRings(shell, hoops, COUNT_OF(hoops), 0.0f, 360.0f, 0.045f);
            AddGrille(shell, s, -3.85f, -3.05f, -30.0f, 30.0f, 6, ink, dopeDark);
            AddGrille(shell, -s, -3.85f, -3.05f, -30.0f, 30.0f, 6, ink, dopeDark);
            SetPaint(&body, glass, 0.9f);
            for (int k = 0; k < 2; k++) AddHullPatch(&body, car, COUNT_OF(car), -2.0f + 1.6f * (float)k, GetSideAngle(s, 8.0f), -1.0f + 1.6f * (float)k, GetSideAngle(s, 34.0f));
            SetPaint(&body, darkSteel, 0.4f);
            AddTube(&body, (Vector3){ 0, -1.2f, 1.0f }, (Vector3){ s * 0.5f, -1.75f, 1.5f }, 0.14f, 0.12f, 10, true);
            body.transform = MatrixIdentity();
            SetPaint(&body, dopeDark, 0.4f);
            for (int k = 0; k < 4; k++) {
                float dz = k < 2 ? -2.4f : 1.4f, dy = k % 2 == 0 ? 1.0f : -0.9f;
                AddTube(&body, (Vector3){ center.x, center.y + dy, center.z + dz }, (Vector3){ inside.x + s * dy * 1.2f, inside.y + dy * 2.4f, center.z + dz * 1.3f }, 0.13f, 0.13f, 8, false);
            }
            Vector3 low = { center.x, center.y + 0.9f, center.z - 0.4f }, high = { inside.x, inside.y + 0.8f, center.z - 0.4f };
            SetPaint(&body, doorSeam, 0.4f);        // The ladder of the mechanic.
            for (int k = 0; k < 7; k++) {
                Vector3 at = Vector3Lerp(low, high, (float)k / 7.0f);
                AddTube(&body, (Vector3){ at.x, at.y + 0.3f, at.z - 0.3f }, (Vector3){ at.x, at.y + 0.3f, at.z + 0.3f }, 0.03f, 0.03f, 5, false);
            }
            AddBlades(4, 3.0f, 0.52f, 0.34f, -30.0f, (Color){ 112, 74, 46, 255 }, steel, true);
            AddSpinner(0.42f, 0.5f, darkSteel);
            FinishPart(model, PART_PROPELLER, (Vector3){ center.x, center.y, center.z + 3.9f }, (Vector3){ 0, 0, 1 }, 0.0f);
            model->exhausts[model->exhaustCount++] = (Vector3){ center.x, center.y - 1.7f, center.z + 1.6f };
        }
        Wing plane = { { s * 7.0f, 0.0f, 66.0f }, { s * 21.6f, 0.0f, 84.0f }, 38.0f, 19.0f, 0.075f, { 0, 1, 0 }, 0.03f, 0.80f };
        SetPaint(&body, dope, 0.45f);
        AddWing(&body, &plane, 0.80f);
        AddSkinLines(&plane, 6, 0.80f, 2, rib, rib, 0.16f);
        surfaceLines = (SurfaceLines){ 6, 0.12f, rib, 0.0f, 0.0f };
        AddSurface(model, &plane, 0.18f, 0.96f, 0.80f, PART_ELEVATOR, 20.0f, dope, 0.45f);
        // Above and below: the upper fin and the lower one.
        float up = side == 0 ? 1.0f : -1.0f;
        Wing fin = { { 0.0f, up * 7.0f, 66.0f }, { 0.0f, up * 21.6f, 84.0f }, 38.0f, 19.0f, 0.075f, { 1, 0, 0 }, 0.03f, 0.80f };
        PaintFunction paint = GetFinPaint(flag);
        AddPaintedWing(&body, &fin, 0.80f, 34, paint);
        AddPaintedSurface(model, &fin, 0.18f, 0.96f, 0.80f, PART_RUDDER, up * 18.0f, paint);
        surfaceLines = (SurfaceLines){ 0 };
        if (flag) AddFinFlag(&fin, up);
    }
    // Olive cloth covers the seams of the keel, where the crew walks from end to end.
    SetPaint(&body, dopeDark, 0.35f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -66.0f, -PI * 0.5f, 100.0f, -PI * 0.5f, 0.5f);
    AddLights(model, (Vector3){ 20.7f, 0.0f, -24.0f }, (Vector3){ 0.0f, 0.0f, 123.0f }, 0.28f);
    SetWheels(model, (Vector3){ 0, -24.60f, -71.6f }, (Vector3){ 0.4f, -24.60f, 92.6f });
}
