// The jets that came in version 2.1: Typhoon, Tomcat, Su-47, B-2, Falcon 900, Concorde and Tu-144.
#include "airframe.h"

#include <math.h>
#include <stddef.h>

#include "canvas.h"

// The part of the rear edge between two moving surfaces, which stays still.
static void AddFixedEdge(const Wing *wing, float from, float to, float cut) {
    Vector3 ends[2];
    float chords[2];
    for (int i = 0; i < 2; i++) {
        float span = i == 0 ? from : to;
        chords[i] = Lerp(wing->rootChord, wing->tipChord, span) * (1.0f - cut);
        ends[i] = Vector3Lerp(wing->root, wing->tip, span);
        ends[i].z += chords[i] / (1.0f - cut) * cut;
    }
    Wing edge = { ends[0], ends[1], chords[0], chords[1], wing->thickness * 1.2f, wing->up, 0.0f, 0.0f };
    AddWing(&body, &edge, 1.0f);
}

// --- Eurofighter Typhoon ---------------------------------------------------

static const Color stormGray = { 134, 144, 154, 255 }, stormDark = { 110, 120, 131, 255 }, stormLight = { 158, 166, 174, 255 };

static Paint PaintTyphoon(Vector3 p, float angle) {
    if (p.z < -7.05f) return Matte(stormLight);
    if (IsOpening(p, angle, 0.29f, -5.75f, -3.70f)) return Hole();
    if (p.z > 5.6f) return Matte(darkSteel);
    if (p.z > -6.6f && p.z < -5.75f && sinf(angle) > 0.86f) return Matte(ink);        // No reflections in front of the pilot.
    return Matte(sinf(angle) < -0.2f ? stormLight : stormGray);
}

static Paint PaintTyphoonIntake(Vector3 p, float angle) {
    (void)angle;
    return Matte(p.z < -2.72f ? stormDark : stormLight);
}

static Paint PaintTyphoonCanopy(Vector3 p, float angle) {
    if (sinf(angle) < -0.75f) return Hole();
    bool frame = sinf(angle) < 0.10f || (p.z > -5.10f && p.z < -4.99f) || p.z > -2.95f;
    return frame ? Matte(stormDark) : ClearGlass();
}

void BuildTyphoon(AircraftModel *model) {
    static const Section hull[] = {
        { -8.20f, 0.02f, 0.02f, 0.02f, 0.02f, 2.0f }, { -7.60f, 0.04f, 0.17f, 0.17f, 0.17f, 2.0f }, { -6.90f, 0.08f, 0.32f, 0.31f, 0.31f, 2.0f },
        { -6.10f, 0.12f, 0.44f, 0.42f, 0.42f, 2.0f }, { -5.20f, 0.14f, 0.54f, 0.52f, 0.50f, 2.1f }, { -4.20f, 0.14f, 0.62f, 0.62f, 0.55f, 2.2f },
        { -3.00f, 0.12f, 0.74f, 0.70f, 0.56f, 2.3f }, { -1.60f, 0.08f, 0.92f, 0.72f, 0.62f, 2.6f }, { 0.20f, 0.04f, 1.06f, 0.70f, 0.74f, 2.9f },
        { 2.40f, 0.02f, 1.10f, 0.66f, 0.76f, 3.0f }, { 4.20f, 0.02f, 1.08f, 0.60f, 0.70f, 2.8f }, { 5.70f, 0.03f, 1.02f, 0.52f, 0.56f, 2.6f }, { 6.25f, 0.03f, 0.98f, 0.46f, 0.48f, 2.6f },
    };
    static const Section intake[] = {
        { -2.85f, -0.82f, 0.88f, 0.26f, 0.34f, 2.8f }, { -2.70f, -0.82f, 0.95f, 0.30f, 0.39f, 2.8f }, { -1.20f, -0.74f, 1.00f, 0.34f, 0.44f, 3.0f },
        { 1.20f, -0.52f, 1.04f, 0.36f, 0.42f, 3.2f }, { 3.40f, -0.34f, 0.98f, 0.34f, 0.34f, 3.0f },
    };
    static const Section throat[] = { { -2.845f, -0.82f, 0.875f, 0.255f, 0.335f, 2.8f }, { -2.78f, -0.82f, 0.84f, 0.23f, 0.31f, 2.8f }, { -1.7f, -0.76f, 0.72f, 0.22f, 0.27f, 2.6f } };
    static const Section canopy[] = {
        { -6.05f, 0.50f, 0.05f, 0.03f, 0.06f, 2.0f }, { -5.70f, 0.52f, 0.25f, 0.22f, 0.06f, 2.0f }, { -5.05f, 0.56f, 0.40f, 0.50f, 0.06f, 2.0f },
        { -4.30f, 0.62f, 0.45f, 0.58f, 0.06f, 2.0f }, { -3.55f, 0.68f, 0.40f, 0.46f, 0.06f, 2.0f }, { -2.90f, 0.72f, 0.32f, 0.30f, 0.06f, 2.0f }, { -1.30f, 0.72f, 0.10f, 0.09f, 0.06f, 2.0f },
    };
    static const Section tank[] = {
        { -2.5f, 0.0f, 0.02f, 0.02f, 0.02f, 2.0f }, { -1.9f, 0.0f, 0.19f, 0.19f, 0.19f, 2.0f }, { -1.0f, 0.0f, 0.31f, 0.31f, 0.31f, 2.0f },
        { 1.0f, 0.0f, 0.31f, 0.31f, 0.31f, 2.0f }, { 2.1f, 0.0f, 0.16f, 0.16f, 0.16f, 2.0f }, { 2.8f, 0.0f, 0.03f, 0.03f, 0.03f, 2.0f },
    };
    static const Color seam = { 84, 93, 104, 255 }, screw = { 82, 91, 101, 255 };
    static const Color spain[] = { { 176, 44, 40, 255 }, { 222, 182, 58, 255 }, { 176, 44, 40, 255 } };
    static const float shares[] = { 1.0f, 0.70f, 0.38f };
    static const float rings[] = { -7.05f, -5.95f, -2.60f, -0.70f, 1.30f, 3.20f, 4.80f };
    const Hull whole = { hull, COUNT_OF(hull) }, chin = { intake, COUNT_OF(intake) };
    body.slices = 56;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintTyphoon);
    body.slices = 24;
    body.openEnds = true;
    AddLoft(&body, intake, COUNT_OF(intake), 32, PaintTyphoonIntake);
    body.openEnds = false;
    AddThroat(throat, COUNT_OF(throat), 28, stormDark, (Color){ 44, 47, 52, 255 });
    body.slices = 44;
    AddLoft(&body, canopy, COUNT_OF(canopy), 28, PaintTyphoonCanopy);
    // The wall between the two halves of the intake, and the lip that opens at low speed.
    SetPaint(&body, stormDark, 0.3f);
    AddBox(&body, (Vector3){ 0, -0.86f, -2.40f }, (Vector3){ 0.07f, 0.60f, 0.90f });
    AddBox(&body, (Vector3){ 0, -0.52f, -2.66f }, (Vector3){ 1.36f, 0.035f, 0.80f });
    SetPaint(&body, seam, 0.2f);
    AddHullSeam(&body, intake, COUNT_OF(intake), -2.42f, PI, -2.42f, 2.0f * PI, 0.020f);
    AddHullSeam(&body, intake, COUNT_OF(intake), -0.60f, PI, -0.60f, 2.0f * PI, 0.020f);
    AddHullSeam(&body, intake, COUNT_OF(intake), 1.60f, PI, 1.60f, 2.0f * PI, 0.020f);
    AddHullRings(whole, rings, COUNT_OF(rings), -10.0f, 190.0f, 0.020f);
    AddDoor(whole, 1.0f, -2.55f, -0.75f, 62.0f, 90.0f, 0.022f);        // The air brake behind the pilot.
    AddDoor(whole, -1.0f, -2.55f, -0.75f, 62.0f, 90.0f, 0.022f);
    SetPaint(&body, screw, 0.3f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -5.0f, 185.0f, 26, 0.055f, 0.020f);
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, (Vector3){ 0, 0.02f, -8.15f }, (Vector3){ 0, 0.02f, -8.90f }, 0.022f, 0.010f, 8, true);
    // The eye that sees heat, in front of the windshield, and the arm that takes fuel in flight.
    SetPaint(&body, darkSteel, 0.5f);
    AddTube(&body, (Vector3){ -0.24f, 0.46f, -6.18f }, (Vector3){ -0.24f, 0.60f, -6.18f }, 0.115f, 0.105f, 14, true);
    SetPaint(&body, glass, 1.0f);
    AddEllipsoid(&body, (Vector3){ -0.24f, 0.61f, -6.20f }, (Vector3){ 0.095f, 0.080f, 0.095f }, 8, 12);
    SetPaint(&body, seam, 0.2f);
    AddDoor(whole, 1.0f, -6.55f, -5.10f, 30.0f, 44.0f, 0.016f);

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        Wing wing = { { s * 0.90f, 0.00f, -2.30f }, { s * 5.35f, -0.14f, 3.55f }, 7.20f, 0.95f, 0.040f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing canard = { { s * 0.42f, 0.06f, -6.45f }, { s * 2.05f, -0.30f, -5.10f }, 1.55f, 0.52f, 0.045f, { s * 0.21f, 0.98f, 0 }, 0.0f, 0.0f };
        Wing strake = { { s * 0.56f, 0.42f, -4.55f }, { s * 0.92f, 0.52f, -3.75f }, 1.30f, 0.35f, 0.03f, { s * -0.3f, 0.95f, 0 }, 0.0f, 0.0f };
        SetPaint(&body, stormGray, 0.3f);
        AddWing(&body, &wing, 0.86f);
        AddWing(&body, &strake, 1.0f);
        AddSkinLines(&wing, 4, 0.86f, 30, seam, screw, 0.020f);
        SetPaint(&body, seam, 0.2f);
        for (int face = -1; face <= 1; face += 2) {       // The slats of the leading edge.
            AddWingSeam(&body, &wing, (float)face, 0.06f, 0.055f, 0.97f, 0.13f, 0.030f);
            AddWingSeam(&body, &wing, (float)face, 0.52f, 0.01f, 0.52f, 0.09f, 0.026f);
        }
        AddWingDoor(&wing, -1.0f, 0.12f, 0.44f, 0.22f, 0.52f, 0.016f);
        AddWingDoor(&wing, 1.0f, 0.30f, 0.34f, 0.40f, 0.44f, 0.016f);
        surfaceLines = (SurfaceLines){ 3, 0.018f, seam, 0.0f, 0.0f };
        AddSurface(model, &wing, 0.05f, 0.50f, 0.86f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 18.0f, stormGray, 0.3f);
        AddSurface(model, &wing, 0.51f, 0.95f, 0.86f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 22.0f, stormGray, 0.3f);
        AddSurface(model, &canard, 0.0f, 1.0f, 0.02f, PART_ELEVATOR, -18.0f, stormGray, 0.3f);
        surfaceLines = (SurfaceLines){ 0 };
        SetPaint(&body, darkSteel, 0.5f);       // The shaft of the canard.
        AddTube(&body, (Vector3){ s * 0.38f, 0.07f, -5.75f }, (Vector3){ s * 0.50f, 0.045f, -5.75f }, 0.10f, 0.09f, 10, true);
        // Pods at the tips: they listen to radars on one side and pull a decoy on the other.
        SetPaint(&body, stormDark, 0.35f);
        AddTube(&body, (Vector3){ s * 5.40f, -0.14f, 3.10f }, (Vector3){ s * 5.40f, -0.14f, 5.00f }, 0.12f, 0.12f, 12, true);
        AddTube(&body, (Vector3){ s * 5.40f, -0.14f, 2.50f }, (Vector3){ s * 5.40f, -0.14f, 3.10f }, 0.03f, 0.12f, 12, true);
        AddTube(&body, (Vector3){ s * 5.40f, -0.14f, 5.00f }, (Vector3){ s * 5.40f, -0.14f, 5.35f }, 0.12f, 0.05f, 12, true);
        // Hatches of the electronics and lettering.
        SetPaint(&body, seam, 0.2f);
        AddHatch(whole, s, -6.90f, -6.10f, -16.0f, 26.0f, 0.016f, 6);
        AddHatch(whole, s, -4.90f, -4.00f, -30.0f, -4.0f, 0.016f, 5);
        AddHatch(whole, s, -3.80f, -2.85f, -28.0f, 4.0f, 0.016f, 6);
        AddHatch(whole, s, 1.55f, 2.95f, 30.0f, 54.0f, 0.016f, 7);
        AddHatch(whole, s, 3.45f, 4.60f, 28.0f, 54.0f, 0.016f, 6);
        AddGrille(whole, s, 0.10f, 0.62f, 40.0f, 56.0f, 6, ink, stormDark);
        SetPaint(&body, (Color){ 214, 206, 150, 255 }, 0.3f);
        AddHullSeam(&body, hull, COUNT_OF(hull), -5.2f, GetSideAngle(s, 6.0f), -4.4f, GetSideAngle(s, 6.0f), 0.07f);
        SetPaint(&body, (Color){ 60, 66, 74, 255 }, 0.3f);
        AddCenteredText(whole, s, "11-08", -3.35f, 0.18f, 0.26f);
        AddCenteredText(whole, s, "C.16-45", 4.75f, 0.24f, 0.13f);
        SetPaint(&body, orange, 0.3f);          // The arrow of the rescue handle.
        AddHullPatch(&body, hull, COUNT_OF(hull), -4.55f, GetSideAngle(s, 26.0f), -4.35f, GetSideAngle(s, 30.0f));
        AddRoundel((Vector3){ s * 3.00f, s > 0.0f ? 0.075f : -0.21f, 2.55f }, (Vector3){ 0, s > 0.0f ? 1.0f : -1.0f, 0 }, 0.34f, spain, shares, 3);
        Vector3 normal, at = GetHullSkin(hull, COUNT_OF(hull), -1.60f, GetSideAngle(s, 24.0f), &normal);
        AddRoundel(at, normal, 0.24f, spain, shares, 3);
        // Two missiles half inside the belly, two more and a short one below each wing.
        AddMissile((Vector3){ s * 0.74f, -1.22f, -1.55f }, 3.66f, 0.089f, 0.26f, false, ivory, darkSteel);
        AddMissile((Vector3){ s * 0.70f, -0.92f, 2.35f }, 3.66f, 0.089f, 0.26f, false, ivory, darkSteel);
        for (int i = 0; i < 2; i++) {
            float x = i == 0 ? 2.35f : 4.30f, z = i == 0 ? 0.90f : 2.95f, y = -0.09f;
            Wing pylon = { { s * x, y, z }, { s * x, y - 0.36f, z + 0.25f }, 1.9f, 1.6f, 0.05f, { 1, 0, 0 }, 0.0f, 0.0f };
            SetPaint(&body, stormGray, 0.3f);
            AddWing(&body, &pylon, 1.0f);
            if (i == 1) AddMissile((Vector3){ s * x, y - 0.46f, z - 0.55f }, 2.90f, 0.083f, 0.24f, false, stormLight, glass);
        }
        SetPaint(&body, stormLight, 0.35f);
        AddPod((Vector3){ s * 2.35f, -0.76f, 1.75f }, tank, COUNT_OF(tank), NULL);
        for (int f = 0; f < 3; f++) {
            float a = (f == 0 ? 0.0f : f == 1 ? 180.0f : 270.0f) * DEG2RAD;
            Vector3 out = { cosf(a), sinf(a), 0.0f };
            Wing blade = { { s * 2.35f + out.x * 0.10f, -0.76f + out.y * 0.10f, 3.65f }, { s * 2.35f + out.x * 0.40f, -0.76f + out.y * 0.40f, 3.95f }, 0.62f, 0.34f, 0.05f, { -out.y, out.x, 0 }, 0.0f, 0.0f };
            AddWing(&body, &blade, 1.0f);
        }
        AddWicks(&wing, 0.35f, 0.94f, 4, 0.18f);
        AddNozzle((Vector3){ s * 0.50f, 0.02f, 6.10f }, 0.50f, 0.40f, 0.85f, 16);
        AddWell(model, chin, 0.75f, 2.05f, s > 0.0f ? 302.0f : 200.0f, s > 0.0f ? 340.0f : 238.0f);
        AddRetractableLeg(model, (Leg){ { s * 0.98f, -0.62f, 1.35f }, { s * 1.62f, -1.68f, 1.45f }, 0.37f, 0.25f, 1, { 0, 0, 1 }, s * -92.0f, stormLight, rubber });
        AddFlame(model, (Vector3){ s * 0.50f, 0.02f, 6.95f }, 0.35f, 4.2f);
    }
    // The fin, with the cross of Saint Andrew that every Spanish military aircraft wears on the rudder.
    Wing fin = { { 0.0f, 0.50f, 2.30f }, { 0.0f, 3.60f, 5.35f }, 4.10f, 1.35f, 0.045f, { 1, 0, 0 }, 0.0f, 0.0f };
    SetPaint(&body, stormGray, 0.3f);
    AddWing(&body, &fin, 0.74f);
    AddSkinLines(&fin, 3, 0.74f, 22, seam, screw, 0.018f);
    surfaceCross = 0.060f;
    AddSurface(model, &fin, 0.04f, 0.97f, 0.74f, PART_RUDDER, 22.0f, ivory, 0.3f);
    surfaceCross = 0.0f;
    for (int face = -1; face <= 1; face += 2) {
        float f = (float)face;
        SetPaint(&body, (Color){ 60, 66, 74, 255 }, 0.3f);
        AddWingText(&body, &fin, f, "11-08", 0.62f, f > 0.0f ? 0.60f : 0.22f, (Vector3){ 0, 0, -f }, (Vector3){ 0, 1, 0 }, 0.26f);
    }
    SetPaint(&body, stormDark, 0.35f);          // Cooling intake at the root of the fin, and receivers at its top.
    AddEllipsoid(&body, (Vector3){ 0, 0.76f, 2.15f }, (Vector3){ 0.12f, 0.12f, 0.62f }, 8, 12);
    SetPaint(&body, ink, 0.2f);
    AddDisc(&body, (Vector3){ 0, 0.77f, 1.60f }, (Vector3){ 0, 0, -1 }, 0.065f, 10);
    SetPaint(&body, stormDark, 0.35f);
    AddTube(&body, (Vector3){ 0, 3.58f, 5.30f }, (Vector3){ 0, 3.58f, 6.95f }, 0.06f, 0.05f, 8, true);
    AddWicks(&fin, 0.20f, 0.85f, 3, 0.18f);
    // The cockpit: one seat and a wide head-up display.
    AddTub(whole, 0.29f, -5.75f, -3.70f, -0.02f);
    AddDashboard((Vector3){ 0, 0.52f, -5.38f }, 0.26f, 0.32f, 3);
    SetPaint(&body, (Color){ 120, 190, 150, 70 }, 1.0f);
    AddQuad(&body, (Vector3){ -0.13f, 0.72f, -5.46f }, (Vector3){ 0.13f, 0.72f, -5.46f }, (Vector3){ 0.13f, 0.93f, -5.60f }, (Vector3){ -0.13f, 0.93f, -5.60f }, (Vector3){ 0, 0.4f, 1 });
    AddSeat((Vector3){ 0, 0.98f, -4.48f }, (Color){ 58, 62, 54, 255 }, true);
    AddPerson((Vector3){ 0, 0.98f, -4.48f }, JET_HELMET, (Color){ 84, 92, 66, 255 }, (Color){ 176, 180, 184, 255 });
    AddAntenna((Vector3){ 0, 0.78f, 0.55f }, 0.22f, 0.24f, stormLight);
    AddAntenna((Vector3){ 0, -1.12f, -1.70f }, -0.20f, 0.22f, stormDark);
    AddBeacon((Vector3){ 0, 0.74f, 1.10f }, 0.035f);
    AddWell(model, chin, -2.10f, -1.05f, 256.0f, 284.0f);
    AddRetractableLeg(model, (Leg){ { 0, -0.95f, -1.35f }, { 0, -1.82f, -1.55f }, 0.23f, 0.15f, 1, { 1, 0, 0 }, 95.0f, stormLight, rubber });
    AddLights(model, (Vector3){ 5.54f, -0.14f, 3.6f }, (Vector3){ 0.0f, 3.58f, 7.00f }, 0.045f);
    SetWheels(model, (Vector3){ 0, -2.05f, -1.55f }, (Vector3){ 1.62f, -2.05f, 1.45f });
}

// --- F-14 Tomcat -----------------------------------------------------------

static const Color gullGray = { 150, 155, 159, 255 }, gullDark = { 118, 123, 128, 255 };

static Paint PaintTomcat(Vector3 p, float angle) {
    if (p.z < -8.35f) return Matte((Color){ 214, 208, 190, 255 });      // The radome is not painted gray.
    if (IsOpening(p, angle, 0.34f, -6.95f, -3.75f)) return Hole();
    if (p.z > -8.2f && p.z < -6.95f && sinf(angle) > 0.88f) return Matte(ink);
    float band = p.z + 7.35f + fabsf(p.y - 0.1f) * 0.9f;                // The yellow arrows of the Jolly Rogers.
    if (sinf(angle) < 0.80f && p.y > -0.32f && band > 0.0f && band < 0.62f && p.z < -6.2f) return Glossy(band > 0.16f && band < 0.46f ? (Color){ 226, 176, 40, 255 } : ink);
    return Matte(sinf(angle) < -0.25f ? ivory : gullGray);
}

static Paint PaintTomcatNacelle(Vector3 p, float angle) {
    if (p.z > 7.2f) return Matte(darkSteel);
    if (p.z < -2.75f) return Matte(gullDark);
    return Matte(sinf(angle) < -0.15f ? ivory : gullGray);
}

static Paint PaintTomcatCanopy(Vector3 p, float angle) {
    if (sinf(angle) < -0.75f) return Hole();
    bool frame = sinf(angle) < 0.10f || (p.z > -6.78f && p.z < -6.66f) || (p.z > -5.18f && p.z < -5.06f) || p.z > -3.55f;
    return frame ? Matte(gullDark) : ClearGlass();
}

// White bones on the black fins.
static void AddSkull(const Wing *fin, float face) {
    static const Color bone = { 236, 234, 226, 255 };
    SetPaint(&body, bone, 0.3f);
    AddWingSeam(&body, fin, face, 0.36f, 0.24f, 0.58f, 0.62f, 0.10f);
    AddWingSeam(&body, fin, face, 0.58f, 0.22f, 0.36f, 0.60f, 0.10f);
    Vector3 normal, at = GetWingSkin(fin, face, 0.55f, 0.42f, &normal);
    at = Vector3Add(at, Vector3Scale(normal, 0.022f));
    AddDisc(&body, at, normal, 0.36f, 20);
    AddQuad(&body, Vector3Add(at, (Vector3){ 0, -0.24f, -0.20f }), Vector3Add(at, (Vector3){ 0, -0.24f, 0.20f }), Vector3Add(at, (Vector3){ 0, -0.50f, 0.17f }), Vector3Add(at, (Vector3){ 0, -0.50f, -0.17f }), normal);
    for (int k = 0; k < 4; k++) {
        SetPaint(&body, bone, 0.3f);
        float end = k < 2 ? 0.36f : 0.58f, chord = k == 0 ? 0.24f : k == 1 ? 0.60f : k == 2 ? 0.62f : 0.22f;
        Vector3 skin, tip = GetWingSkin(fin, face, end, chord, &skin);
        AddDisc(&body, Vector3Add(tip, Vector3Scale(skin, 0.02f)), skin, 0.10f, 10);
    }
    SetPaint(&body, ink, 0.2f);
    Vector3 lift = Vector3Scale(normal, 0.012f);
    for (int k = -1; k <= 1; k += 2) AddDisc(&body, Vector3Add(Vector3Add(at, lift), (Vector3){ 0, 0.02f, 0.14f * (float)k }), normal, 0.10f, 12);
    AddDisc(&body, Vector3Add(Vector3Add(at, lift), (Vector3){ 0, -0.16f, 0 }), normal, 0.045f, 6);
    for (int k = -1; k <= 1; k++) AddQuad(&body, Vector3Add(Vector3Add(at, lift), (Vector3){ 0, -0.32f, 0.09f * (float)k - 0.012f }), Vector3Add(Vector3Add(at, lift), (Vector3){ 0, -0.32f, 0.09f * (float)k + 0.012f }),
        Vector3Add(Vector3Add(at, lift), (Vector3){ 0, -0.48f, 0.09f * (float)k + 0.012f }), Vector3Add(Vector3Add(at, lift), (Vector3){ 0, -0.48f, 0.09f * (float)k - 0.012f }), normal);
}

void BuildTomcat(AircraftModel *model) {
    static const Section hull[] = {
        { -9.75f, -0.06f, 0.02f, 0.02f, 0.02f, 2.0f }, { -9.20f, -0.02f, 0.19f, 0.18f, 0.18f, 2.0f }, { -8.35f, 0.04f, 0.38f, 0.36f, 0.36f, 2.0f },
        { -7.40f, 0.10f, 0.52f, 0.50f, 0.50f, 2.0f }, { -6.30f, 0.14f, 0.61f, 0.62f, 0.60f, 2.1f }, { -5.00f, 0.15f, 0.66f, 0.66f, 0.64f, 2.2f },
        { -3.60f, 0.15f, 0.70f, 0.70f, 0.62f, 2.3f }, { -1.80f, 0.15f, 0.78f, 0.70f, 0.52f, 2.4f }, { 0.60f, 0.14f, 0.92f, 0.56f, 0.36f, 2.4f },
        { 3.40f, 0.12f, 1.02f, 0.40f, 0.26f, 2.4f }, { 6.40f, 0.10f, 0.92f, 0.24f, 0.18f, 2.4f }, { 8.60f, 0.08f, 0.62f, 0.09f, 0.08f, 2.4f },
    };
    static const Section right[] = {
        { -3.10f, 0.0f, 0.42f, 0.56f, 0.58f, 8.0f }, { -2.90f, 0.0f, 0.47f, 0.60f, 0.63f, 8.0f }, { -1.00f, 0.0f, 0.52f, 0.58f, 0.66f, 6.0f },
        { 1.60f, 0.0f, 0.58f, 0.56f, 0.66f, 3.6f }, { 4.60f, 0.02f, 0.66f, 0.62f, 0.66f, 2.4f }, { 7.20f, 0.04f, 0.64f, 0.62f, 0.62f, 2.0f }, { 7.95f, 0.04f, 0.61f, 0.60f, 0.60f, 2.0f },
    };
    static const Section throat[] = { { -3.095f, 0.0f, 0.415f, 0.555f, 0.575f, 8.0f }, { -3.02f, 0.0f, 0.38f, 0.52f, 0.54f, 8.0f }, { -1.9f, -0.04f, 0.34f, 0.40f, 0.46f, 4.0f } };
    static const Section deck[] = {
        { -2.60f, 0.10f, 1.10f, 0.05f, 0.06f, 5.0f }, { -1.40f, 0.10f, 1.60f, 0.16f, 0.16f, 5.0f }, { 3.00f, 0.08f, 1.66f, 0.17f, 0.18f, 5.0f },
        { 7.20f, 0.06f, 1.40f, 0.12f, 0.12f, 5.0f }, { 8.75f, 0.05f, 0.85f, 0.05f, 0.05f, 5.0f },
    };
    static const Section canopy[] = {
        { -7.45f, 0.58f, 0.06f, 0.04f, 0.06f, 2.0f }, { -6.95f, 0.62f, 0.30f, 0.30f, 0.06f, 2.0f }, { -6.40f, 0.68f, 0.42f, 0.56f, 0.06f, 2.0f },
        { -5.60f, 0.74f, 0.46f, 0.64f, 0.06f, 2.0f }, { -4.70f, 0.78f, 0.45f, 0.58f, 0.06f, 2.0f }, { -3.90f, 0.80f, 0.39f, 0.42f, 0.06f, 2.0f }, { -3.30f, 0.82f, 0.28f, 0.22f, 0.06f, 2.0f }, { -2.00f, 0.80f, 0.08f, 0.06f, 0.06f, 2.0f },
    };
    static const Color seam = { 104, 109, 114, 255 }, screw = { 108, 113, 118, 255 }, stencil = { 62, 66, 72, 255 };
    static const float rings[] = { -8.35f, -7.10f, -3.10f, -1.20f, 1.10f, 3.10f, 5.20f }, hoops[] = { -2.2f, -0.6f, 1.6f, 3.8f, 5.8f, 7.2f };
    const Hull whole = { hull, COUNT_OF(hull) }, pod = { right, COUNT_OF(right) };
    body.slices = 60;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintTomcat);
    body.slices = 44;
    AddLoft(&body, canopy, COUNT_OF(canopy), 28, PaintTomcatCanopy);
    SetPaint(&body, gullGray, 0.3f);
    AddLoft(&body, deck, COUNT_OF(deck), 28, NULL);
    SetPaint(&body, seam, 0.2f);
    AddHullRings(whole, rings, COUNT_OF(rings), -20.0f, 200.0f, 0.022f);
    SetPaint(&body, screw, 0.3f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -10.0f, 190.0f, 24, 0.055f, 0.021f);
    SetPaint(&body, steel, 0.6f);
    AddTube(&body, (Vector3){ 0, -0.06f, -9.70f }, (Vector3){ 0, -0.06f, -10.20f }, 0.020f, 0.008f, 8, true);
    // The camera below the chin that shows a target far away, and the gun on the left.
    SetPaint(&body, gullDark, 0.4f);
    AddEllipsoid(&body, (Vector3){ 0, -0.46f, -7.70f }, (Vector3){ 0.17f, 0.15f, 0.52f }, 8, 14);
    SetPaint(&body, glass, 1.0f);
    AddDisc(&body, (Vector3){ 0, -0.47f, -8.16f }, (Vector3){ 0, 0, -1 }, 0.09f, 12);
    AddGrille(whole, -1.0f, -7.30f, -6.60f, -34.0f, -22.0f, 6, ink, gullDark);
    // The dish of the hook and the slab between the engines, which throws flares.
    SetPaint(&body, darkSteel, 0.4f);
    AddTube(&body, (Vector3){ 0, -0.12f, 6.60f }, (Vector3){ 0, -0.16f, 9.35f }, 0.050f, 0.040f, 8, true);
    SetPaint(&body, ivory, 0.3f);
    for (int i = 0; i < 4; i++) AddTube(&body, (Vector3){ 0, -0.13f - 0.004f * (float)i, 7.2f + 0.5f * (float)i }, (Vector3){ 0, -0.134f - 0.004f * (float)i, 7.42f + 0.5f * (float)i }, 0.053f, 0.053f, 8, false);
    SetPaint(&body, darkSteel, 0.4f);
    AddBox(&body, (Vector3){ 0, -0.18f, 9.36f }, (Vector3){ 0.14f, 0.10f, 0.16f });

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f, x = s * 1.42f;
        body.transform = MatrixTranslate(x, -0.28f, 0.0f);
        body.slices = 26;
        body.openEnds = true;
        AddLoft(&body, right, COUNT_OF(right), 30, PaintTomcatNacelle);
        body.openEnds = false;
        AddThroat(throat, COUNT_OF(throat), 28, ivory, (Color){ 60, 62, 66, 255 });
        SetPaint(&body, seam, 0.2f);
        AddHullRings(pod, hoops, COUNT_OF(hoops), 180.0f, 360.0f, 0.020f);
        AddHatch(pod, s, 2.10f, 3.50f, -40.0f, 8.0f, 0.016f, 7);
        AddHatch(pod, s, 4.10f, 5.50f, -44.0f, 10.0f, 0.016f, 7);
        AddHatch(pod, s, -1.80f, -0.80f, -30.0f, 14.0f, 0.016f, 6);
        SetPaint(&body, stencil, 0.3f);
        AddCenteredText(pod, s, "NAVY", 0.55f, 0.06f, 0.30f);
        body.transform = MatrixIdentity();
        SetPaint(&body, ivory, 0.3f);           // The ramps of the intake move with the speed.
        AddBox(&body, (Vector3){ x, 0.29f, -3.35f }, (Vector3){ 0.92f, 0.030f, 0.70f });
        SetPaint(&body, seam, 0.2f);
        AddBox(&body, (Vector3){ x, 0.308f, -3.30f }, (Vector3){ 0.88f, 0.008f, 0.03f });
        AddNozzle((Vector3){ x, -0.24f, 7.85f }, 0.61f, 0.47f, 1.35f, 20);

        Wing glove = { { s * 0.55f, 0.18f, -4.90f }, { s * 2.95f, 0.14f, -0.60f }, 8.60f, 3.40f, 0.040f, { 0, 1, 0 }, 0.0f, 0.0f };
        SetPaint(&body, gullGray, 0.3f);
        AddWing(&body, &glove, 1.0f);
        AddSkinLines(&glove, 3, 0.94f, 20, seam, screw, 0.020f);
        // The outer wing turns around one big bolt.
        Vector3 pivot = { s * 2.72f, 0.13f, 0.95f };
        Wing wing = { { s * 2.20f, 0.13f, -0.78f }, { s * 9.77f, 0.02f, 1.98f }, 3.70f, 1.20f, 0.075f, { 0, 1, 0 }, 0.02f, 0.76f };
        BeginMovingPart(pivot);
        SetPaint(&body, gullGray, 0.3f);
        AddWing(&body, &wing, 0.76f);
        AddSkinLines(&wing, 5, 0.76f, 34, seam, screw, 0.020f);
        SetPaint(&body, seam, 0.2f);
        AddWingSeam(&body, &wing, 1.0f, 0.12f, 0.10f, 0.97f, 0.12f, 0.030f);
        for (int i = 0; i < 4; i++) AddWingDoor(&wing, 1.0f, 0.16f + 0.17f * (float)i, 0.60f, 0.32f + 0.17f * (float)i, 0.74f, 0.018f);
        AddWingStar(&body, &wing, s > 0.0f ? -1.0f : 1.0f, 0.56f, 0.40f, 0.44f, navy, ivory);
        if (s > 0.0f) {
            SetPaint(&body, stencil, 0.3f);
            AddWingText(&body, &wing, 1.0f, "NAVY", 0.46f, 0.44f, (Vector3){ 0.94f, 0, 0.34f }, (Vector3){ 0.34f, 0, -0.94f }, 0.62f);
        }
        AddWicks(&wing, 0.70f, 0.96f, 3, 0.20f);
        model->lights[side == 0 ? 1 : 0] = (Vector3){ s * 9.70f, 0.02f, 2.3f };
        SetGlow(&body, s > 0.0f ? (Color){ 60, 255, 110, 255 } : (Color){ 255, 50, 40, 255 }, 1.0f);
        AddEllipsoid(&body, (Vector3){ s * 9.72f, 0.02f, 2.35f }, (Vector3){ 0.05f, 0.05f, 0.09f }, 6, 8);
        EndMovingPart(model, PART_SWEEP, pivot, (Vector3){ 0, 1, 0 }, s * -48.0f);
        int carrier = model->partCount;
        surfaceLines = (SurfaceLines){ 5, 0.020f, seam, 0.0f, 0.0f };
        AddSurface(model, &wing, 0.14f, 0.72f, 0.76f, PART_FLAP, 32.0f, gullGray, 0.3f);
        AddSurface(model, &wing, 0.73f, 0.96f, 0.76f, PART_FLAP, 32.0f, gullGray, 0.3f);
        for (int i = carrier; i < model->partCount; i++) {
            ModelPart *flap = &model->parts[i];
            flap->carrier = carrier;
            flap->pivot = Vector3Subtract(flap->pivot, pivot);
        }
        // The tail planes roll the aircraft and also lift the nose.
        Wing tail = { { s * 1.98f, -0.10f, 5.65f }, { s * 4.98f, -0.22f, 8.35f }, 3.10f, 1.05f, 0.045f, { 0, 1, 0 }, 0.0f, 0.0f };
        surfaceLines = (SurfaceLines){ 5, 0.020f, seam, 0.0f, 0.0f };
        AddSurface(model, &tail, 0.0f, 1.0f, 0.02f, PART_ELEVATOR, 16.0f, gullGray, 0.3f);
        surfaceLines = (SurfaceLines){ 0 };
        Wing fin = { { s * 1.72f, 0.30f, 4.35f }, { s * 2.02f, 3.05f, 7.05f }, 3.55f, 1.25f, 0.045f, { 0.994f, s * -0.108f, 0 }, 0.0f, 0.0f };
        SetPaint(&body, ink, 0.3f);
        AddWing(&body, &fin, 0.76f);
        AddSkinLines(&fin, 3, 0.76f, 18, (Color){ 52, 55, 62, 255 }, (Color){ 58, 61, 68, 255 }, 0.018f);
        AddSurface(model, &fin, 0.02f, 0.98f, 0.76f, PART_RUDDER, 24.0f, ink, 0.3f);
        for (int face = -1; face <= 1; face += 2) {
            AddSkull(&fin, (float)face);
            SetPaint(&body, ivory, 0.3f);
            AddWingText(&body, &fin, (float)face, "AJ", 0.80f, face > 0 ? 0.60f : 0.24f, (Vector3){ 0, 0, -(float)face }, (Vector3){ 0, 1, 0 }, 0.30f);
            SetPaint(&body, (Color){ 226, 176, 40, 255 }, 0.3f);
            AddWingPatch(&body, &fin, (float)face, 0.955f, 0.03f, 0.995f, 0.75f);
        }
        Wing ventral = { { s * 1.62f, -0.82f, 4.70f }, { s * 1.85f, -1.42f, 5.20f }, 1.80f, 0.95f, 0.05f, { s * 0.93f, 0.36f, 0 }, 0.0f, 0.0f };
        SetPaint(&body, ivory, 0.3f);
        AddWing(&body, &ventral, 1.0f);
        // Phoenix missiles below the body, and a Sparrow and a Sidewinder on each shoulder.
        for (int i = 0; i < 2; i++) AddMissile((Vector3){ s * 0.52f, -0.62f, -2.20f + 4.10f * (float)i }, 4.00f, 0.190f, 0.45f, false, ivory, gullDark);
        SetPaint(&body, gullGray, 0.3f);
        for (int i = 0; i < 2; i++) AddBox(&body, (Vector3){ s * 0.52f, -0.30f, -0.60f + 4.10f * (float)i }, (Vector3){ 0.26f, 0.30f, 2.7f });
        Wing pylon = { { s * 2.45f, 0.06f, -1.55f }, { s * 2.62f, -0.86f, -1.25f }, 2.5f, 2.2f, 0.06f, { 1, 0, 0 }, 0.0f, 0.0f };
        AddWing(&body, &pylon, 1.0f);
        AddMissile((Vector3){ s * 2.62f, -1.04f, -2.10f }, 3.66f, 0.102f, 0.42f, false, ivory, gullDark);
        AddMissile((Vector3){ s * 2.86f, -0.42f, -1.95f }, 2.86f, 0.064f, 0.24f, true, ivory, darkSteel);
        // Hatches, the number of the aircraft and the star.
        SetPaint(&body, seam, 0.2f);
        AddHatch(whole, s, -8.05f, -7.45f, -10.0f, 40.0f, 0.016f, 5);
        AddHatch(whole, s, -6.05f, -5.20f, -40.0f, -8.0f, 0.016f, 6);
        AddHatch(whole, s, -4.95f, -4.05f, -36.0f, -2.0f, 0.016f, 6);
        SetPaint(&body, stencil, 0.3f);
        AddCenteredText(whole, s, "200", -5.70f, 0.24f, 0.30f);
        AddHullStar(&body, hull, COUNT_OF(hull), s, -4.10f, 0.20f, 0.27f, navy, ivory);
        SetPaint(&body, (Color){ 214, 206, 150, 255 }, 0.3f);
        AddHullSeam(&body, hull, COUNT_OF(hull), -4.9f, GetSideAngle(s, 26.0f), -3.6f, GetSideAngle(s, 26.0f), 0.06f);
        AddRetractableLeg(model, (Leg){ { s * 2.12f, -0.38f, 1.70f }, { s * 2.52f, -1.88f, 1.55f }, 0.47f, 0.29f, 1, { 1, 0, 0 }, -92.0f, ivory, rubber });
        AddFlame(model, (Vector3){ x, -0.24f, 9.15f }, 0.42f, 5.4f);
    }
    // Two people, one behind the other: the second one works the radar.
    AddTub(whole, 0.34f, -6.95f, -3.75f, -0.05f);
    AddDashboard((Vector3){ 0, 0.62f, -6.62f }, 0.30f, 0.32f, 4);
    AddDashboard((Vector3){ 0, 0.66f, -5.08f }, 0.30f, 0.34f, 3);
    for (int i = 0; i < 2; i++) {
        Vector3 head = { 0, 1.10f, -5.82f + 1.46f * (float)i };
        AddSeat(head, (Color){ 58, 62, 54, 255 }, true);
        AddPerson(head, JET_HELMET, (Color){ 84, 92, 66, 255 }, (Color){ 226, 176, 40, 255 });
    }
    AddAntenna((Vector3){ 0, 0.82f, -1.10f }, 0.24f, 0.26f, gullGray);
    AddAntenna((Vector3){ 0, -0.42f, -4.60f }, -0.22f, 0.24f, ivory);
    AddBeacon((Vector3){ 0, 0.86f, -1.75f }, 0.035f);
    AddWell(model, whole, -5.60f, -4.40f, 254.0f, 286.0f);
    AddRetractableLeg(model, (Leg){ { 0, -0.40f, -4.75f }, { 0, -2.07f, -5.05f }, 0.28f, 0.16f, 2, { 1, 0, 0 }, 98.0f, ivory, rubber });
    Vector3 left = model->lights[0], other = model->lights[1];
    SetGlow(&body, (Color){ 255, 250, 235, 255 }, 1.0f);
    AddEllipsoid(&body, (Vector3){ -2.03f, 3.06f, 8.20f }, (Vector3){ 0.045f, 0.045f, 0.045f }, 6, 8);
    model->lights[0] = left;
    model->lights[1] = other;
    model->lights[2] = (Vector3){ -2.03f, 3.06f, 8.25f };
    SetWheels(model, (Vector3){ 0, -2.35f, -5.05f }, (Vector3){ 2.52f, -2.35f, 1.55f });
}

// --- Su-47 Berkut ----------------------------------------------------------

static const Color berkut = { 37, 38, 42, 255 }, berkutSeam = { 66, 68, 74, 255 }, berkutScrew = { 72, 75, 81, 255 }, sukhoiGold = { 226, 178, 62, 255 };

static Paint PaintBerkut(Vector3 p, float angle) {
    if (p.z < -11.60f) return Glossy(ivory);        // Black everywhere except the radome.
    if (IsOpening(p, angle, 0.33f, -10.25f, -8.05f)) return Hole();
    return (Paint){ p.z > 5.9f ? darkSteel : berkut, 0.42f, 0.0f };
}

static Paint PaintBerkutCanopy(Vector3 p, float angle) {
    if (sinf(angle) < -0.75f) return Hole();
    bool frame = sinf(angle) < 0.10f || (p.z > -9.72f && p.z < -9.60f) || p.z > -7.75f;
    return frame ? Matte(berkut) : ClearGlass();
}

static Paint PaintBerkutBoom(Vector3 p, float angle) {
    (void)angle;
    return p.z > 1.0f ? Glossy(ivory) : (Paint){ berkut, 0.42f, 0.0f };
}

void BuildBerkut(AircraftModel *model) {
    static const Section hull[] = {
        { -14.20f, -0.02f, 0.02f, 0.02f, 0.02f, 2.0f }, { -13.60f, 0.00f, 0.20f, 0.19f, 0.19f, 2.0f }, { -12.70f, 0.05f, 0.45f, 0.43f, 0.43f, 2.0f }, { -11.60f, 0.12f, 0.67f, 0.64f, 0.63f, 2.0f },
        { -10.60f, 0.18f, 0.75f, 0.74f, 0.70f, 2.0f }, { -9.20f, 0.23f, 0.80f, 0.82f, 0.77f, 2.1f }, { -7.60f, 0.22f, 0.94f, 0.84f, 0.84f, 2.2f }, { -5.80f, 0.15f, 1.22f, 0.76f, 0.90f, 2.5f },
        { -3.50f, 0.09f, 1.58f, 0.64f, 0.98f, 2.8f }, { -0.50f, 0.04f, 1.78f, 0.58f, 1.00f, 3.0f }, { 2.50f, 0.00f, 1.76f, 0.54f, 0.92f, 3.0f }, { 4.80f, -0.03f, 1.56f, 0.48f, 0.76f, 3.0f }, { 6.30f, -0.06f, 1.38f, 0.42f, 0.60f, 3.0f },
    };
    static const Section spine[] = {
        { -7.90f, 0.92f, 0.40f, 0.44f, 0.30f, 2.0f }, { -6.40f, 0.78f, 0.44f, 0.46f, 0.30f, 2.2f }, { -3.60f, 0.58f, 0.46f, 0.38f, 0.30f, 2.4f }, { 0.00f, 0.48f, 0.42f, 0.28f, 0.24f, 2.4f }, { 4.20f, 0.36f, 0.24f, 0.14f, 0.14f, 2.2f }, { 6.40f, 0.26f, 0.06f, 0.05f, 0.05f, 2.0f },
    };
    // The intakes hide below the front of the wing, and their round corner looks like a quarter of a circle.
    static const Section intake[] = {
        { -5.45f, 0.0f, 0.52f, 0.36f, 0.60f, 3.2f }, { -5.25f, 0.0f, 0.57f, 0.40f, 0.66f, 3.2f }, { -3.20f, 0.0f, 0.60f, 0.42f, 0.74f, 3.0f }, { -0.60f, 0.0f, 0.58f, 0.42f, 0.78f, 2.8f }, { 2.00f, 0.02f, 0.44f, 0.36f, 0.66f, 2.6f }, { 4.00f, 0.04f, 0.16f, 0.20f, 0.30f, 2.4f },
    };
    static const Section throat[] = { { -5.445f, 0.0f, 0.515f, 0.355f, 0.595f, 3.2f }, { -5.36f, 0.0f, 0.48f, 0.32f, 0.55f, 3.2f }, { -4.10f, 0.0f, 0.42f, 0.30f, 0.46f, 2.6f } };
    static const Section canopy[] = {
        { -10.85f, 0.76f, 0.06f, 0.05f, 0.06f, 2.0f }, { -10.30f, 0.80f, 0.28f, 0.30f, 0.06f, 2.0f }, { -9.65f, 0.84f, 0.42f, 0.62f, 0.06f, 2.0f }, { -8.90f, 0.88f, 0.46f, 0.72f, 0.06f, 2.0f },
        { -8.20f, 0.92f, 0.44f, 0.60f, 0.06f, 2.0f }, { -7.60f, 0.94f, 0.40f, 0.44f, 0.06f, 2.0f }, { -6.90f, 0.92f, 0.28f, 0.26f, 0.06f, 2.0f },
    };
    static const Section boom[] = {
        { -3.60f, 0.0f, 0.10f, 0.08f, 0.08f, 2.0f }, { -2.20f, 0.0f, 0.26f, 0.22f, 0.24f, 2.2f }, { 0.60f, 0.0f, 0.28f, 0.27f, 0.27f, 2.0f }, { 1.00f, 0.0f, 0.27f, 0.26f, 0.26f, 2.0f }, { 1.40f, 0.0f, 0.18f, 0.18f, 0.18f, 2.0f }, { 1.78f, 0.0f, 0.02f, 0.02f, 0.02f, 2.0f },
    };
    static const float rings[] = { -11.60f, -10.95f, -7.10f, -4.60f, -2.20f, 0.60f, 3.00f, 5.10f }, hoops[] = { -4.90f, -3.10f, -1.10f, 0.90f }, spars[] = { 0.20f, 0.55f }, spanJoints[] = { 0.33f, 0.66f };
    const Hull whole = { hull, COUNT_OF(hull) }, pod = { intake, COUNT_OF(intake) };
    body.slices = 64;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintBerkut);
    body.slices = 0;
    SetPaint(&body, berkut, 0.42f);
    AddLoft(&body, spine, COUNT_OF(spine), 24, NULL);
    body.slices = 44;
    AddLoft(&body, canopy, COUNT_OF(canopy), 28, PaintBerkutCanopy);
    body.slices = 0;
    SetPaint(&body, berkutSeam, 0.2f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.020f);
    SetPaint(&body, berkutScrew, 0.3f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -86.0f, 262.0f, 44, 0.055f, 0.019f);
    // The long tube in front measures clean air, and the glass ball sees heat.
    SetPaint(&body, steel, 0.7f);
    AddTube(&body, (Vector3){ 0, -0.02f, -14.10f }, (Vector3){ 0, 0.02f, -16.00f }, 0.040f, 0.012f, 10, true);
    for (int k = 0; k < 4; k++) {
        float a = (float)k * PI * 0.5f;
        AddTube(&body, (Vector3){ cosf(a) * 0.02f, sinf(a) * 0.02f, -15.35f }, (Vector3){ cosf(a) * 0.17f, sinf(a) * 0.17f, -15.25f }, 0.010f, 0.006f, 5, true);
    }
    SetPaint(&body, berkut, 0.4f);
    AddTube(&body, (Vector3){ 0.26f, 0.78f, -11.02f }, (Vector3){ 0.26f, 0.93f, -11.02f }, 0.150f, 0.135f, 16, true);
    SetPaint(&body, glass, 1.0f);
    AddEllipsoid(&body, (Vector3){ 0.26f, 0.94f, -11.05f }, (Vector3){ 0.125f, 0.115f, 0.125f }, 10, 14);
    // Doors of the bay in the belly, where the weapons of its heirs would hide.
    SetPaint(&body, berkutSeam, 0.2f);
    for (int k = -1; k <= 1; k++) AddHullSeam(&body, hull, COUNT_OF(hull), -4.20f, -PI * 0.5f + 0.22f * (float)k, 1.10f, -PI * 0.5f + 0.22f * (float)k, 0.024f);
    for (int k = 0; k < 2; k++) AddHullSeam(&body, hull, COUNT_OF(hull), k == 0 ? -4.20f : 1.10f, -PI * 0.5f - 0.22f, k == 0 ? -4.20f : 1.10f, -PI * 0.5f + 0.22f, 0.024f);

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        body.transform = MatrixTranslate(s * 1.36f, -0.36f, 0.0f);
        body.openEnds = true;
        body.slices = 26;
        SetPaint(&body, berkut, 0.42f);
        AddLoft(&body, intake, COUNT_OF(intake), 30, NULL);
        body.openEnds = false;
        body.slices = 0;
        AddThroat(throat, COUNT_OF(throat), 28, (Color){ 92, 95, 100, 255 }, (Color){ 30, 31, 34, 255 });
        SetPaint(&body, berkutSeam, 0.2f);
        AddHullRings(pod, hoops, COUNT_OF(hoops), 180.0f, 360.0f, 0.020f);
        AddHatch(pod, s, -1.00f, -0.20f, -34.0f, 6.0f, 0.016f, 7);
        // Red cuts with a white edge, like the gills of a shark.
        SetPaint(&body, ivory, 0.4f);
        AddHullSeam(&body, intake, COUNT_OF(intake), -4.70f, GetSideAngle(s, 10.0f), -2.00f, GetSideAngle(s, 16.0f), 0.045f);
        SetPaint(&body, (Color){ 206, 40, 44, 255 }, 0.4f);
        for (int k = 0; k < 9; k++) {
            float at = -4.35f + 0.27f * (float)k, deep = 5.0f + 2.1f * (float)k;
            AddHullSeam(&body, intake, COUNT_OF(intake), at, GetSideAngle(s, 9.0f + 0.6f * (float)k), at + 0.10f + 0.020f * (float)k, GetSideAngle(s, 9.0f - deep), 0.115f);
        }
        body.transform = MatrixIdentity();

        // The front of the wing begins next to the pilot, and between it and the tail there is one single surface.
        Wing front = { { s * 0.66f, 0.17f, -8.60f }, { s * 1.82f, 0.15f, -5.85f }, 9.0f, 8.0f, 0.026f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing middle = { { s * 1.80f, 0.15f, -5.90f }, { s * 1.86f, 0.15f, -2.45f }, 12.0f, 8.6f, 0.030f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing knee = { { s * 1.80f, 0.15f, -2.60f }, { s * 2.74f, 0.15f, -0.52f }, 8.7f, 4.10f, 0.034f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing wing = { { s * 2.70f, 0.15f, -0.58f }, { s * 7.80f, 0.12f, -2.32f }, 4.00f, 2.06f, 0.050f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing round = { { s * 7.79f, 0.12f, -2.32f }, { s * 8.32f, 0.12f, -2.05f }, 2.06f, 0.80f, 0.050f, { 0, 1, 0 }, 0.0f, 0.0f };
        SetPaint(&body, berkut, 0.42f);
        AddWing(&body, &front, 1.0f);
        AddWing(&body, &middle, 1.0f);
        AddWing(&body, &knee, 1.0f);
        AddWing(&body, &wing, 0.78f);
        AddWing(&body, &round, 1.0f);
        AddSkinLines(&front, 2, 0.96f, 14, berkutSeam, berkutScrew, 0.020f);
        AddSkinLines(&wing, 4, 0.78f, 34, berkutSeam, berkutScrew, 0.018f);
        AddSparRivets(&wing, spars, COUNT_OF(spars), 0.03f, 0.95f, 40, 0.014f);
        AddWingJoints(&wing, spanJoints, COUNT_OF(spanJoints), 0.78f, 0.018f);
        SetPaint(&body, berkutSeam, 0.2f);
        for (int face = -1; face <= 1; face += 2) AddWingSeam(&body, &wing, (float)face, 0.01f, 0.15f, 0.99f, 0.17f, 0.028f);
        AddWingDoor(&wing, -1.0f, 0.10f, 0.30f, 0.24f, 0.48f, 0.016f);
        AddWingDoor(&wing, 1.0f, 0.40f, 0.30f, 0.52f, 0.46f, 0.016f);
        for (int face = -1; face <= 1; face += 2) AddRedStar(&body, &wing, (float)face, 0.60f, 0.42f, 0.52f, (Vector3){ 1, 0, 0 }, (Vector3){ 0, 0, -1 });
        surfaceLines = (SurfaceLines){ 4, 0.018f, berkutSeam, 0.0f, 0.0f };
        AddSurface(model, &wing, 0.02f, 0.56f, 0.78f, PART_FLAP, 30.0f, berkut, 0.42f);
        AddSurface(model, &wing, 0.57f, 0.97f, 0.78f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 22.0f, berkut, 0.42f);
        AddWicks(&wing, 0.60f, 0.96f, 4, 0.18f);
        // The canards help to lift the nose, and the pilot could also use them to brake.
        Wing canard = { { s * 1.80f, 0.16f, -5.85f }, { s * 3.46f, 0.12f, -3.85f }, 3.15f, 0.72f, 0.045f, { 0, 1, 0 }, 0.0f, 0.0f };
        AddSurface(model, &canard, 0.0f, 1.0f, 0.02f, PART_ELEVATOR, -15.0f, berkut, 0.42f);
        Wing root = { { s * 1.70f, 0.12f, 2.90f }, { s * 2.84f, 0.12f, 3.38f }, 5.10f, 4.60f, 0.030f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing tail = { { s * 2.82f, 0.12f, 3.40f }, { s * 3.70f, 0.09f, 7.18f }, 4.62f, 0.80f, 0.034f, { 0, 1, 0 }, 0.0f, 0.0f };
        SetPaint(&body, berkut, 0.42f);
        AddWing(&body, &root, 1.0f);
        AddSurface(model, &tail, 0.0f, 1.0f, 0.02f, PART_ELEVATOR, 12.0f, berkut, 0.42f);
        surfaceLines = (SurfaceLines){ 0 };
        // The fins come from the Su-27, but these lean out.
        Wing fin = { { s * 2.42f, 0.16f, 2.30f }, { s * 2.88f, 3.80f, 5.35f }, 3.95f, 1.05f, 0.045f, { 0.992f, s * -0.125f, 0 }, 0.0f, 0.0f };
        SetPaint(&body, berkut, 0.42f);
        AddWing(&body, &fin, 0.72f);
        AddSkinLines(&fin, 3, 0.72f, 24, berkutSeam, berkutScrew, 0.018f);
        SetPaint(&body, ivory, 0.4f);
        for (int face = -1; face <= 1; face += 2) AddWingPatch(&body, &fin, (float)face, 0.92f, 0.0f, 0.998f, 0.72f);
        surfaceLines = (SurfaceLines){ 3, 0.018f, berkutSeam, 0.0f, 0.0f };
        AddSurface(model, &fin, 0.06f, 0.70f, 0.72f, PART_RUDDER, 24.0f, berkut, 0.42f);
        surfaceLines = (SurfaceLines){ 0 };
        SetPaint(&body, berkut, 0.42f);
        AddFixedEdge(&fin, 0.71f, 1.0f, 0.71f);
        for (int face = -1; face <= 1; face += 2) {
            float f = (float)face;
            AddRedStar(&body, &fin, f, 0.62f, 0.40f, 0.42f, (Vector3){ 0, 0, -f }, (Vector3){ 0, 1, 0 });
            SetPaint(&body, (Color){ 214, 218, 224, 255 }, 0.4f);
            AddWingText(&body, &fin, f, "01", 0.10f, f > 0.0f ? 0.66f : 0.52f, (Vector3){ 0, 0, -f }, (Vector3){ 0, 1, 0 }, 0.30f);
        }
        AddWicks(&fin, 0.20f, 0.66f, 3, 0.18f);
        // Two tails of different length: a radar that looks back goes in one, and the parachute in the other.
        float reach = s > 0.0f ? 7.00f : 6.10f;
        body.transform = MatrixTranslate(s * 1.84f, -0.02f, reach);
        body.slices = 22;
        AddLoft(&body, boom, COUNT_OF(boom), 20, PaintBerkutBoom);
        body.slices = 0;
        body.transform = MatrixIdentity();
        AddNozzle((Vector3){ s * 0.72f, -0.10f, 6.15f }, 0.62f, 0.50f, 1.15f, 20);
        AddFlame(model, (Vector3){ s * 0.72f, -0.10f, 7.28f }, 0.44f, 5.2f);
        // The name of the design bureau in its own letters, the number and the golden eagle.
        SetPaint(&body, (Color){ 214, 218, 224, 255 }, 0.4f);
        AddCenteredText(whole, s, "01", -10.05f, -0.06f, 0.42f);
        SetPaint(&body, sukhoiGold, 0.4f);
        AddCenteredText(whole, s, "OK\001 C\003XO\002O", -8.30f, -0.20f, 0.27f);
        Vector3 normal, at = GetHullSkin(hull, COUNT_OF(hull), -11.25f, GetSideAngle(s, 14.0f), &normal);
        SetPaint(&body, ivory, 0.4f);
        AddDisc(&body, Vector3Add(at, Vector3Scale(normal, 0.008f)), normal, 0.10f, 4);
        SetPaint(&body, berkutSeam, 0.2f);
        AddHatch(whole, s, -9.60f, -8.80f, -52.0f, -26.0f, 0.016f, 6);
        AddHatch(whole, s, -7.90f, -7.20f, -48.0f, -24.0f, 0.016f, 6);
        AddHatch(whole, s, -10.80f, -10.35f, 24.0f, 50.0f, 0.016f, 5);
        AddGrille(whole, s, -5.10f, -4.20f, 58.0f, 68.0f, 7, ink, berkutSeam);        // Extra air for the engines on takeoff.
        AddHatch(whole, s, 1.10f, 2.10f, 50.0f, 66.0f, 0.016f, 7);
        AddHatch(whole, s, 3.20f, 4.30f, 48.0f, 66.0f, 0.016f, 7);
        AddLandingLight((Vector3){ s * 1.62f, -1.00f, -5.20f }, 0.07f);
        AddWell(model, whole, -0.95f, 0.95f, s > 0.0f ? 296.0f : 204.0f, s > 0.0f ? 336.0f : 244.0f);
        AddRetractableLeg(model, (Leg){ { s * 1.86f, -0.66f, 0.30f }, { s * 2.16f, -2.05f, 0.55f }, 0.50f, 0.32f, 1, { 1, 0, 0 }, 90.0f, stormLight, (Color){ 40, 48, 40, 255 } });
    }
    AddTub(whole, 0.33f, -10.25f, -8.05f, 0.02f);
    AddDashboard((Vector3){ 0, 0.82f, -9.86f }, 0.30f, 0.34f, 4);
    SetPaint(&body, (Color){ 120, 190, 150, 70 }, 1.0f);
    AddQuad(&body, (Vector3){ -0.12f, 1.02f, -9.90f }, (Vector3){ 0.12f, 1.02f, -9.90f }, (Vector3){ 0.12f, 1.22f, -10.02f }, (Vector3){ -0.12f, 1.22f, -10.02f }, (Vector3){ 0, 0.4f, 1 });
    AddSeat((Vector3){ 0, 1.30f, -8.86f }, (Color){ 58, 62, 54, 255 }, true);
    AddPerson((Vector3){ 0, 1.30f, -8.86f }, JET_HELMET, (Color){ 84, 92, 66, 255 }, ivory);
    AddAntenna((Vector3){ 0, 1.22f, -6.10f }, 0.24f, 0.26f, berkutSeam);
    AddAntenna((Vector3){ 0, -0.54f, -9.40f }, -0.20f, 0.22f, berkutSeam);
    AddBeacon((Vector3){ 0, 0.96f, -3.40f }, 0.040f);
    AddWell(model, whole, -9.05f, -7.65f, 256.0f, 284.0f);
    AddRetractableLeg(model, (Leg){ { 0, -0.42f, -7.95f }, { 0, -2.22f, -7.75f }, 0.33f, 0.20f, 2, { 1, 0, 0 }, 96.0f, stormLight, (Color){ 40, 48, 40, 255 } });
    AddLights(model, (Vector3){ 8.34f, 0.12f, -1.75f }, (Vector3){ 1.84f, 0.27f, 7.60f }, 0.045f);
    SetWheels(model, (Vector3){ 0, -2.55f, -7.75f }, (Vector3){ 2.16f, -2.55f, 0.55f });
}

// --- B-2 Spirit ------------------------------------------------------------

static const Color spiritGray = { 43, 46, 52, 255 }, spiritDark = { 33, 35, 40, 255 }, spiritLight = { 54, 58, 65, 255 };

static Paint PaintSpirit(Vector3 p, float angle) {
    float turn = atan2f(fabsf(p.x), -(p.z + 5.2f));
    float base = 1.28f + (p.z + 8.0f) * 0.12f;
    if (sinf(angle) > 0.0f && p.z < -5.15f && p.z > -7.75f && p.y > base && p.y < base + 0.62f && turn < 1.50f) {
        bool post = turn < 0.05f || fabsf(turn - 0.78f) < 0.06f;
        return post ? Matte(spiritDark) : (Paint){ { 92, 78, 44, 255 }, 1.0f, 0.0f };      // The gold film stops the radar waves.
    }
    return Matte(spiritGray);
}

static Paint PaintSpiritHump(Vector3 p, float angle) {
    (void)angle;
    return Matte(p.z > 5.4f ? (Color){ 56, 53, 52, 255 } : spiritGray);
}

void BuildB2(AircraftModel *model) {
    static const Section hull[] = {
        { -10.1f, 0.05f, 0.30f, 0.10f, 0.14f, 2.0f }, { -9.2f, 0.18f, 1.20f, 0.60f, 0.62f, 2.0f }, { -8.0f, 0.24f, 1.80f, 1.12f, 1.00f, 2.1f }, { -6.6f, 0.28f, 2.20f, 1.58f, 1.24f, 2.1f },
        { -5.0f, 0.30f, 2.50f, 1.78f, 1.38f, 2.1f }, { -2.0f, 0.30f, 2.80f, 1.80f, 1.46f, 2.1f }, { 2.0f, 0.26f, 2.70f, 1.50f, 1.36f, 2.1f },
        { 5.5f, 0.18f, 2.20f, 0.90f, 0.96f, 2.0f }, { 8.2f, 0.10f, 1.30f, 0.30f, 0.40f, 2.0f }, { 9.6f, 0.05f, 0.40f, 0.08f, 0.10f, 2.0f },
    };
    static const Section hump[] = {
        { -4.35f, 0.62f, 1.62f, 0.62f, 0.50f, 3.4f }, { -3.6f, 0.62f, 1.84f, 0.80f, 0.60f, 3.0f }, { -1.0f, 0.55f, 1.96f, 0.86f, 0.70f, 2.6f }, { 2.0f, 0.45f, 1.90f, 0.70f, 0.70f, 2.6f },
        { 5.0f, 0.32f, 1.72f, 0.36f, 0.50f, 3.0f }, { 6.9f, 0.20f, 1.50f, 0.14f, 0.30f, 3.4f },
    };
    static const Section throat[] = { { -4.34f, 0.62f, 1.60f, 0.60f, 0.48f, 3.4f }, { -4.0f, 0.60f, 1.36f, 0.44f, 0.30f, 3.0f }, { -2.4f, 0.5f, 1.0f, 0.26f, 0.2f, 2.4f } };
    static const Color seam = { 28, 30, 35, 255 }, screw = { 34, 36, 41, 255 };
    // The outline: every edge follows one of two directions, so the radar only sees it from two sides.
    enum { STATIONS = 6 };
    static const float spans[STATIONS] = { 0.0f, 6.3f, 9.9f, 17.0f, 24.6f, 26.2f }, back[STATIONS] = { 10.4f, 6.3f, 8.65f, 4.05f, 8.95f, 7.0f };
    const Hull whole = { hull, COUNT_OF(hull) };
    body.slices = 64;
    AddLoft(&body, hull, COUNT_OF(hull), 44, PaintSpirit);
    static const float rings[] = { -8.9f, -4.6f, -0.6f, 3.4f, 6.4f };
    SetPaint(&body, seam, 0.2f);
    AddHullRings(whole, rings, COUNT_OF(rings), 10.0f, 170.0f, 0.035f);
    AddHullRings(whole, rings, COUNT_OF(rings), 200.0f, 340.0f, 0.035f);
    // The door for the crew, two bays for the bombs and the mouth for the refueling arm.
    AddHullSeam(&body, hull, COUNT_OF(hull), -4.0f, -PI * 0.5f, 3.2f, -PI * 0.5f, 0.045f);
    AddDoor(whole, 1.0f, -4.0f, 3.2f, -84.0f, -44.0f, 0.045f);
    AddDoor(whole, -1.0f, -4.0f, 3.2f, -84.0f, -44.0f, 0.045f);
    AddDoor(whole, 1.0f, -2.9f, -2.1f, 82.0f, 90.0f, 0.030f);
    AddDoor(whole, -1.0f, -2.9f, -2.1f, 82.0f, 90.0f, 0.030f);
    SetPaint(&body, (Color){ 150, 154, 160, 255 }, 0.3f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -3.6f, 1.36f, -2.95f, 1.52f, 0.035f);
    AddHullSeam(&body, hull, COUNT_OF(hull), -3.6f, PI - 1.36f, -2.95f, PI - 1.52f, 0.035f);

    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        for (int k = 0; k < STATIONS - 1; k++) {
            float lead0 = -10.4f + spans[k] * 0.649f, lead1 = -10.4f + spans[k + 1] * 0.649f;
            float y0 = spans[k] * 0.012f, y1 = spans[k + 1] * 0.012f;
            Wing wing = { { s * spans[k], y0, lead0 }, { s * spans[k + 1], y1, lead1 }, back[k] - lead0, back[k + 1] - lead1, 0.105f, { 0, 1, 0 }, 0.0f, 0.0f };
            float cut = k == 0 ? 0.90f : k == 1 ? 0.84f : k == 4 ? 1.0f : 0.74f;
            SetPaint(&body, spiritGray, 0.25f);
            AddWing(&body, &wing, cut);
            if (k < 4) AddSkinLines(&wing, k == 3 ? 4 : 2, cut < 1.0f ? cut : 0.96f, 24, seam, screw, 0.030f);
            // Tape along the leading edge.
            for (int face = -1; face <= 1; face += 2) {
                SetPaint(&body, spiritLight, 0.25f);
                float edge = 0.55f / (wing.rootChord), other = 0.55f / wing.tipChord;
                AddWingSeam(&body, &wing, (float)face, 0.0f, edge * 1.6f, 1.0f, fminf(other * 1.6f, 0.9f), 0.05f);
            }
            surfaceLines = (SurfaceLines){ 2, 0.030f, seam, 0.0f, 0.0f };
            if (k == 0) AddSurface(model, &wing, 0.02f, 0.55f, cut, PART_ELEVATOR, 14.0f, spiritGray, 0.25f);
            if (k == 1) AddSurface(model, &wing, 0.05f, 0.95f, cut, PART_ELEVATOR, 18.0f, spiritGray, 0.25f);
            if (k == 2) AddSurface(model, &wing, 0.05f, 0.97f, cut, PART_ELEVATOR, 18.0f, spiritGray, 0.25f);
            if (k == 3) {
                AddSurface(model, &wing, 0.02f, 0.44f, cut, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 20.0f, spiritGray, 0.25f);
                AddSurface(model, &wing, 0.46f, 0.98f, cut, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 20.0f, spiritGray, 0.25f);
            }
            surfaceLines = (SurfaceLines){ 0 };
        }
        // The engines breathe above the wing, through a mouth with teeth, and their gas leaves over a wide plate.
        float x = s * 5.05f;
        body.transform = MatrixTranslate(x, 0, 0);
        body.slices = 30;
        body.openEnds = true;
        AddLoft(&body, hump, COUNT_OF(hump), 30, PaintSpiritHump);
        body.openEnds = false;
        AddThroat(throat, COUNT_OF(throat), 28, spiritDark, (Color){ 30, 32, 36, 255 });
        SetPaint(&body, spiritGray, 0.25f);
        for (int i = 0; i < 4; i++) {
            float at = -1.44f + 0.96f * (float)i;
            Vector3 up = { 0, 1, 0 };
            AddTriangle(&body, (Vector3){ at - 0.48f, 1.16f, -4.32f }, (Vector3){ at + 0.48f, 1.16f, -4.32f }, (Vector3){ at, 1.10f, -4.95f }, up, up, up);
            AddTriangle(&body, (Vector3){ at - 0.48f, 1.13f, -4.32f }, (Vector3){ at + 0.48f, 1.13f, -4.32f }, (Vector3){ at, 1.08f, -4.95f }, (Vector3){ 0, -1, 0 }, (Vector3){ 0, -1, 0 }, (Vector3){ 0, -1, 0 });
        }
        const Hull cover = { hump, COUNT_OF(hump) };
        static const float hoops[] = { -3.2f, -0.4f, 2.2f, 4.6f };
        SetPaint(&body, seam, 0.2f);
        AddHullRings(cover, hoops, COUNT_OF(hoops), 14.0f, 166.0f, 0.032f);
        AddHullSeam(&body, hump, COUNT_OF(hump), -3.2f, PI * 0.5f, 4.6f, PI * 0.5f, 0.032f);
        SetPaint(&body, (Color){ 66, 61, 58, 255 }, 0.5f);
        AddHullPatch(&body, hump, COUNT_OF(hump), 5.6f, 0.45f, 6.85f, PI - 0.45f);
        body.kind = SHAPE_NOZZLE;
        SetPaint(&body, ink, 0.2f);
        AddBox(&body, (Vector3){ 0, 0.62f, 5.32f }, (Vector3){ 2.7f, 0.10f, 0.5f });
        body.kind = SHAPE_OTHER;
        body.transform = MatrixIdentity();
        model->exhausts[model->exhaustCount++] = (Vector3){ s * 5.05f, 0.5f, 7.2f };
        // Wheels: four on each side, with a door as large as a garage.
        Wing inner = { { 0, 0, -10.4f }, { s * 6.3f, 0.0756f, -6.31f }, 20.8f, 12.61f, 0.105f, { 0, 1, 0 }, 0.0f, 0.0f };
        AddWingWell(model, &inner, 0.86f, 0.52f, 0.99f, 0.74f);
        AddBogie(model, (Bogie){ { s * 6.1f, -0.55f, 1.55f }, { s * 6.1f, -2.72f, 1.60f }, 0.58f, 0.40f, 2, 2, 1.30f, { 1, 0, 0 }, -88.0f, spiritDark });
        SetPaint(&body, (Color){ 82, 87, 95, 255 }, 0.3f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "SPIRIT OF AMERICA", s > 0.0f ? -2.2f : -5.2f, 0.72f, 0.20f);
        AddLandingLight((Vector3){ s * 0.42f, -0.62f, -8.42f }, 0.09f);
    }
    AddWell(model, whole, -7.1f, -5.0f, 254.0f, 286.0f);
    AddRetractableLeg(model, (Leg){ { 0, -0.95f, -5.75f }, { 0, -2.82f, -5.9f }, 0.48f, 0.30f, 2, { 1, 0, 0 }, 92.0f, spiritDark, rubber });
    SetPaint(&body, (Color){ 40, 42, 46, 255 }, 0.3f);
    for (int side = -1; side <= 1; side += 2) for (int i = 0; i < 4; i++) {        // Flush plates that measure the air.
        Vector3 normal, at = GetHullSkin(hull, COUNT_OF(hull), -8.9f + 0.30f * (float)i, GetSideAngle((float)side, 40.0f), &normal);
        AddDisc(&body, Vector3Add(at, Vector3Scale(normal, 0.006f)), normal, 0.07f, 10);
    }
    AddLights(model, (Vector3){ 26.0f, 0.31f, 6.75f }, (Vector3){ 0.0f, 0.0f, 10.42f }, 0.08f);
    SetWheels(model, (Vector3){ 0, -3.30f, -5.9f }, (Vector3){ 6.1f, -3.30f, 1.60f });
}

// --- Dassault Falcon 900 ---------------------------------------------------

// One of the five that carry the government of Spain, with the titles that the third one wore first.
static const Color falconSeam = { 178, 182, 188, 255 }, falconScrew = { 196, 199, 204, 255 }, falconBelly = { 202, 206, 212, 255 };

static Paint PaintFalcon(Vector3 p, float angle) {
    float turn = atan2f(fabsf(p.x), -(p.z + 5.6f)), base = 0.36f + (p.z + 8.2f) * 0.13f;
    if (p.z < -6.35f && p.y > base && p.y < base + 0.46f && turn < 1.05f) {
        bool post = turn < 0.022f || fabsf(turn - 0.34f) < 0.026f || fabsf(turn - 0.68f) < 0.026f;
        return post ? Matte(darkSteel) : Glass();
    }
    float line = p.y + 0.16f - fmaxf(p.z - 4.0f, 0.0f) * 0.09f - fmaxf(-p.z - 7.0f, 0.0f) * -0.10f;
    if (p.z > 8.9f) return (Paint){ steel, 0.8f, 0.0f };
    if (line > 0.0f && line < 0.085f) return Glossy(navy);
    if (line < 0.0f && sinf(angle) < 0.0f) return (Paint){ falconBelly, 0.6f, 0.0f };
    return Glossy(ivory);
}

static Paint PaintFalconEngine(Vector3 p, float angle) {
    (void)angle;
    return p.z < -1.40f ? (Paint){ steel, 0.9f, 0.0f } : Glossy(ivory);
}

// The origin is the middle of the nacelle.
static void AddFalconEngine(AircraftModel *model, float s) {
    static const Section cover[] = {
        { -1.55f, 0.0f, 0.43f, 0.43f, 0.43f, 2.0f }, { -1.49f, 0.0f, 0.48f, 0.48f, 0.48f, 2.0f }, { -1.00f, 0.0f, 0.55f, 0.55f, 0.57f, 2.1f }, { 0.20f, 0.0f, 0.56f, 0.56f, 0.59f, 2.1f },
        { 1.10f, 0.0f, 0.48f, 0.48f, 0.49f, 2.0f }, { 1.62f, 0.0f, 0.40f, 0.40f, 0.40f, 2.0f },
    };
    static const float hoops[] = { -0.92f, -0.10f, 0.78f };
    const Hull whole = { cover, COUNT_OF(cover) };
    Vector3 center = { s * 1.98f, 0.62f, 4.55f };
    body.transform = MatrixTranslate(center.x, center.y, center.z);
    body.openEnds = true;
    body.slices = 26;
    AddLoft(&body, cover, COUNT_OF(cover), 28, PaintFalconEngine);
    body.openEnds = false;
    SetPaint(&body, wingGray, 0.6f);
    AddDuct(&body, (Vector3){ 0, 0, -1.55f }, (Vector3){ 0, 0, -1.02f }, 0.43f, 0.38f, 24);
    SetPaint(&body, falconSeam, 0.3f);
    AddHullRings(whole, hoops, COUNT_OF(hoops), 0.0f, 360.0f, 0.016f);
    AddHullSeam(&body, cover, COUNT_OF(cover), -0.92f, -PI * 0.5f, 1.05f, -PI * 0.5f, 0.016f);
    AddDoor(whole, s, -0.74f, -0.32f, -12.0f, 22.0f, 0.014f);
    AddHatch(whole, s, 0.10f, 0.52f, -52.0f, -18.0f, 0.012f, 6);
    SetPaint(&body, falconScrew, 0.4f);
    AddRingRivets(whole, hoops, COUNT_OF(hoops), 0.0f, 358.0f, 26, 0.035f, 0.011f);
    AddGrille(whole, s, 0.86f, 1.04f, -30.0f, 6.0f, 5, ink, ivory);
    body.transform = MatrixMultiply(MatrixScale(0.41f, 0.41f, 0.41f), MatrixTranslate(center.x, center.y, center.z - 1.02f));
    AddFan((Vector3){ 0, 0, 0 }, 0.93f);
    body.transform = MatrixIdentity();
    AddNozzle((Vector3){ center.x, center.y, center.z + 1.58f }, 0.385f, 0.33f, 0.42f, 14);
    if (model->exhaustCount < MAX_EXHAUSTS) model->exhausts[model->exhaustCount++] = (Vector3){ center.x, center.y, center.z + 2.05f };
}

void BuildFalcon(AircraftModel *model) {
    static const Section hull[] = {
        { -10.10f, -0.42f, 0.03f, 0.03f, 0.03f, 2.0f }, { -9.95f, -0.41f, 0.17f, 0.16f, 0.17f, 2.0f }, { -9.50f, -0.36f, 0.38f, 0.35f, 0.38f, 2.0f }, { -8.80f, -0.26f, 0.64f, 0.58f, 0.64f, 2.0f },
        { -8.10f, -0.15f, 0.86f, 0.84f, 0.85f, 2.0f }, { -7.40f, -0.07f, 1.03f, 1.08f, 1.01f, 2.0f }, { -6.60f, -0.02f, 1.16f, 1.22f, 1.14f, 2.0f }, { -5.60f, 0.0f, 1.24f, 1.27f, 1.22f, 2.0f },
        { -2.00f, 0.0f, 1.25f, 1.28f, 1.25f, 2.0f }, { 2.60f, 0.0f, 1.25f, 1.28f, 1.25f, 2.0f }, { 4.60f, 0.06f, 1.14f, 1.20f, 1.08f, 2.0f }, { 6.40f, 0.20f, 0.92f, 1.00f, 0.82f, 2.0f },
        { 7.80f, 0.32f, 0.68f, 0.76f, 0.62f, 2.0f }, { 8.90f, 0.40f, 0.52f, 0.54f, 0.50f, 2.0f }, { 9.35f, 0.42f, 0.44f, 0.44f, 0.44f, 2.0f },
    };
    static const Section fairing[] = {
        { -3.70f, -0.95f, 0.30f, 0.20f, 0.20f, 2.2f }, { -2.60f, -0.95f, 1.16f, 0.36f, 0.42f, 2.5f }, { 0.20f, -0.95f, 1.30f, 0.42f, 0.50f, 2.6f }, { 1.90f, -0.95f, 1.16f, 0.36f, 0.42f, 2.5f }, { 3.20f, -0.90f, 0.30f, 0.20f, 0.20f, 2.2f },
    };
    // The air for the third engine enters above the cabin and goes down to it in the shape of an S.
    static const Section intake[] = {
        { 2.70f, 1.86f, 0.46f, 0.43f, 0.40f, 2.1f }, { 2.78f, 1.86f, 0.50f, 0.47f, 0.45f, 2.1f }, { 3.50f, 1.84f, 0.53f, 0.50f, 0.62f, 2.2f }, { 5.20f, 1.72f, 0.44f, 0.50f, 0.80f, 2.1f },
        { 6.80f, 1.52f, 0.30f, 0.44f, 0.80f, 2.0f }, { 8.30f, 1.20f, 0.14f, 0.30f, 0.60f, 2.0f }, { 9.00f, 1.00f, 0.04f, 0.10f, 0.20f, 2.0f },
    };
    static const Section throat[] = { { 2.71f, 1.86f, 0.44f, 0.41f, 0.38f, 2.1f }, { 3.20f, 1.85f, 0.41f, 0.39f, 0.38f, 2.0f }, { 4.40f, 1.62f, 0.38f, 0.38f, 0.38f, 2.0f } };
    static const float rings[] = { -8.95f, -6.70f, -4.95f, -2.75f, -0.45f, 1.85f, 3.60f, 5.60f, 7.40f, 8.70f }, spars[] = { 0.18f, 0.62f }, spanJoints[] = { 0.34f, 0.68f };
    const Hull whole = { hull, COUNT_OF(hull) }, belly = { fairing, COUNT_OF(fairing) }, hump = { intake, COUNT_OF(intake) };
    static const Color spain[] = { { 176, 44, 40, 255 }, { 222, 182, 58, 255 }, { 176, 44, 40, 255 } };
    static const float shares[] = { 1.0f, 0.70f, 0.36f };
    body.slices = 84;
    AddLoft(&body, hull, COUNT_OF(hull), 40, PaintFalcon);
    body.slices = 0;
    SetPaint(&body, falconBelly, 0.5f);
    AddLoft(&body, fairing, COUNT_OF(fairing), 24, NULL);
    body.openEnds = true;
    SetPaint(&body, ivory, 0.5f);
    AddLoft(&body, intake, COUNT_OF(intake), 28, NULL);
    body.openEnds = false;
    AddThroat(throat, COUNT_OF(throat), 28, (Color){ 176, 180, 186, 255 }, (Color){ 36, 38, 42, 255 });
    SetPaint(&body, falconSeam, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.016f);
    static const float humpRings[] = { 3.05f, 4.40f, 6.00f, 7.40f };
    AddHullRings(hump, humpRings, COUNT_OF(humpRings), -10.0f, 190.0f, 0.014f);
    SetPaint(&body, falconScrew, 0.4f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -88.0f, 262.0f, 42, 0.036f, 0.012f);
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        // Twelve windows. The door is on the left, and its stairs are inside it.
        AddWindows(whole, s, -4.42f, 2.58f, 0.62f, 0.30f, 0.68f, 0.30f, NULL, 0);
        SetPaint(&body, (Color){ 120, 128, 140, 255 }, 0.3f);
        if (s < 0.0f) AddDoor(whole, s, -6.10f, -5.28f, -42.0f, 42.0f, 0.022f);
        else AddDoor(whole, s, -1.42f, -0.86f, -2.0f, 38.0f, 0.018f);
        AddHatch(whole, s, 3.70f, 4.50f, -46.0f, -18.0f, 0.014f, 8);
        AddHatch(whole, s, -8.50f, -7.75f, -38.0f, -12.0f, 0.012f, 6);
        SetPaint(&body, navy, 0.4f);
        AddCenteredText(whole, s, "REINO DE ESPA\007A", -1.35f, 0.82f, 0.30f);
        SetPaint(&body, ink, 0.4f);
        AddCenteredText(whole, s, "T.18-3", 7.05f, 0.34f, 0.17f);
        AddCenteredText(whole, s, "45-42", -7.05f, -0.42f, 0.17f);
        Vector3 normal, at = GetHullSkin(hull, COUNT_OF(hull), 6.05f, GetSideAngle(s, -16.0f), &normal);
        AddRoundel(at, normal, 0.24f, spain, shares, 3);
        SetPaint(&body, darkSteel, 0.6f);
        for (int i = 0; i < 2; i++) {
            Vector3 probe = GetHullSide(hull, COUNT_OF(hull), -8.72f + 0.26f * (float)i, -0.30f - 0.14f * (float)i, s);
            AddTube(&body, probe, Vector3Add(probe, (Vector3){ s * 0.11f, 0, 0 }), 0.016f, 0.012f, 6, false);
            AddTube(&body, Vector3Add(probe, (Vector3){ s * 0.11f, 0, 0.01f }), Vector3Add(probe, (Vector3){ s * 0.11f, 0, -0.20f }), 0.014f, 0.007f, 6, true);
        }
        AddGrille(belly, s, -2.30f, -1.90f, -58.0f, -30.0f, 5, ink, falconBelly);
        // The wing turns less sharply after the first third.
        Wing inner = { { s * 0.90f, -0.98f, -3.05f }, { s * 3.70f, -0.82f, -0.95f }, 4.55f, 2.95f, 0.110f, { 0, 1, 0 }, 0.0f, 0.0f };
        Wing outer = { { s * 3.70f, -0.82f, -0.95f }, { s * 9.65f, -0.40f, 2.45f }, 2.95f, 1.05f, 0.095f, { 0, 1, 0 }, 0.03f, 0.74f };
        SetPaint(&body, wingGray, 0.5f);
        AddWing(&body, &inner, 0.76f);
        AddWing(&body, &outer, 0.76f);
        AddSkinLines(&inner, 2, 0.76f, 16, falconSeam, falconScrew, 0.016f);
        AddSkinLines(&outer, 4, 0.76f, 30, falconSeam, falconScrew, 0.014f);
        AddSparRivets(&outer, spars, COUNT_OF(spars), 0.04f, 0.94f, 44, 0.010f);
        AddWingJoints(&outer, spanJoints, COUNT_OF(spanJoints), 0.76f, 0.014f);
        SetPaint(&body, steel, 0.8f);       // The slats open in front of the whole wing.
        for (int face = -1; face <= 1; face += 2) {
            AddWingPatch(&body, &inner, (float)face, 0.12f, 0.0f, 0.99f, 0.055f);
            AddWingPatch(&body, &outer, (float)face, 0.01f, 0.0f, 0.95f, 0.075f);
        }
        SetPaint(&body, falconSeam, 0.3f);
        for (int i = 0; i < 3; i++) AddWingDoor(&outer, 1.0f, 0.06f + 0.18f * (float)i, 0.58f, 0.22f + 0.18f * (float)i, 0.74f, 0.014f);
        AddCap(GetWingPoint(&inner, 0.72f, 0.34f), (Vector3){ 0, 1, 0 }, 0.05f, steel, darkSteel);
        surfaceLines = (SurfaceLines){ 3, 0.014f, falconSeam, 0.0f, 0.0f };
        AddSurface(model, &inner, 0.10f, 0.98f, 0.76f, PART_FLAP, 34.0f, wingGray, 0.5f);
        AddSurface(model, &outer, 0.01f, 0.60f, 0.76f, PART_FLAP, 34.0f, wingGray, 0.5f);
        surfaceLines = (SurfaceLines){ 3, 0.014f, falconSeam, 0.06f, 0.36f };
        AddSurface(model, &outer, 0.62f, 0.95f, 0.76f, side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT, 22.0f, wingGray, 0.5f);
        surfaceLines = (SurfaceLines){ 0 };
        AddWicks(&outer, 0.66f, 0.95f, 4, 0.15f);
        SetPaint(&body, wingGray, 0.5f);
        for (int i = 0; i < 3; i++) {       // Covers of the flap rails.
            Vector3 rail = GetWingPoint(&outer, 0.06f + 0.24f * (float)i, 0.80f);
            AddEllipsoid(&body, (Vector3){ rail.x, rail.y - 0.09f, rail.z }, (Vector3){ 0.055f, 0.075f, 0.50f }, 8, 12);
        }
        Vector3 mark = GetWingSkin(&outer, s > 0.0f ? 1.0f : -1.0f, 0.60f, 0.40f, &normal);
        AddRoundel(mark, normal, 0.38f, spain, shares, 3);
        AddFalconEngine(model, s);
        Wing pylon = { { s * 0.85f, 0.60f, 3.75f }, { s * 1.52f, 0.62f, 3.95f }, 2.30f, 1.85f, 0.110f, { 0, 1, 0 }, 0.0f, 0.0f };
        SetPaint(&body, ivory, 0.5f);
        AddWing(&body, &pylon, 1.0f);
        // The tailplane points down, like the ones of the fighters of the house.
        Wing tail = { { s * 0.05f, 3.05f, 7.10f }, { s * 3.87f, 2.50f, 9.35f }, 1.95f, 0.85f, 0.080f, { 0, 1, 0 }, 0.03f, 0.70f };
        SetPaint(&body, ivory, 0.5f);
        AddWing(&body, &tail, 0.70f);
        AddSkinLines(&tail, 3, 0.70f, 20, falconSeam, falconScrew, 0.013f);
        SetPaint(&body, steel, 0.8f);
        for (int face = -1; face <= 1; face += 2) AddWingPatch(&body, &tail, (float)face, 0.06f, 0.0f, 0.95f, 0.06f);
        surfaceLines = (SurfaceLines){ 4, 0.013f, falconSeam, 0.0f, 0.0f };
        AddSurface(model, &tail, 0.05f, 0.95f, 0.70f, PART_ELEVATOR, 22.0f, ivory, 0.5f);
        surfaceLines = (SurfaceLines){ 0 };
        AddWicks(&tail, 0.55f, 0.95f, 3, 0.14f);
        AddLandingLight((Vector3){ s * 1.42f, -0.97f, -2.70f }, 0.09f);
        AddWell(model, belly, 0.15f, 1.05f, s > 0.0f ? 284.0f : 206.0f, s > 0.0f ? 334.0f : 256.0f);
        AddRetractableLeg(model, (Leg){ { s * 2.20f, -0.90f, 0.62f }, { s * 2.24f, -1.77f, 0.70f }, 0.35f, 0.22f, 2, { 0, 0, 1 }, s * -88.0f, falconBelly, rubber });
    }
    Wing fin = { { 0.0f, 1.98f, 5.05f }, { 0.0f, 5.40f, 8.55f }, 3.55f, 1.45f, 0.085f, { 1, 0, 0 }, 0.02f, 0.72f };
    SetPaint(&body, ivory, 0.5f);
    AddWing(&body, &fin, 0.72f);
    AddSkinLines(&fin, 4, 0.72f, 26, falconSeam, falconScrew, 0.014f);
    surfaceCross = 0.060f;      // Of Saint Andrew, as on every military aircraft of Spain.
    AddSurface(model, &fin, 0.40f, 0.97f, 0.72f, PART_RUDDER, 24.0f, ivory, 0.5f);
    surfaceCross = 0.0f;
    AddSurface(model, &fin, 0.04f, 0.26f, 0.72f, PART_RUDDER, 24.0f, ivory, 0.5f);
    SetPaint(&body, ivory, 0.5f);           // Where the tailplane crosses the fin.
    AddFixedEdge(&fin, 0.265f, 0.395f, 0.71f);
    AddEllipsoid(&body, (Vector3){ 0, 3.04f, 8.15f }, (Vector3){ 0.17f, 0.17f, 1.30f }, 12, 18);
    AddWicks(&fin, 0.50f, 0.95f, 3, 0.15f);
    AddNozzle((Vector3){ 0, 0.42f, 9.30f }, 0.42f, 0.35f, 0.52f, 16);
    if (model->exhaustCount < MAX_EXHAUSTS) model->exhausts[model->exhaustCount++] = (Vector3){ 0, 0.42f, 9.90f };
    AddAntenna((Vector3){ 0, 1.27f, -4.4f }, 0.24f, 0.30f, ivory);
    AddAntenna((Vector3){ 0, 1.27f, -1.2f }, 0.24f, 0.30f, ivory);
    AddAntenna((Vector3){ 0, -1.21f, -5.0f }, -0.22f, 0.30f, falconBelly);
    AddAntenna((Vector3){ 0, -1.02f, 4.3f }, -0.22f, 0.30f, falconBelly);
    AddBeacon((Vector3){ 0, 1.29f, 0.8f }, 0.06f);
    AddBeacon((Vector3){ 0, -1.46f, 0.0f }, 0.06f);
    SetPaint(&body, darkSteel, 0.4f);       // Wipers.
    for (int k = -1; k <= 1; k += 2) AddHullSeam(&body, hull, COUNT_OF(hull), -8.10f, PI * 0.5f + 0.20f * (float)k, -7.72f, PI * 0.5f + 0.34f * (float)k, 0.016f);
    AddWell(model, whole, -7.75f, -6.55f, 258.0f, 282.0f);
    AddRetractableLeg(model, (Leg){ { 0, -0.95f, -6.95f }, { 0, -1.88f, -7.10f }, 0.24f, 0.15f, 2, { 1, 0, 0 }, 88.0f, falconBelly, rubber });
    AddLights(model, (Vector3){ 9.68f, -0.39f, 2.80f }, (Vector3){ 0.0f, 5.36f, 9.93f }, 0.05f);
    SetWheels(model, (Vector3){ 0, -2.12f, -7.10f }, (Vector3){ 2.24f, -2.12f, 0.70f });
}

// --- Concorde --------------------------------------------------------------

static Paint PaintConcorde(Vector3 p, float angle) {
    (void)angle;
    // The windshield that the visor hides in cruise.
    if (p.z < -25.2f && p.y > 0.42f && p.z > -27.25f) {
        float turn = atan2f(fabsf(p.x), -(p.z + 24.4f));
        bool post = turn < 0.022f || fabsf(turn - 0.33f) < 0.028f || turn > 0.62f;
        return post ? Matte(darkSteel) : Glass();
    }
    return Glossy(ivory);
}

static Paint PaintConcordeNose(Vector3 p, float angle) {
    if (p.z < -32.2f) return (Paint){ steel, 0.7f, 0.0f };
    if (sinf(angle) > 0.62f && p.z > -29.0f) return Glass();        // The visor.
    return Glossy(ivory);
}

static Paint PaintConcordeFin(Vector3 p, float angle) {
    (void)angle;
    // Stripes that widen toward the front, as Air France painted them.
    float across = (p.z - 17.0f) - (p.y - 1.4f) * 0.95f;
    static const float edges[] = { 0.70f, 1.90f, 2.50f, 3.40f, 3.90f, 4.55f };
    for (int i = 0; i < COUNT_OF(edges); i += 2) if (across > edges[i] && across < edges[i + 1]) return Glossy(navy);
    if (across > 5.0f && across < 5.9f) return Glossy(red);
    return Glossy(ivory);
}

void BuildConcorde(AircraftModel *model) {
    static const Section hull[] = {
        { -27.30f, 0.02f, 0.86f, 0.62f, 0.98f, 2.0f }, { -26.60f, 0.06f, 1.02f, 0.98f, 1.16f, 2.0f }, { -25.60f, 0.08f, 1.16f, 1.30f, 1.30f, 2.0f }, { -24.00f, 0.08f, 1.30f, 1.48f, 1.44f, 2.0f },
        { -21.00f, 0.06f, 1.42f, 1.60f, 1.58f, 2.0f }, { -10.0f, 0.0f, 1.44f, 1.64f, 1.66f, 2.0f }, { 6.0f, 0.0f, 1.44f, 1.64f, 1.66f, 2.0f }, { 13.0f, 0.04f, 1.42f, 1.60f, 1.52f, 2.0f },
        { 18.0f, 0.22f, 1.22f, 1.40f, 1.18f, 2.0f }, { 22.5f, 0.52f, 0.86f, 1.02f, 0.82f, 2.0f }, { 26.5f, 0.82f, 0.38f, 0.48f, 0.38f, 2.0f }, { 28.7f, 0.96f, 0.05f, 0.06f, 0.06f, 2.0f },
    };
    static const Section nose[] = {
        { -33.0f, -0.42f, 0.02f, 0.02f, 0.02f, 2.0f }, { -32.2f, -0.40f, 0.17f, 0.16f, 0.17f, 2.0f }, { -31.0f, -0.35f, 0.38f, 0.36f, 0.38f, 2.0f }, { -29.6f, -0.24f, 0.60f, 0.56f, 0.62f, 2.0f },
        { -28.3f, -0.12f, 0.77f, 0.72f, 0.82f, 2.0f }, { -27.3f, 0.02f, 0.87f, 0.80f, 0.98f, 2.0f }, { -26.75f, 0.05f, 0.94f, 0.84f, 1.10f, 2.0f },
    };
    static const Section box[] = {
        { 1.60f, 0.0f, 1.20f, 0.72f, 0.80f, 9.0f }, { 1.80f, 0.0f, 1.26f, 0.76f, 0.86f, 9.0f }, { 8.0f, 0.0f, 1.32f, 0.80f, 0.92f, 8.0f }, { 14.5f, 0.05f, 1.32f, 0.78f, 0.84f, 7.0f }, { 17.0f, 0.10f, 1.30f, 0.72f, 0.74f, 7.0f },
    };
    static const Section throat[] = { { 1.61f, 0.0f, 1.18f, 0.70f, 0.78f, 9.0f }, { 1.8f, 0.0f, 1.14f, 0.66f, 0.74f, 9.0f }, { 4.2f, 0.0f, 1.05f, 0.48f, 0.58f, 6.0f } };
    static const Color seam = { 176, 178, 182, 255 }, screw = { 190, 192, 196, 255 }, gray = { 204, 207, 211, 255 };
    static const float rings[] = { -23.6f, -18.4f, -12.0f, -5.6f, 0.8f, 7.2f, 13.6f, 19.0f, 23.6f };
    enum { STATIONS = 7 };
    static const float spans[STATIONS] = { 1.0f, 2.2f, 3.6f, 5.4f, 8.6f, 11.9f, 12.8f }, front[STATIONS] = { -20.2f, -13.6f, -7.6f, -1.9f, 5.4f, 11.2f, 14.0f }, end[STATIONS] = { 16.6f, 16.6f, 16.5f, 16.4f, 16.1f, 15.8f, 15.7f };
    const Hull whole = { hull, COUNT_OF(hull) }, engine = { box, COUNT_OF(box) };
    body.slices = 90;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintConcorde);
    SetPaint(&body, seam, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.028f);
    SetPaint(&body, screw, 0.4f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -86.0f, 264.0f, 48, 0.06f, 0.022f);
    // The nose turns down five degrees to take off and twelve and a half to land.
    Vector3 hinge = { 0.0f, -0.92f, -26.85f };
    BeginMovingPart(hinge);
    body.slices = 48;
    body.openEnds = true;
    AddLoft(&body, nose, COUNT_OF(nose), 32, PaintConcordeNose);
    body.openEnds = false;
    SetPaint(&body, seam, 0.3f);
    AddHullSeam(&body, nose, COUNT_OF(nose), -29.05f, 0.0f, -29.05f, 2.0f * PI, 0.026f);
    AddHullSeam(&body, nose, COUNT_OF(nose), -31.3f, 0.0f, -31.3f, 2.0f * PI, 0.022f);
    SetPaint(&body, darkSteel, 0.4f);
    for (int k = -1; k <= 1; k += 2) AddHullSeam(&body, nose, COUNT_OF(nose), -29.0f, PI * 0.5f + 0.36f * (float)k, -26.9f, PI * 0.5f + 0.36f * (float)k, 0.035f);
    SetPaint(&body, steel, 0.7f);
    AddTube(&body, (Vector3){ 0, -0.42f, -32.95f }, (Vector3){ 0, -0.44f, -34.0f }, 0.028f, 0.010f, 8, true);
    for (int k = -1; k <= 1; k += 2) {
        Vector3 at = GetHullSide(nose, COUNT_OF(nose), -30.2f, -0.45f, (float)k);
        AddTube(&body, at, Vector3Add(at, (Vector3){ 0.16f * (float)k, 0, -0.05f }), 0.025f, 0.020f, 5, false);
        AddTube(&body, Vector3Add(at, (Vector3){ 0.16f * (float)k, 0, 0 }), Vector3Add(at, (Vector3){ 0.16f * (float)k, 0, -0.40f }), 0.022f, 0.012f, 6, true);
    }
    EndMovingPart(model, PART_NOSE, hinge, (Vector3){ 1, 0, 0 }, -12.5f);

    static const float gaps[] = { -20.4f, -4.2f, 11.4f };
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        AddWindows(whole, s, -22.6f, 13.2f, 0.52f, 0.42f, 0.66f, 0.17f, gaps, COUNT_OF(gaps));
        SetPaint(&body, (Color){ 120, 128, 140, 255 }, 0.3f);
        AddDoor(whole, s, -20.85f, -20.05f, -18.0f, 40.0f, 0.035f);
        AddDoor(whole, s, -4.65f, -3.90f, -14.0f, 38.0f, 0.035f);
        AddDoor(whole, s, 11.05f, 11.75f, -14.0f, 38.0f, 0.035f);
        SetPaint(&body, navy, 0.4f);
        AddHullText(&body, hull, COUNT_OF(hull), s, "AIR FRANCE", s > 0.0f ? -11.6f : -18.6f, 0.92f, 0.62f);
        AddCenteredText(whole, s, "F-BVFA", 15.6f, 0.62f, 0.36f);
        SetPaint(&body, red, 0.4f);
        AddCenteredText(whole, s, "CONCORDE", -23.2f, -0.30f, 0.16f);
        // The wing is one long curve. Its front edge changes the angle at every span.
        for (int k = 0; k < STATIONS - 1; k++) {
            Wing wing = { { s * spans[k], -1.02f + 0.010f * spans[k], front[k] }, { s * spans[k + 1], -1.02f + 0.010f * spans[k + 1], front[k + 1] }, end[k] - front[k], end[k + 1] - front[k + 1], 0.026f, { 0, 1, 0 }, 0.0f, 0.0f };
            float hinged = k < 1 || k > 4 ? 1.0f : 1.0f - 1.55f / wing.rootChord;
            SetPaint(&body, k == 0 ? ivory : gray, 0.5f);
            AddWing(&body, &wing, hinged);
            AddSkinLines(&wing, k == 4 || k == 0 ? 1 : 2, fminf(hinged, 0.97f), 12, (Color){ 166, 170, 176, 255 }, (Color){ 178, 182, 188, 255 }, 0.030f);
            surfaceLines = (SurfaceLines){ 2, 0.026f, (Color){ 150, 154, 160, 255 }, 0.0f, 0.0f };
            if (hinged < 1.0f) AddSurface(model, &wing, 0.03f, 0.97f, hinged, k > 2 ? (side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT) : PART_ELEVATOR, 16.0f, gray, 0.5f);
            surfaceLines = (SurfaceLines){ 0 };
            if (k == 4 && s < 0.0f) {
                SetPaint(&body, (Color){ 90, 96, 108, 255 }, 0.3f);
                AddWingText(&body, &wing, -1.0f, "F-BVFA", 0.05f, 0.62f, (Vector3){ -1, 0, 0 }, (Vector3){ 0, 0, -1 }, 0.80f);
            }
        }
        // Two engines in each box, with ramps that slow the air down from Mach 2.
        body.transform = MatrixTranslate(s * 5.35f, -1.92f, 0.0f);
        body.slices = 30;
        body.openEnds = true;
        SetPaint(&body, gray, 0.45f);
        AddLoft(&body, box, COUNT_OF(box), 36, NULL);
        body.openEnds = false;
        AddThroat(throat, COUNT_OF(throat), 32, (Color){ 150, 154, 160, 255 }, (Color){ 44, 46, 50, 255 });
        SetPaint(&body, gray, 0.45f);
        AddBox(&body, (Vector3){ 0, -0.02f, 3.0f }, (Vector3){ 0.09f, 1.44f, 3.4f });
        SetPaint(&body, (Color){ 158, 162, 168, 255 }, 0.3f);
        static const float hoops[] = { 4.6f, 7.8f, 10.8f, 13.8f };
        AddHullRings(engine, hoops, COUNT_OF(hoops), 180.0f, 360.0f, 0.030f);
        for (int k = -1; k <= 1; k += 2) {
            AddDoor(engine, (float)k, 8.2f, 10.4f, -34.0f, 14.0f, 0.026f);
            AddGrille(engine, (float)k, 11.4f, 12.2f, -20.0f, 10.0f, 7, ink, gray);
        }
        body.transform = MatrixIdentity();
        for (int k = 0; k < 2; k++) {
            Vector3 at = { s * (4.72f + 1.28f * (float)k), -1.86f, 16.95f };
            AddNozzle(at, 0.66f, 0.56f, 1.15f, 16);
            AddFlame(model, (Vector3){ at.x, at.y, 18.05f }, 0.42f, 5.0f);
        }
        AddBogie(model, (Bogie){ { s * 3.30f, -1.35f, 2.60f }, { s * 3.86f, -4.70f, 2.90f }, 0.60f, 0.40f, 2, 2, 1.67f, { 0, 0, 1 }, s * -84.0f, gray });
        Wing deep = { { s * 1.0f, -1.01f, front[0] }, { s * 5.4f, -0.966f, front[3] }, end[0] - front[0], end[3] - front[3], 0.026f, { 0, 1, 0 }, 0.0f, 0.0f };
        AddWingWell(model, &deep, 0.30f, 0.52f, 0.60f, 0.62f);
        AddLandingLight((Vector3){ s * 1.72f, -1.02f, -15.6f }, 0.14f);
        // Small wings below the cockpit keep the air straight at low speed.
        Wing strake = { { s * 1.06f, -0.45f, -26.1f }, { s * 1.62f, -0.40f, -24.4f }, 2.3f, 0.6f, 0.02f, { 0, 1, 0 }, 0.0f, 0.0f };
        SetPaint(&body, ivory, 0.5f);
        AddWing(&body, &strake, 1.0f);
    }
    Wing fin = { { 0.0f, 1.42f, 11.8f }, { 0.0f, 6.85f, 20.4f }, 11.6f, 3.3f, 0.030f, { 1, 0, 0 }, 0.0f, 0.0f };
    AddPaintedWing(&body, &fin, 0.80f, 40, PaintConcordeFin);
    AddSkinLines(&fin, 4, 0.80f, 34, seam, screw, 0.026f);
    AddPaintedSurface(model, &fin, 0.03f, 0.49f, 0.80f, PART_RUDDER, 20.0f, PaintConcordeFin);
    AddPaintedSurface(model, &fin, 0.51f, 0.98f, 0.80f, PART_RUDDER, 20.0f, PaintConcordeFin);
    SetPaint(&body, ivory, 0.5f);
    for (int k = 0; k < 2; k++) {       // Boxes of the motors that move the rudders.
        for (int face = -1; face <= 1; face += 2) {
            Vector3 normal, at = GetWingSkin(&fin, (float)face, 0.26f + 0.48f * (float)k, 0.80f, &normal);
            AddEllipsoid(&body, at, (Vector3){ 0.10f, 0.10f, 0.75f }, 6, 10);
        }
    }
    AddWicks(&fin, 0.15f, 0.95f, 4, 0.28f);
    AddAntenna((Vector3){ 0, 1.66f, -13.0f }, 0.34f, 0.44f, ivory);
    AddAntenna((Vector3){ 0, -1.66f, -9.0f }, -0.34f, 0.44f, ivory);
    AddBeacon((Vector3){ 0, 1.68f, -6.0f }, 0.09f);
    AddBeacon((Vector3){ 0, -1.70f, -14.0f }, 0.09f);
    AddWell(model, whole, -19.6f, -16.6f, 256.0f, 284.0f);
    AddRetractableLeg(model, (Leg){ { 0, -1.35f, -17.6f }, { 0, -4.90f, -17.9f }, 0.40f, 0.26f, 2, { 1, 0, 0 }, 86.0f, ivory, rubber });
    // A small double wheel saves the engines if the pilot lifts the nose too much.
    AddRetractableLeg(model, (Leg){ { 0, -0.72f, 20.6f }, { 0, -2.75f, 21.4f }, 0.20f, 0.12f, 2, { 1, 0, 0 }, 70.0f, ivory, rubber });
    AddLights(model, (Vector3){ 12.82f, -0.89f, 14.6f }, (Vector3){ 0.0f, 0.96f, 28.75f }, 0.07f);
    SetWheels(model, (Vector3){ 0, -5.30f, -17.9f }, (Vector3){ 3.86f, -5.30f, 2.90f });
}

// --- Tupolev Tu-144 --------------------------------------------------------

static const Color aeroflot = { 34, 92, 158, 255 };

static Paint PaintTu144(Vector3 p, float angle) {
    (void)angle;
    if (p.z < -28.70f && p.y > 0.24f) {     // The windshield that the nose covers in cruise.
        float turn = atan2f(fabsf(p.x), -(p.z + 27.4f));
        bool post = turn < 0.022f || fabsf(turn - 0.36f) < 0.028f || turn > 0.66f;
        return post ? Matte(darkSteel) : Glass();
    }
    float rise = p.z > 12.0f ? (p.z - 12.0f) * 0.035f : 0.0f;
    if (p.z > -27.6f && p.z < 22.0f) {
        if (p.y > 0.30f + rise && p.y < 0.82f + rise) return Glossy(aeroflot);
    }
    if (p.z > 15.5f && p.y < -0.35f) return (Paint){ steel, 0.85f, 0.0f };      // Bare metal next to the engines.
    return Glossy(ivory);
}

static Paint PaintTu144Nose(Vector3 p, float angle) {
    if (p.z < -37.3f) return (Paint){ steel, 0.7f, 0.0f };
    if (sinf(angle) > 0.60f && p.z > -32.7f) return Glass();
    if (sinf(angle) > 0.02f && sinf(angle) < 0.40f && p.z > -31.9f && p.z < -30.35f) {     // Three small windows on each side.
        float place = fmodf(p.z + 31.9f, 0.52f);
        return place > 0.07f ? Glass() : Matte(darkSteel);
    }
    return Glossy(ivory);
}

static Paint PaintTu144Box(Vector3 p, float angle) {
    (void)angle;
    return p.z > 9.5f ? (Paint){ steel, 0.85f, 0.0f } : (Paint){ (Color){ 204, 207, 211, 255 }, 0.5f, 0.0f };
}

void BuildTu144(AircraftModel *model) {
    static const Section hull[] = {
        { -30.60f, -0.30f, 0.98f, 0.62f, 0.94f, 2.0f }, { -29.80f, -0.20f, 1.14f, 1.02f, 1.10f, 2.0f }, { -28.60f, -0.09f, 1.34f, 1.42f, 1.27f, 2.0f }, { -26.60f, 0.0f, 1.52f, 1.64f, 1.50f, 2.0f },
        { -23.00f, 0.0f, 1.66f, 1.74f, 1.68f, 2.0f }, { -19.00f, 0.0f, 1.70f, 1.76f, 1.74f, 2.0f }, { 11.00f, 0.0f, 1.70f, 1.76f, 1.74f, 2.0f }, { 15.00f, 0.06f, 1.60f, 1.67f, 1.52f, 2.0f },
        { 19.00f, 0.18f, 1.30f, 1.38f, 1.06f, 2.0f }, { 23.00f, 0.30f, 0.82f, 0.90f, 0.66f, 2.0f }, { 26.00f, 0.33f, 0.36f, 0.42f, 0.34f, 2.0f }, { 27.30f, 0.32f, 0.04f, 0.05f, 0.05f, 2.0f },
    };
    static const Section nose[] = {
        { -38.20f, -1.26f, 0.02f, 0.02f, 0.02f, 2.0f }, { -37.20f, -1.16f, 0.17f, 0.16f, 0.16f, 2.0f }, { -35.60f, -1.00f, 0.37f, 0.35f, 0.36f, 2.0f }, { -33.80f, -0.80f, 0.61f, 0.58f, 0.62f, 2.0f },
        { -32.20f, -0.58f, 0.83f, 0.78f, 0.84f, 2.0f }, { -30.60f, -0.32f, 1.02f, 0.92f, 1.00f, 2.0f }, { -30.00f, -0.22f, 1.12f, 0.94f, 1.09f, 2.0f },
    };
    static const Section box[] = {
        { -5.10f, 0.35f, 1.86f, 0.62f, 0.86f, 9.0f }, { -4.85f, 0.35f, 1.92f, 0.66f, 0.92f, 9.0f }, { -2.00f, 0.10f, 1.98f, 0.86f, 1.08f, 9.0f }, { 6.00f, 0.05f, 2.00f, 0.92f, 1.12f, 8.0f },
        { 12.00f, 0.05f, 1.98f, 0.92f, 1.06f, 7.0f }, { 16.30f, 0.06f, 1.86f, 0.84f, 0.90f, 6.0f },
    };
    static const Section throat[] = { { -5.09f, 0.35f, 1.84f, 0.60f, 0.84f, 9.0f }, { -4.9f, 0.35f, 1.80f, 0.56f, 0.80f, 9.0f }, { -1.6f, 0.12f, 1.66f, 0.44f, 0.60f, 6.0f } };
    static const Color seam = { 176, 178, 182, 255 }, screw = { 190, 192, 196, 255 }, gray = { 206, 209, 213, 255 };
    static const float rings[] = { -26.9f, -21.2f, -15.6f, -10.0f, -4.4f, 1.2f, 6.8f, 12.4f, 18.0f, 22.8f };
    enum { STATIONS = 9 };
    // The front edge has two angles, and the tips hang below the root.
    static const float spans[STATIONS] = { 1.20f, 2.9f, 4.3f, 5.3f, 6.2f, 8.8f, 11.5f, 13.7f, 14.4f }, front[STATIONS] = { -18.0f, -11.0f, -5.1f, -1.8f, -0.45f, 3.55f, 7.75f, 11.1f, 13.0f };
    static const float drop[STATIONS] = { -1.02f, -1.02f, -1.02f, -1.04f, -1.07f, -1.22f, -1.50f, -1.88f, -2.05f }, end = 16.45f;
    const Hull whole = { hull, COUNT_OF(hull) }, engine = { box, COUNT_OF(box) };
    body.slices = 70;
    AddLoft(&body, hull, COUNT_OF(hull), 36, PaintTu144);
    body.slices = 0;
    SetPaint(&body, seam, 0.3f);
    AddHullRings(whole, rings, COUNT_OF(rings), -90.0f, 270.0f, 0.028f);
    SetPaint(&body, screw, 0.4f);
    AddRingRivets(whole, rings, COUNT_OF(rings), -86.0f, 264.0f, 36, 0.06f, 0.022f);
    // The nose drops twelve degrees, and then the pilots see the runway.
    Vector3 hinge = { 0.0f, -1.24f, -30.10f };
    BeginMovingPart(hinge);
    body.slices = 44;
    body.openEnds = true;
    AddLoft(&body, nose, COUNT_OF(nose), 32, PaintTu144Nose);
    body.openEnds = false;
    body.slices = 0;
    SetPaint(&body, seam, 0.3f);
    AddHullSeam(&body, nose, COUNT_OF(nose), -32.75f, 0.0f, -32.75f, 2.0f * PI, 0.026f);
    AddHullSeam(&body, nose, COUNT_OF(nose), -35.4f, 0.0f, -35.4f, 2.0f * PI, 0.022f);
    SetPaint(&body, darkSteel, 0.4f);
    for (int k = -1; k <= 1; k++) AddHullSeam(&body, nose, COUNT_OF(nose), -32.7f, PI * 0.5f + 0.44f * (float)k, -30.05f, PI * 0.5f + 0.44f * (float)k, 0.040f);
    SetPaint(&body, steel, 0.7f);
    AddTube(&body, (Vector3){ 0, -1.26f, -38.15f }, (Vector3){ 0, -1.28f, -39.4f }, 0.030f, 0.010f, 8, true);
    for (int k = -1; k <= 1; k += 2) {
        Vector3 at = GetHullSide(nose, COUNT_OF(nose), -34.6f, -0.92f, (float)k);
        AddTube(&body, at, Vector3Add(at, (Vector3){ 0.16f * (float)k, 0, -0.05f }), 0.025f, 0.020f, 5, false);
        AddTube(&body, Vector3Add(at, (Vector3){ 0.16f * (float)k, 0, 0 }), Vector3Add(at, (Vector3){ 0.16f * (float)k, 0, -0.40f }), 0.022f, 0.012f, 6, true);
    }
    EndMovingPart(model, PART_NOSE, hinge, (Vector3){ 1, 0, 0 }, -12.0f);

    static const float gaps[] = { -21.9f, -9.0f, 1.1f, 10.6f };
    for (int side = 0; side < 2; side++) {
        float s = side == 0 ? 1.0f : -1.0f;
        AddWindows(whole, s, -20.8f, 9.8f, 0.52f, 0.44f, 0.70f, 0.19f, gaps, COUNT_OF(gaps));
        SetPaint(&body, (Color){ 108, 118, 134, 255 }, 0.3f);
        static const float doors[] = { -22.3f, -9.4f, 0.7f, 10.2f };
        for (int i = 0; i < COUNT_OF(doors); i++) AddDoor(whole, s, doors[i], doors[i] + 0.78f, -10.0f, 42.0f, 0.035f);
        SetPaint(&body, aeroflot, 0.4f);
        AddCenteredText(whole, s, "A\004PO\005\006OT", -15.6f, 1.02f, 0.62f);
        const float under = GetSideAngle(s, 4.0f);      // The thin line below the wide one.
        AddHullSeam(&body, hull, COUNT_OF(hull), -27.4f, under, -19.0f, under, 0.09f);
        for (int i = 0; i < 2; i++) AddHullSeam(&body, hull, COUNT_OF(hull), -19.0f + 15.0f * (float)i, under, -4.0f + 15.0f * (float)i, under, 0.09f);
        static const float bends[] = { 11.0f, 13.0f, 15.0f, 17.0f, 19.0f, 21.9f }, angles[] = { 4.0f, 5.0f, 6.0f, 8.0f, 11.0f, 14.0f };
        for (int i = 0; i + 1 < COUNT_OF(bends); i++) AddHullSeam(&body, hull, COUNT_OF(hull), bends[i], GetSideAngle(s, angles[i]), bends[i + 1], GetSideAngle(s, angles[i + 1]), 0.09f);
        SetPaint(&body, seam, 0.3f);
        AddHatch(whole, s, -25.6f, -24.4f, -44.0f, -18.0f, 0.030f, 8);
        // The wing, piece by piece.
        for (int k = 0; k < STATIONS - 1; k++) {
            Wing wing = { { s * spans[k], drop[k], front[k] }, { s * spans[k + 1], drop[k + 1], front[k + 1] }, end - front[k], end - front[k + 1], 0.026f, { 0, 1, 0 }, 0.0f, 0.0f };
            float hinged = k < 3 || k > 6 ? 1.0f : 1.0f - 1.75f / wing.rootChord;
            SetPaint(&body, k < 2 ? ivory : gray, 0.5f);
            AddWing(&body, &wing, hinged);
            AddSkinLines(&wing, k > 3 && k < 7 ? 2 : 1, fminf(hinged, 0.97f), 8, (Color){ 168, 172, 178, 255 }, (Color){ 180, 184, 190, 255 }, 0.030f);
            SetPaint(&body, steel, 0.85f);          // Titanium and steel on the front edge, which gets the hottest.
            for (int face = -1; face <= 1; face += 2) AddWingPatch(&body, &wing, (float)face, 0.0f, 0.0f, 1.0f, 0.35f / wing.rootChord);
            surfaceLines = (SurfaceLines){ 3, 0.026f, (Color){ 150, 154, 160, 255 }, 0.0f, 0.0f };
            if (hinged < 1.0f) AddSurface(model, &wing, 0.02f, 0.98f, hinged, k > 4 ? (side == 0 ? PART_AILERON_RIGHT : PART_AILERON_LEFT) : PART_ELEVATOR, 16.0f, gray, 0.5f);
            surfaceLines = (SurfaceLines){ 0 };
            if (k == 5 || k == 6) {        // Covers of the motors that move the elevons.
                SetPaint(&body, gray, 0.5f);
                Vector3 at = GetWingPoint(&wing, 0.5f, hinged);
                AddEllipsoid(&body, (Vector3){ at.x, at.y - 0.12f, at.z }, (Vector3){ 0.10f, 0.13f, 0.95f }, 8, 12);
            }
        }
        // Two engines in each box. The air has a long way to slow down before it reaches them.
        body.transform = MatrixTranslate(s * 3.02f, -2.20f, 0.0f);
        body.slices = 22;
        body.openEnds = true;
        AddLoft(&body, box, COUNT_OF(box), 32, PaintTu144Box);
        body.openEnds = false;
        body.slices = 0;
        AddThroat(throat, COUNT_OF(throat), 28, (Color){ 150, 154, 160, 255 }, (Color){ 44, 46, 50, 255 });
        SetPaint(&body, gray, 0.45f);
        AddBox(&body, (Vector3){ 0, 0.18f, -3.0f }, (Vector3){ 0.10f, 1.50f, 4.2f });
        SetPaint(&body, (Color){ 158, 162, 168, 255 }, 0.3f);
        static const float hoops[] = { -2.6f, 0.8f, 4.2f, 7.6f, 11.0f, 14.2f };
        AddHullRings(engine, hoops, COUNT_OF(hoops), 180.0f, 360.0f, 0.030f);
        AddDoor(engine, s, 7.9f, 10.6f, -34.0f, 10.0f, 0.028f);
        SetPaint(&body, darkSteel, 0.5f);
        AddBox(&body, (Vector3){ 0, 0.05f, 15.95f }, (Vector3){ 3.60f, 1.50f, 0.06f });
        for (int k = 0; k < 3; k++) AddGrille(engine, s, -1.55f + 0.62f * (float)k, -1.12f + 0.62f * (float)k, -22.0f, 12.0f, 5, ink, gray);
        AddHatch(engine, s, 11.6f, 13.4f, -30.0f, 10.0f, 0.028f, 8);
        body.transform = MatrixIdentity();
        for (int k = 0; k < 2; k++) {
            Vector3 at = { s * (2.12f + 1.76f * (float)k), -2.16f, 16.0f };
            AddNozzle(at, 0.80f, 0.72f, 1.30f, 18);
            SetPaint(&body, darkSteel, 0.7f);       // The cone in the middle of the nozzle.
            AddTube(&body, (Vector3){ at.x, at.y, at.z + 0.30f }, (Vector3){ at.x, at.y, at.z + 1.62f }, 0.46f, 0.10f, 20, true);
            if (model->exhaustCount < MAX_EXHAUSTS) model->exhausts[model->exhaustCount++] = (Vector3){ at.x, at.y, at.z + 1.5f };
        }
        AddBogie(model, (Bogie){ { s * 3.05f, -2.75f, 2.10f }, { s * 3.05f, -4.84f, 2.35f }, 0.46f, 0.30f, 2, 4, 1.12f, { 1, 0, 0 }, 86.0f, gray });
        AddWell(model, engine, 0.30f, 3.40f, 250.0f, 290.0f);
        AddLandingLight((Vector3){ s * 1.55f, -1.18f, -14.6f }, 0.14f);
        // The mustache: small wings behind the cockpit that open to land and fold back for the cruise.
        Vector3 pivot = { s * 1.18f, 1.10f, -27.40f };
        const float fold = s * 84.0f;
        Wing canard = { { s * 1.18f, 1.10f, -28.0f }, { s * 5.05f, 0.42f, -27.75f }, 1.20f, 0.98f, 0.085f, { 0, 1, 0 }, 0.0f, 0.0f };
        BeginMovingPart(pivot);
        body.transform = MatrixMultiply(body.transform, MatrixRotateY(-fold * DEG2RAD));
        SetPaint(&body, gray, 0.5f);
        AddWing(&body, &canard, 1.0f);
        AddSkinLines(&canard, 4, 0.92f, 12, seam, screw, 0.020f);
        SetPaint(&body, darkSteel, 0.4f);
        for (int face = -1; face <= 1; face += 2) {       // Slots in front and behind.
            AddWingSeam(&body, &canard, (float)face, 0.02f, 0.14f, 0.98f, 0.14f, 0.035f);
            AddWingSeam(&body, &canard, (float)face, 0.02f, 0.70f, 0.98f, 0.70f, 0.035f);
        }
        EndMovingPart(model, PART_NOSE, pivot, (Vector3){ 0, 1, 0 }, fold);
        // The bulge where they fold.
        SetPaint(&body, ivory, 0.5f);
        AddEllipsoid(&body, (Vector3){ s * 0.95f, 1.12f, -25.6f }, (Vector3){ 0.42f, 0.46f, 2.5f }, 12, 20);
    }
    Wing fin = { { 0.0f, 1.10f, 13.4f }, { 0.0f, 9.05f, 22.3f }, 12.5f, 2.95f, 0.034f, { 1, 0, 0 }, 0.0f, 0.0f };
    SetPaint(&body, ivory, 0.5f);
    AddWing(&body, &fin, 0.82f);
    AddSkinLines(&fin, 4, 0.82f, 28, seam, screw, 0.026f);
    surfaceLines = (SurfaceLines){ 3, 0.024f, seam, 0.0f, 0.0f };
    AddFixedEdge(&fin, 0.0f, 0.135f, 0.815f);
    AddSurface(model, &fin, 0.14f, 0.55f, 0.82f, PART_RUDDER, 20.0f, ivory, 0.5f);
    AddSurface(model, &fin, 0.56f, 0.97f, 0.82f, PART_RUDDER, 20.0f, ivory, 0.5f);
    surfaceLines = (SurfaceLines){ 0 };
    for (int face = -1; face <= 1; face += 2) {
        float f = (float)face;
        SetPaint(&body, (Color){ 198, 34, 40, 255 }, 0.4f);        // The flag of the Soviet Union.
        for (int i = 0; i < 6; i++) {
            Vector3 at[4], normal = { f, 0, 0 };
            for (int k = 0; k < 4; k++) at[k] = GetWingSkin(&fin, f, k > 1 ? 0.755f : 0.655f, 0.26f + 0.075f * (float)(i + (k == 1 || k == 2 ? 1 : 0)), &normal);
            for (int k = 0; k < 4; k++) at[k].x += f * 0.012f;
            AddQuad(&body, at[0], at[1], at[2], at[3], (Vector3){ f, 0, 0 });
        }
        SetPaint(&body, aeroflot, 0.4f);
        AddWingText(&body, &fin, f, "CCCP-77115", 0.33f, f > 0.0f ? 0.76f : 0.19f, (Vector3){ 0, 0, -f }, (Vector3){ 0, 1, 0 }, 0.56f);
        for (int k = 0; k < 2; k++) {
            Vector3 normal, at = GetWingSkin(&fin, f, 0.34f + 0.42f * (float)k, 0.82f, &normal);
            SetPaint(&body, ivory, 0.5f);
            AddEllipsoid(&body, at, (Vector3){ 0.13f, 0.12f, 1.05f }, 8, 12);
        }
    }
    AddWicks(&fin, 0.20f, 0.95f, 4, 0.28f);
    // The box of the parachute, because these engines cannot push backward.
    SetPaint(&body, seam, 0.3f);
    AddDoor(whole, 1.0f, 20.6f, 22.6f, -88.0f, -50.0f, 0.030f);
    AddDoor(whole, -1.0f, 20.6f, 22.6f, -88.0f, -50.0f, 0.030f);
    AddAntenna((Vector3){ 0, 1.70f, -24.6f }, 0.50f, 0.46f, ivory);
    AddAntenna((Vector3){ 0, 1.76f, -13.0f }, 0.34f, 0.44f, ivory);
    AddAntenna((Vector3){ 0, -1.72f, -12.0f }, -0.34f, 0.44f, ivory);
    AddBeacon((Vector3){ 0, 1.80f, -5.0f }, 0.09f);
    AddBeacon((Vector3){ 0, -1.78f, -9.5f }, 0.09f);
    AddWell(model, whole, -19.6f, -16.2f, 256.0f, 284.0f);
    AddRetractableLeg(model, (Leg){ { 0, -1.45f, -17.2f }, { 0, -4.88f, -17.4f }, 0.42f, 0.27f, 2, { 1, 0, 0 }, 86.0f, ivory, rubber });
    AddLights(model, (Vector3){ 14.45f, -2.05f, 14.6f }, (Vector3){ 0.0f, 0.32f, 27.35f }, 0.07f);
    SetWheels(model, (Vector3){ 0, -5.30f, -17.4f }, (Vector3){ 3.05f, -5.30f, 2.35f });
}
