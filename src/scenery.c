#include "scenery.h"

#include <math.h>
#include <stdlib.h>

#include "meshbuild.h"
#include "platform.h"
#include "terrain.h"

#define MAX_RUNWAYS 8

typedef struct ObjectModel { Mesh body, marks, moving; Vector3 pivot; } ObjectModel;
typedef struct RunwayModel { Mesh pavement, marks, lamps; int object; } RunwayModel;

static ObjectModel models[OBJECT_TYPE_COUNT];
static RunwayModel runways[MAX_RUNWAYS];
static int runwayCount;
static Mesh ringMesh, domeMesh, floorMesh;
static MeshBuilder body, marks, moving;

static const Color concrete = { 150, 148, 142, 255 }, asphalt = { 56, 57, 61, 255 }, white = { 232, 230, 224, 255 };
static const Color hullGray = { 118, 126, 134, 255 }, deckGray = { 70, 74, 80, 255 }, darkGlass = { 34, 48, 60, 255 };
static const Color yellow = { 236, 188, 62, 255 }, warmLamp = { 255, 214, 150, 255 }, red = { 198, 52, 44, 255 };

// --- Flat paint on the ground ----------------------------------------------

static void AddPatch(MeshBuilder *builder, float x0, float z0, float x1, float z1, float y) {
    AddQuad(builder, (Vector3){ x0, y, z0 }, (Vector3){ x0, y, z1 }, (Vector3){ x1, y, z1 }, (Vector3){ x1, y, z0 }, (Vector3){ 0, 1, 0 });
}

static void AddStroke(MeshBuilder *builder, Vector2 a, Vector2 b, float width, float y) {
    Vector2 d = Vector2Scale(Vector2Normalize(Vector2Subtract(b, a)), width * 0.5f), n = { -d.y, d.x };
    AddQuad(builder, (Vector3){ a.x + n.x, y, a.y + n.y }, (Vector3){ b.x + n.x, y, b.y + n.y }, (Vector3){ b.x - n.x, y, b.y - n.y }, (Vector3){ a.x - n.x, y, a.y - n.y }, (Vector3){ 0, 1, 0 });
}

static void AddCircleLine(MeshBuilder *builder, Vector2 center, float radius, float width, float y) {
    const int segments = 48;
    for (int i = 0; i < segments; i++) {
        float a = (float)i / (float)segments * 2.0f * PI, b = (float)(i + 1) / (float)segments * 2.0f * PI;
        AddStroke(builder, (Vector2){ center.x + cosf(a) * radius, center.y + sinf(a) * radius }, (Vector2){ center.x + cosf(b) * radius, center.y + sinf(b) * radius }, width, y);
    }
}

static void AddLetterH(MeshBuilder *builder, Vector2 center, float size, float width, float y) {
    float x = size * 0.33f, z = size * 0.5f;
    AddPatch(builder, center.x - x - width * 0.5f, center.y - z, center.x - x + width * 0.5f, center.y + z, y);
    AddPatch(builder, center.x + x - width * 0.5f, center.y - z, center.x + x + width * 0.5f, center.y + z, y);
    AddPatch(builder, center.x - x, center.y - width * 0.5f, center.x + x, center.y + width * 0.5f, y);
}

// Runway numbers painted with seven-segment strokes.
static void AddDigit(MeshBuilder *builder, int digit, float x, float z, float size, float direction) {
    static const unsigned char segments[10] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
    static const float lines[7][4] = { { 0, 2, 1, 2 }, { 1, 2, 1, 1 }, { 1, 1, 1, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, { 0, 1, 0, 2 }, { 0, 1, 1, 1 } };
    for (int s = 0; s < 7; s++) {
        if ((segments[digit] >> s & 1) == 0) continue;
        Vector2 a = { x + direction * (lines[s][0] - 0.5f) * size, z - direction * lines[s][1] * size };
        Vector2 b = { x + direction * (lines[s][2] - 0.5f) * size, z - direction * lines[s][3] * size };
        AddStroke(builder, a, b, size * 0.26f, 0.0f);
    }
}

static void BuildRunway(RunwayModel *model, const WorldObject *object) {
    float hw = object->width * 0.5f, hl = object->length * 0.5f;
    SetPaint(&body, asphalt, 0.25f);
    AddPatch(&body, -hw, -hl, hw, hl, 0.0f);
    bool main = object->length > 1500.0f;
    if (main) {     // Taxiway and apron on the side of the hangars.
        SetPaint(&body, (Color){ 84, 85, 87, 255 }, 0.2f);
        AddPatch(&body, hw + 34.0f, -hl * 0.55f, hw + 52.0f, hl * 0.55f, -0.02f);
        AddPatch(&body, hw, -hl * 0.55f, hw + 34.0f, -hl * 0.55f + 20.0f, -0.02f);
        AddPatch(&body, hw, hl * 0.55f - 20.0f, hw + 34.0f, hl * 0.55f, -0.02f);
        AddPatch(&body, hw + 52.0f, -230.0f, hw + 128.0f, 190.0f, -0.02f);
    }
    model->pavement = UploadBuilder(&body);

    SetPaint(&marks, white, 0.15f);
    AddPatch(&marks, -hw + 1.0f, -hl, -hw + 1.9f, hl, 0.0f);
    AddPatch(&marks, hw - 1.9f, -hl, hw - 1.0f, hl, 0.0f);
    for (float z = -hl + 150.0f; z < hl - 150.0f; z += 60.0f) AddPatch(&marks, -0.45f, z, 0.45f, z + 30.0f, 0.0f);
    int number = (int)roundf(fmodf(360.0f - object->yaw, 360.0f) / 10.0f);
    if (number == 0) number = 36;
    for (int end = 0; end < 2; end++) {
        float s = end == 0 ? 1.0f : -1.0f;      // The +Z end is used when flying toward -Z.
        for (int i = 0; i < 6; i++) {
            float x = 3.0f + (float)i * (hw - 5.0f) / 6.0f;
            float w = (hw - 5.0f) / 6.0f * 0.55f;
            for (int side = -1; side <= 1; side += 2) {
                float x0 = (float)side * x, x1 = (float)side * (x + w);
                AddPatch(&marks, fminf(x0, x1), fminf(s * (hl - 8.0f), s * (hl - 42.0f)), fmaxf(x0, x1), fmaxf(s * (hl - 8.0f), s * (hl - 42.0f)), 0.0f);
            }
        }
        int shown = end == 0 ? number : (number + 18 - 1) % 36 + 1;
        AddDigit(&marks, shown / 10, s * -4.0f, s * (hl - 56.0f), 5.0f, s);
        AddDigit(&marks, shown % 10, s * 4.0f, s * (hl - 56.0f), 5.0f, s);
        for (int side = -1; side <= 1; side += 2) {
            float x = (float)side * 9.0f;
            float z0 = s * (hl - 300.0f), z1 = s * (hl - 348.0f);
            AddPatch(&marks, x - 3.0f, fminf(z0, z1), x + 3.0f, fmaxf(z0, z1), 0.0f);
        }
    }
    if (main) {
        SetPaint(&marks, yellow, 0.15f);
        AddPatch(&marks, hw + 42.6f, -hl * 0.55f + 10.0f, hw + 43.4f, hl * 0.55f - 10.0f, 0.0f);
    }
    model->marks = UploadBuilder(&marks);

    // Edge lamps every 60 m, green at the start and red at the end, plus an approach line.
    for (float z = -hl; z <= hl + 0.1f; z += 60.0f) {
        for (int side = -1; side <= 1; side += 2) {
            SetGlow(&body, warmLamp, 0.7f);
            AddBox(&body, (Vector3){ (float)side * (hw + 1.5f), 0.25f, z }, (Vector3){ 0.55f, 0.5f, 0.55f });
        }
    }
    for (int end = -1; end <= 1; end += 2) {
        for (int i = 0; i < 12; i++) {
            float x = -hw + (float)i * object->width / 11.0f;
            SetGlow(&body, (Color){ 90, 255, 140, 255 }, 0.7f);
            AddBox(&body, (Vector3){ x, 0.2f, (float)end * (hl + 3.0f) }, (Vector3){ 0.6f, 0.4f, 0.6f });
            SetGlow(&body, (Color){ 255, 70, 60, 255 }, 0.7f);
            AddBox(&body, (Vector3){ x, 0.2f, (float)end * (hl + 1.0f) }, (Vector3){ 0.6f, 0.4f, 0.6f });
        }
        for (int i = 1; i <= 8; i++) {
            SetGlow(&body, white, 0.74f);
            AddBox(&body, (Vector3){ 0.0f, 0.3f, (float)end * (hl + 10.0f + (float)i * 28.0f) }, (Vector3){ i == 5 ? 14.0f : 3.4f, 0.4f, 0.5f });
        }
        // Approach slope lights: white above, red below.
        for (int i = 0; i < 4; i++) {
            SetGlow(&body, i < 2 ? white : (Color){ 255, 60, 50, 255 }, 1.0f);
            AddBox(&body, (Vector3){ (float)-end * (hw + 12.0f + (float)i * 5.0f), 0.5f, (float)end * (hl - 320.0f) }, (Vector3){ 1.3f, 0.8f, 1.0f });
        }
    }
    model->lamps = UploadBuilder(&body);
}

// --- Buildings -------------------------------------------------------------

static void BuildHelipad(void) {       // Diameter 1, scaled when drawn.
    SetPaint(&body, asphalt, 0.2f);
    AddDisc(&body, (Vector3){ 0, 0, 0 }, (Vector3){ 0, 1, 0 }, 0.5f, 40);
    SetPaint(&marks, white, 0.2f);
    AddCircleLine(&marks, (Vector2){ 0, 0 }, 0.46f, 0.03f, 0.0f);
    SetPaint(&marks, yellow, 0.2f);
    AddLetterH(&marks, (Vector2){ 0, 0 }, 0.42f, 0.07f, 0.0f);
    for (int i = 0; i < 12; i++) {
        float a = (float)i / 12.0f * 2.0f * PI;
        SetGlow(&moving, (Color){ 120, 255, 160, 255 }, 0.7f);
        AddBox(&moving, (Vector3){ cosf(a) * 0.5f, 0.008f, sinf(a) * 0.5f }, (Vector3){ 0.02f, 0.016f, 0.02f });
    }
}

static void AddWindowBand(MeshBuilder *builder, float half, float y, float height, int count, float glow) {
    for (int side = 0; side < 4; side++) {
        for (int i = 0; i < count; i++) {
            float w = 2.0f * half / (float)count, u = -half + w * ((float)i + 0.5f);
            bool isOn = Hash01(i + side * 40, (int)(y * 10.0f), 5U) > 0.45f;
            builder->paint = (Paint){ isOn ? warmLamp : darkGlass, 0.9f, isOn ? glow : 0.0f };
            if (isOn) builder->paint.color = (Color){ 120, 140, 150, 255 };
            float a = u - w * 0.36f, b = u + w * 0.36f, out = half + 0.05f;
            Vector3 p[4], n;
            for (int k = 0; k < 4; k++) {
                float across = (k == 0 || k == 3) ? a : b, up = k < 2 ? y : y + height;
                p[k] = side == 0 ? (Vector3){ across, up, out } : side == 1 ? (Vector3){ across, up, -out } : side == 2 ? (Vector3){ out, up, across } : (Vector3){ -out, up, across };
            }
            n = side == 0 ? (Vector3){ 0, 0, 1 } : side == 1 ? (Vector3){ 0, 0, -1 } : side == 2 ? (Vector3){ 1, 0, 0 } : (Vector3){ -1, 0, 0 };
            AddQuad(builder, p[0], p[1], p[2], p[3], n);
        }
    }
}

static void BuildHospital(void) {
    SetPaint(&body, (Color){ 214, 212, 204, 255 }, 0.2f);
    AddBox(&body, (Vector3){ 0, 7.0f, 0 }, (Vector3){ 32.0f, 14.0f, 32.0f });
    SetPaint(&body, concrete, 0.2f);
    AddBox(&body, (Vector3){ 0, 0.6f, 21.0f }, (Vector3){ 46.0f, 1.2f, 10.0f });
    SetPaint(&body, (Color){ 176, 176, 172, 255 }, 0.2f);
    AddBox(&body, (Vector3){ 22.0f, 4.0f, 0 }, (Vector3){ 14.0f, 8.0f, 24.0f });
    for (int f = 0; f < 4; f++) AddWindowBand(&body, 16.0f, 2.0f + 3.2f * (float)f, 1.7f, 10, 0.6f);
    SetPaint(&body, red, 0.3f);
    AddBox(&body, (Vector3){ 0, 12.4f, 16.1f }, (Vector3){ 1.0f, 3.0f, 0.3f });
    AddBox(&body, (Vector3){ 0, 12.4f, 16.1f }, (Vector3){ 3.0f, 1.0f, 0.3f });
    for (int i = 0; i < 4; i++) {       // Pillars under the pad.
        SetPaint(&body, concrete, 0.2f);
        AddBox(&body, (Vector3){ i % 2 == 0 ? -9.0f : 9.0f, 14.8f, i < 2 ? -9.0f : 9.0f }, (Vector3){ 1.2f, 1.8f, 1.2f });
    }
    SetPaint(&body, (Color){ 96, 100, 104, 255 }, 0.25f);
    AddTube(&body, (Vector3){ 0, 15.4f, 0 }, (Vector3){ 0, 16.0f, 0 }, 14.0f, 14.0f, 36, true);
    SetPaint(&marks, white, 0.2f);
    AddCircleLine(&marks, (Vector2){ 0, 0 }, 12.6f, 0.7f, 16.0f);
    SetPaint(&marks, red, 0.2f);
    AddLetterH(&marks, (Vector2){ 0, 0 }, 11.0f, 1.8f, 16.0f);
    for (int i = 0; i < 12; i++) {
        float a = (float)i / 12.0f * 2.0f * PI;
        SetGlow(&body, (Color){ 120, 255, 160, 255 }, 0.7f);
        AddBox(&body, (Vector3){ cosf(a) * 13.8f, 16.1f, sinf(a) * 13.8f }, (Vector3){ 0.4f, 0.3f, 0.4f });
    }
}

static void BuildTower(void) {
    SetPaint(&body, (Color){ 210, 206, 196, 255 }, 0.2f);
    AddTube(&body, (Vector3){ 0, 0, 0 }, (Vector3){ 0, 24.0f, 0 }, 3.4f, 2.6f, 20, false);
    AddBox(&body, (Vector3){ 7.0f, 2.2f, 2.0f }, (Vector3){ 12.0f, 4.4f, 9.0f });
    SetPaint(&body, (Color){ 232, 118, 72, 255 }, 0.3f);
    AddTube(&body, (Vector3){ 0, 20.0f, 0 }, (Vector3){ 0, 21.4f, 0 }, 2.80f, 2.74f, 20, false);
    SetPaint(&body, concrete, 0.2f);
    AddTube(&body, (Vector3){ 0, 24.0f, 0 }, (Vector3){ 0, 26.0f, 0 }, 3.0f, 5.2f, 12, true);
    body.paint = (Paint){ (Color){ 70, 100, 118, 255 }, 1.0f, 0.35f };
    AddTube(&body, (Vector3){ 0, 26.0f, 0 }, (Vector3){ 0, 29.4f, 0 }, 4.7f, 5.4f, 12, false);
    SetPaint(&body, (Color){ 60, 64, 70, 255 }, 0.3f);
    AddTube(&body, (Vector3){ 0, 29.4f, 0 }, (Vector3){ 0, 30.2f, 0 }, 5.9f, 5.6f, 12, true);
    AddTube(&body, (Vector3){ 0, 30.2f, 0 }, (Vector3){ 0, 36.0f, 0 }, 0.12f, 0.06f, 6, false);
    SetGlow(&body, (Color){ 255, 60, 50, 255 }, 1.0f);
    AddEllipsoid(&body, (Vector3){ 0, 36.0f, 0 }, (Vector3){ 0.3f, 0.3f, 0.3f }, 6, 8);
}

static void BuildHangar(void) {
    const int segments = 18;
    for (int i = 0; i < segments; i++) {        // Arched roof.
        float a = (float)i / (float)segments * PI, b = (float)(i + 1) / (float)segments * PI;
        Vector3 p = { cosf(a) * 20.0f, sinf(a) * 12.5f, 0 }, q = { cosf(b) * 20.0f, sinf(b) * 12.5f, 0 };
        SetPaint(&body, i % 2 == 0 ? (Color){ 172, 178, 182, 255 } : (Color){ 158, 164, 170, 255 }, 0.45f);
        AddQuad(&body, (Vector3){ p.x, p.y, -18 }, (Vector3){ p.x, p.y, 18 }, (Vector3){ q.x, q.y, 18 }, (Vector3){ q.x, q.y, -18 }, (Vector3){ p.x + q.x, p.y + q.y, 0 });
        for (int end = -1; end <= 1; end += 2) {
            SetPaint(&body, (Color){ 196, 192, 182, 255 }, 0.2f);
            Vector3 c = { 0, 0, (float)end * 17.5f };
            AddTriangle(&body, c, (Vector3){ p.x, p.y, c.z }, (Vector3){ q.x, q.y, c.z }, (Vector3){ 0, 0, (float)end }, (Vector3){ 0, 0, (float)end }, (Vector3){ 0, 0, (float)end });
        }
    }
    for (int end = -1; end <= 1; end += 2) {
        for (int i = 0; i < 6; i++) {
            SetPaint(&body, i % 2 == 0 ? (Color){ 74, 92, 108, 255 } : (Color){ 84, 102, 118, 255 }, 0.35f);
            AddBox(&body, (Vector3){ -12.5f + 5.0f * (float)i, 4.0f, (float)end * 17.6f }, (Vector3){ 4.9f, 8.0f, 0.3f });
        }
    }
}

static void BuildHouse(void) {
    SetPaint(&body, (Color){ 226, 216, 194, 255 }, 0.15f);
    AddBox(&body, (Vector3){ 0, 2.6f, 0 }, (Vector3){ 11.0f, 5.2f, 8.0f });
    SetPaint(&body, (Color){ 156, 74, 52, 255 }, 0.2f);
    Vector3 a = { -6.2f, 5.0f, 4.8f }, b = { 6.2f, 5.0f, 4.8f }, c = { 6.2f, 8.4f, 0 }, d = { -6.2f, 8.4f, 0 }, e = { -6.2f, 5.0f, -4.8f }, f = { 6.2f, 5.0f, -4.8f };
    AddQuad(&body, a, b, c, d, (Vector3){ 0, 1, 1 });
    AddQuad(&body, e, f, c, d, (Vector3){ 0, 1, -1 });
    SetPaint(&body, (Color){ 226, 216, 194, 255 }, 0.15f);
    for (int side = -1; side <= 1; side += 2) {
        Vector3 n = { (float)side, 0, 0 };
        float x = (float)side * 5.5f;
        AddTriangle(&body, (Vector3){ x, 5.2f, 4.0f }, (Vector3){ x, 5.2f, -4.0f }, (Vector3){ x, 8.0f, 0 }, n, n, n);
    }
    SetPaint(&body, (Color){ 140, 100, 80, 255 }, 0.15f);
    AddBox(&body, (Vector3){ 3.0f, 8.0f, -1.6f }, (Vector3){ 1.0f, 2.4f, 1.0f });
    for (int i = 0; i < 4; i++) {
        body.paint = (Paint){ (Color){ 255, 214, 150, 255 }, 0.8f, 0.5f };
        body.paint.color = (Color){ 110, 128, 138, 255 };
        for (int side = -1; side <= 1; side += 2) {
            if (i == 1 && side == 1) continue;
            AddBox(&body, (Vector3){ -3.9f + 2.6f * (float)i, 2.8f, (float)side * 4.0f }, (Vector3){ 1.2f, 1.4f, 0.12f });
        }
    }
    SetPaint(&body, (Color){ 92, 62, 44, 255 }, 0.2f);
    AddBox(&body, (Vector3){ -1.3f, 1.2f, 4.0f }, (Vector3){ 1.2f, 2.4f, 0.14f });
}

static void BuildRadar(void) {
    SetPaint(&body, concrete, 0.2f);
    AddBox(&body, (Vector3){ 0, 1.6f, 0 }, (Vector3){ 8.0f, 3.2f, 8.0f });
    for (int i = 0; i < 4; i++) {
        float x = i % 2 == 0 ? -1.0f : 1.0f, z = i < 2 ? -1.0f : 1.0f;
        SetPaint(&body, i % 2 == 0 ? red : white, 0.3f);
        AddTube(&body, (Vector3){ x * 2.6f, 3.2f, z * 2.6f }, (Vector3){ x * 1.0f, 12.0f, z * 1.0f }, 0.16f, 0.16f, 6, false);
    }
    SetPaint(&body, (Color){ 120, 124, 130, 255 }, 0.4f);
    AddTube(&body, (Vector3){ 0, 12.0f, 0 }, (Vector3){ 0, 13.0f, 0 }, 1.6f, 1.3f, 16, true);
    // The dish turns around the mast.
    SetPaint(&moving, (Color){ 218, 216, 208, 255 }, 0.35f);
    const int columns = 10, rows = 4;
    for (int j = 0; j < rows; j++) {
        for (int i = 0; i < columns; i++) {
            Vector3 p[4];
            for (int k = 0; k < 4; k++) {
                float u = ((float)(i + (k == 1 || k == 2)) / (float)columns - 0.5f) * 2.0f, v = (float)(j + (k > 1)) / (float)rows;
                p[k] = (Vector3){ u * 4.4f, 0.6f + v * 3.6f, 1.2f - 1.4f * (1.0f - u * u) + 0.5f * (v - 0.5f) * (v - 0.5f) };
            }
            AddQuad(&moving, p[0], p[1], p[2], p[3], (Vector3){ 0, 0, 1 });
        }
    }
    SetPaint(&moving, (Color){ 120, 124, 130, 255 }, 0.4f);
    AddTube(&moving, (Vector3){ 0, 0, 0 }, (Vector3){ 0, 1.0f, 0 }, 0.5f, 0.5f, 12, true);
    AddTube(&moving, (Vector3){ 0, 0.8f, 0 }, (Vector3){ 0, 2.2f, 3.0f }, 0.10f, 0.10f, 6, false);
    AddBox(&moving, (Vector3){ 0, 2.2f, 3.0f }, (Vector3){ 0.8f, 0.4f, 0.4f });
    models[OBJECT_RADAR].pivot = (Vector3){ 0, 13.0f, 0 };
}

static void BuildWindsock(void) {
    SetPaint(&body, white, 0.4f);
    AddTube(&body, (Vector3){ 0, 0, 0 }, (Vector3){ 0, 6.6f, 0 }, 0.11f, 0.07f, 8, true);
    for (int i = 0; i < 5; i++) {       // The sock streams toward +Z.
        float t0 = (float)i / 5.0f, t1 = (float)(i + 1) / 5.0f;
        SetPaint(&moving, i % 2 == 0 ? (Color){ 255, 106, 61, 255 } : white, 0.1f);
        AddTube(&moving, (Vector3){ 0, -0.9f * t0 * t0, 0.1f + 3.4f * t0 }, (Vector3){ 0, -0.9f * t1 * t1, 0.1f + 3.4f * t1 }, Lerp(0.48f, 0.24f, t0), Lerp(0.48f, 0.24f, t1), 12, false);
    }
    models[OBJECT_WINDSOCK].pivot = (Vector3){ 0, 6.3f, 0 };
}

static void BuildClimber(void) {
    SetPaint(&body, (Color){ 255, 106, 61, 255 }, 0.2f);
    AddEllipsoid(&body, (Vector3){ 0, 1.15f, 0 }, (Vector3){ 0.28f, 0.40f, 0.20f }, 8, 12);
    SetPaint(&body, (Color){ 40, 48, 70, 255 }, 0.2f);
    AddTube(&body, (Vector3){ -0.12f, 0.85f, 0 }, (Vector3){ -0.15f, 0.0f, 0 }, 0.10f, 0.09f, 8, true);
    AddTube(&body, (Vector3){ 0.12f, 0.85f, 0 }, (Vector3){ 0.15f, 0.0f, 0 }, 0.10f, 0.09f, 8, true);
    SetPaint(&body, (Color){ 224, 178, 146, 255 }, 0.2f);
    AddEllipsoid(&body, (Vector3){ 0, 1.68f, 0 }, (Vector3){ 0.13f, 0.16f, 0.14f }, 8, 10);
    SetPaint(&body, red, 0.4f);
    AddEllipsoid(&body, (Vector3){ 0, 1.76f, 0 }, (Vector3){ 0.16f, 0.12f, 0.17f }, 6, 10);
    // Emergency blanket and an orange tent.
    SetPaint(&body, (Color){ 244, 196, 80, 255 }, 0.7f);
    AddPatch(&body, -3.4f, -1.6f, -1.4f, 0.4f, 0.12f);
    SetPaint(&body, (Color){ 255, 106, 61, 255 }, 0.2f);
    AddEllipsoid(&body, (Vector3){ 3.4f, 0.0f, -1.0f }, (Vector3){ 1.7f, 1.35f, 1.3f }, 10, 14);
    SetPaint(&moving, (Color){ 255, 106, 61, 255 }, 0.2f);      // The waving arm.
    AddTube(&moving, (Vector3){ 0, 0, 0 }, (Vector3){ 0.18f, 0.62f, 0 }, 0.08f, 0.06f, 8, true);
    models[OBJECT_CLIMBER].pivot = (Vector3){ 0.24f, 1.38f, 0 };
}

static void BuildRaft(void) {
    SetPaint(&body, (Color){ 255, 106, 40, 255 }, 0.35f);
    AddRing(&body, (Vector3){ 0, 0.25f, 0 }, (Vector3){ 0, 1, 0 }, 2.0f, 0.42f, 28, 10);
    SetPaint(&body, (Color){ 40, 44, 52, 255 }, 0.2f);
    AddDisc(&body, (Vector3){ 0, 0.22f, 0 }, (Vector3){ 0, 1, 0 }, 1.8f, 20);
    SetPaint(&body, (Color){ 250, 214, 60, 255 }, 0.3f);        // A canopy over one half.
    AddEllipsoid(&body, (Vector3){ -0.75f, 0.4f, 0 }, (Vector3){ 1.1f, 1.35f, 1.75f }, 10, 16);
    // The person kneels at the open side.
    SetPaint(&moving, (Color){ 230, 60, 40, 255 }, 0.2f);
    AddEllipsoid(&moving, (Vector3){ 0, 0.55f, 0 }, (Vector3){ 0.27f, 0.42f, 0.22f }, 8, 12);
    AddTube(&moving, (Vector3){ 0, 0.75f, 0.2f }, (Vector3){ 0.1f, 1.45f, 0.45f }, 0.08f, 0.06f, 8, true);
    AddTube(&moving, (Vector3){ 0, 0.75f, -0.2f }, (Vector3){ 0.1f, 1.45f, -0.45f }, 0.08f, 0.06f, 8, true);
    SetPaint(&moving, (Color){ 224, 178, 146, 255 }, 0.2f);
    AddEllipsoid(&moving, (Vector3){ 0, 1.12f, 0 }, (Vector3){ 0.13f, 0.16f, 0.14f }, 8, 10);
    models[OBJECT_RAFT].pivot = (Vector3){ 1.0f, 0.25f, 0 };
}

// The flames are particles. This is what they leave on the ground.
static void BuildFire(void) {
    for (int i = 0; i < 9; i++) {
        float a = (float)i * 2.4f, r = 3.0f + 1.7f * (float)i;
        SetPaint(&body, i % 2 == 0 ? (Color){ 34, 30, 28, 255 } : (Color){ 52, 44, 38, 255 }, 0.05f);
        Vector3 foot = { cosf(a) * r, -0.5f, sinf(a) * r };
        AddTube(&body, foot, (Vector3){ foot.x + cosf(a * 3.0f), 3.0f + (float)(i % 4), foot.z + sinf(a * 3.0f) }, 0.28f, 0.08f, 6, true);
        SetGlow(&body, (Color){ 255, 110, 30, 255 }, 0.9f);
        AddEllipsoid(&body, (Vector3){ foot.x * 0.8f, 0.1f, foot.z * 0.8f }, (Vector3){ 1.0f, 0.35f, 0.7f }, 5, 8);
    }
}

// Three legs, a platform for the crew, and a cup on top that holds the nose.
static void BuildMast(void) {
    enum { FLOORS = 9 };
    const float top = MAST_HEIGHT - 4.0f;
    for (int i = 0; i < FLOORS; i++) {
        float low = (float)i / (float)FLOORS, high = (float)(i + 1) / (float)FLOORS, r0 = Lerp(8.0f, 1.5f, low), r1 = Lerp(8.0f, 1.5f, high);
        SetPaint(&body, i % 2 == 0 ? red : white, 0.3f);
        for (int leg = 0; leg < 3; leg++) {
            float a = (float)leg * 2.0f * PI / 3.0f, b = a + 2.0f * PI / 3.0f;
            Vector3 from = { cosf(a) * r0, low * top, sinf(a) * r0 }, to = { cosf(a) * r1, high * top, sinf(a) * r1 }, side = { cosf(b) * r1, high * top, sinf(b) * r1 };
            AddTube(&body, from, to, 0.26f, 0.24f, 6, false);
            AddTube(&body, from, side, 0.10f, 0.10f, 5, false);
            AddTube(&body, to, side, 0.10f, 0.10f, 5, false);
        }
    }
    SetPaint(&body, concrete, 0.2f);
    for (int leg = 0; leg < 3; leg++) AddBox(&body, (Vector3){ cosf((float)leg * 2.0f * PI / 3.0f) * 8.0f, 0.3f, sinf((float)leg * 2.0f * PI / 3.0f) * 8.0f }, (Vector3){ 2.6f, 1.4f, 2.6f });
    SetPaint(&body, (Color){ 92, 98, 106, 255 }, 0.4f);
    AddTube(&body, (Vector3){ 0, top - 5.0f, 0 }, (Vector3){ 0, top - 4.6f, 0 }, 3.4f, 3.4f, 16, true);
    AddRing(&body, (Vector3){ 0, top - 3.6f, 0 }, (Vector3){ 0, 1, 0 }, 3.3f, 0.05f, 24, 5);
    AddTube(&body, (Vector3){ 0, top - 5.0f, 0 }, (Vector3){ 0, MAST_HEIGHT - 1.2f, 0 }, 0.8f, 0.5f, 12, true);
    AddTube(&body, (Vector3){ 0, MAST_HEIGHT - 1.2f, 0 }, (Vector3){ 0, MAST_HEIGHT, 0 }, 0.5f, 1.2f, 14, true);
    for (int i = 0; i < 3; i++) {
        float a = ((float)i + 0.5f) * 2.0f * PI / 3.0f;
        SetGlow(&body, (Color){ 255, 60, 50, 255 }, 1.0f);
        AddEllipsoid(&body, (Vector3){ cosf(a) * 3.3f, top - 3.3f, sinf(a) * 3.3f }, (Vector3){ 0.25f, 0.25f, 0.25f }, 6, 8);
    }
}

static void BuildParcel(void) {
    SetPaint(&body, (Color){ 170, 128, 78, 255 }, 0.1f);
    AddBox(&body, (Vector3){ 0, 0.8f, 0 }, (Vector3){ 1.8f, 1.6f, 1.8f });
    SetPaint(&body, white, 0.2f);
    AddBox(&body, (Vector3){ 0, 0.8f, 0 }, (Vector3){ 0.24f, 1.64f, 1.84f });
    AddBox(&body, (Vector3){ 0, 0.8f, 0 }, (Vector3){ 1.84f, 1.64f, 0.24f });
    const int gores = 12;
    for (int i = 0; i < gores; i++) {       // Only while it falls.
        float a = (float)i / (float)gores * 2.0f * PI, b = (float)(i + 1) / (float)gores * 2.0f * PI;
        SetPaint(&moving, i % 2 == 0 ? (Color){ 255, 112, 50, 255 } : white, 0.1f);
        for (int j = 0; j < 4; j++) {
            float e0 = (float)j / 4.0f * PI * 0.5f, e1 = (float)(j + 1) / 4.0f * PI * 0.5f;
            Vector3 p[4] = { { cosf(a) * cosf(e0) * 4.4f, 7.0f + sinf(e0) * 2.6f, sinf(a) * cosf(e0) * 4.4f }, { cosf(b) * cosf(e0) * 4.4f, 7.0f + sinf(e0) * 2.6f, sinf(b) * cosf(e0) * 4.4f },
                             { cosf(b) * cosf(e1) * 4.4f, 7.0f + sinf(e1) * 2.6f, sinf(b) * cosf(e1) * 4.4f }, { cosf(a) * cosf(e1) * 4.4f, 7.0f + sinf(e1) * 2.6f, sinf(a) * cosf(e1) * 4.4f } };
            AddQuad(&moving, p[0], p[1], p[2], p[3], (Vector3){ p[0].x, 2.0f, p[0].z });
        }
        SetPaint(&moving, (Color){ 70, 66, 60, 255 }, 0.1f);
        AddTube(&moving, (Vector3){ 0, 1.6f, 0 }, (Vector3){ cosf(a) * 4.4f, 7.0f, sinf(a) * 4.4f }, 0.03f, 0.03f, 3, false);
    }
}

// The boom of a tanker, one meter long. The airplane itself is a model of the game.
static void BuildBoom(void) {
    SetPaint(&body, (Color){ 206, 210, 214, 255 }, 0.4f);
    AddTube(&body, (Vector3){ 0, 0, 0 }, (Vector3){ 0, 0, 0.62f }, 0.45f, 0.40f, 12, true);
    SetPaint(&body, (Color){ 250, 206, 70, 255 }, 0.4f);
    AddTube(&body, (Vector3){ 0, 0, 0.62f }, (Vector3){ 0, 0, 1.0f }, 0.20f, 0.16f, 10, true);
    SetPaint(&body, (Color){ 120, 126, 134, 255 }, 0.4f);
    AddBox(&body, (Vector3){ -1.1f, 0.6f, 0.52f }, (Vector3){ 2.2f, 0.12f, 0.05f });
    AddBox(&body, (Vector3){ 1.1f, 0.6f, 0.52f }, (Vector3){ 2.2f, 0.12f, 0.05f });
}

// --- Ships -----------------------------------------------------------------

static Paint PaintHull(Vector3 p, float angle) {
    (void)angle;
    if (p.y < 0.6f) return (Paint){ (Color){ 120, 48, 42, 255 }, 0.3f, 0.0f };
    if (p.y < 1.8f) return (Paint){ (Color){ 34, 36, 40, 255 }, 0.3f, 0.0f };
    return (Paint){ hullGray, 0.3f, 0.0f };
}

// A flat plate between an outline and a lower, narrower copy of it.
static void AddDeckPlate(const Vector2 *outline, int count, float top, float bottom, float shrink, Color topColor) {
    Vector3 center = { 0, top, 0 };
    for (int i = 0; i < count; i++) {
        Vector2 a = outline[i], b = outline[(i + 1) % count];
        Vector3 up = { 0, 1, 0 };
        SetPaint(&body, topColor, 0.2f);
        AddTriangle(&body, center, (Vector3){ a.x, top, a.y }, (Vector3){ b.x, top, b.y }, up, up, up);
        SetPaint(&body, hullGray, 0.3f);
        Vector3 outward = { (a.x + b.x) * 0.5f, 0, (a.y + b.y) * 0.05f };
        AddQuad(&body, (Vector3){ a.x, top, a.y }, (Vector3){ b.x, top, b.y }, (Vector3){ b.x * shrink, bottom, b.y * 0.985f }, (Vector3){ a.x * shrink, bottom, a.y * 0.985f }, outward);
    }
}

static void BuildCarrier(void) {
    static const Section hull[] = {
        { -156.0f, 8.0f, 0.6f, 7.0f, 4.0f, 2.4f }, { -140.0f, 7.0f, 8.0f, 8.0f, 9.0f, 2.8f }, { -100.0f, 6.0f, 16.0f, 9.0f, 10.0f, 4.0f },
        { -40.0f, 5.0f, 19.5f, 10.0f, 10.0f, 6.0f }, { 90.0f, 5.0f, 19.5f, 10.0f, 10.0f, 6.0f }, { 140.0f, 6.0f, 17.0f, 9.0f, 10.0f, 5.0f }, { 156.0f, 7.0f, 15.0f, 8.0f, 9.0f, 5.0f },
    };
    AddLoft(&body, hull, COUNT_OF(hull), 32, PaintHull);
    static const Vector2 outline[] = {
        { -14.0f, -160.0f }, { 14.0f, -160.0f }, { 22.0f, -120.0f }, { 30.0f, -70.0f }, { 36.0f, -30.0f }, { 36.0f, 90.0f }, { 24.0f, 130.0f },
        { 22.0f, 160.0f }, { -22.0f, 160.0f }, { -26.0f, 130.0f }, { -36.0f, 80.0f }, { -36.0f, -40.0f }, { -24.0f, -70.0f }, { -20.0f, -120.0f },
    };
    AddDeckPlate(outline, COUNT_OF(outline), 18.0f, 12.5f, 0.72f, deckGray);
    // Island with bridge, windows, funnel and masts.
    SetPaint(&body, hullGray, 0.3f);
    AddBox(&body, (Vector3){ 30.0f, 23.0f, 12.0f }, (Vector3){ 8.0f, 10.0f, 38.0f });
    AddBox(&body, (Vector3){ 29.5f, 30.0f, 8.0f }, (Vector3){ 9.0f, 5.0f, 24.0f });
    AddBox(&body, (Vector3){ 30.0f, 34.0f, 6.0f }, (Vector3){ 6.0f, 4.0f, 14.0f });
    body.paint = (Paint){ darkGlass, 1.0f, 0.4f };
    AddBox(&body, (Vector3){ 29.5f, 31.0f, 8.0f }, (Vector3){ 9.2f, 1.5f, 24.2f });
    AddBox(&body, (Vector3){ 30.0f, 34.6f, 6.0f }, (Vector3){ 6.2f, 1.2f, 14.2f });
    SetPaint(&body, (Color){ 84, 90, 98, 255 }, 0.3f);
    AddTube(&body, (Vector3){ 30.0f, 35.0f, 4.0f }, (Vector3){ 30.0f, 48.0f, 4.0f }, 0.8f, 0.3f, 8, true);
    AddBox(&body, (Vector3){ 30.0f, 42.0f, 4.0f }, (Vector3){ 9.0f, 0.4f, 0.4f });
    AddTurnedBox(&body, (Vector3){ 30.0f, 38.5f, 11.0f }, (Vector3){ 5.0f, 3.0f, 0.5f }, 25.0f);
    AddBox(&body, (Vector3){ 30.0f, 31.0f, 25.0f }, (Vector3){ 5.0f, 9.0f, 7.0f });
    // Parked jets, reduced to their outline.
    for (int i = 0; i < 4; i++) {
        float x = 25.0f, z = 56.0f + 14.0f * (float)i;
        SetPaint(&body, (Color){ 140, 148, 156, 255 }, 0.3f);
        AddTube(&body, (Vector3){ x + 5.0f, 19.8f, z - 5.0f }, (Vector3){ x - 4.0f, 19.8f, z + 4.0f }, 0.9f, 0.6f, 10, true);
        AddQuad(&body, (Vector3){ x - 2.0f, 19.9f, z - 4.5f }, (Vector3){ x + 5.0f, 19.9f, z + 2.5f }, (Vector3){ x + 1.0f, 19.9f, z + 2.8f }, (Vector3){ x - 2.6f, 19.9f, z - 0.8f }, (Vector3){ 0, 1, 0 });
        AddQuad(&body, (Vector3){ x - 3.2f, 20.2f, z + 3.2f }, (Vector3){ x - 1.4f, 20.2f, z + 1.4f }, (Vector3){ x - 4.0f, 23.0f, z + 4.0f }, (Vector3){ x - 4.6f, 23.0f, z + 4.6f }, (Vector3){ 1, 0, 1 });
    }
    // Deck lines: center, edges, wires, catapults.
    SetPaint(&marks, white, 0.15f);
    AddPatch(&marks, -13.0f, -150.0f, -12.2f, 156.0f, 18.0f);
    AddPatch(&marks, 12.2f, -150.0f, 13.0f, 156.0f, 18.0f);
    for (int i = 0; i < 18; i++) AddPatch(&marks, -0.5f, -146.0f + 17.0f * (float)i, 0.5f, -138.0f + 17.0f * (float)i, 18.0f);
    SetPaint(&marks, yellow, 0.15f);
    for (int i = 0; i < 10; i++) AddPatch(&marks, -13.0f + 2.8f * (float)i, 148.0f, -11.8f + 2.8f * (float)i, 157.0f, 18.0f);
    SetPaint(&marks, (Color){ 30, 32, 35, 255 }, 0.3f);
    for (int i = 0; i < 4; i++) AddPatch(&marks, -15.0f, 70.0f + 14.0f * (float)i, 15.0f, 70.35f + 14.0f * (float)i, 18.0f);
    AddLetterH(&marks, (Vector2){ -24.0f, 20.0f }, 9.0f, 1.4f, 18.0f);
    for (int i = 0; i < 15; i++) {
        SetGlow(&body, warmLamp, 0.7f);
        for (int side = -1; side <= 1; side += 2) AddBox(&body, (Vector3){ (float)side * 14.0f, 18.1f, -145.0f + 21.0f * (float)i }, (Vector3){ 0.4f, 0.2f, 0.4f });
    }
    SetGlow(&body, (Color){ 120, 255, 160, 255 }, 1.0f);        // Optical landing aid.
    AddBox(&body, (Vector3){ -31.0f, 19.4f, 40.0f }, (Vector3){ 5.0f, 0.5f, 0.6f });
    SetGlow(&body, (Color){ 255, 190, 90, 255 }, 1.0f);
    AddBox(&body, (Vector3){ -31.0f, 20.2f, 40.0f }, (Vector3){ 0.8f, 0.8f, 0.7f });
}

static void BuildFrigate(void) {
    static const Section hull[] = {
        { -69.0f, 5.0f, 0.3f, 3.6f, 2.0f, 2.2f }, { -60.0f, 3.6f, 3.4f, 4.2f, 5.0f, 2.6f }, { -40.0f, 2.4f, 7.4f, 4.4f, 5.0f, 3.6f },
        { -10.0f, 1.6f, 9.0f, 4.4f, 5.0f, 5.0f }, { 28.0f, 1.4f, 9.0f, 4.4f, 5.0f, 6.0f }, { 29.0f, 1.4f, 9.3f, 5.4f, 5.0f, 8.0f }, { 66.0f, 1.4f, 8.8f, 5.4f, 5.0f, 8.0f }, { 68.0f, 1.6f, 8.4f, 5.2f, 4.6f, 8.0f },
    };
    AddLoft(&body, hull, COUNT_OF(hull), 28, PaintHull);
    SetPaint(&body, deckGray, 0.2f);
    AddBox(&body, (Vector3){ 0, 6.8f, 48.0f }, (Vector3){ 19.0f, 0.4f, 36.0f });
    SetPaint(&body, hullGray, 0.3f);
    AddBox(&body, (Vector3){ 0, 9.5f, 18.0f }, (Vector3){ 14.0f, 8.0f, 16.0f });        // Helicopter hangar.
    SetPaint(&body, (Color){ 92, 98, 106, 255 }, 0.3f);
    AddBox(&body, (Vector3){ 0, 9.2f, 26.1f }, (Vector3){ 7.0f, 6.0f, 0.3f });
    SetPaint(&body, hullGray, 0.3f);
    AddBox(&body, (Vector3){ 0, 8.5f, -8.0f }, (Vector3){ 13.0f, 7.0f, 34.0f });
    AddBox(&body, (Vector3){ 0, 13.8f, -20.0f }, (Vector3){ 12.0f, 4.6f, 10.0f });
    body.paint = (Paint){ darkGlass, 1.0f, 0.45f };
    AddBox(&body, (Vector3){ 0, 14.8f, -20.0f }, (Vector3){ 12.2f, 1.3f, 10.2f });
    SetPaint(&body, (Color){ 84, 90, 98, 255 }, 0.3f);
    AddTube(&body, (Vector3){ 0, 16.0f, -11.0f }, (Vector3){ 0, 31.0f, -11.0f }, 1.4f, 0.35f, 8, true);
    AddBox(&body, (Vector3){ 0, 24.0f, -11.0f }, (Vector3){ 8.0f, 0.35f, 0.35f });
    AddTurnedBox(&body, (Vector3){ 0, 27.5f, -11.0f }, (Vector3){ 4.4f, 1.6f, 0.4f }, 30.0f);
    AddBox(&body, (Vector3){ 0, 13.5f, 4.0f }, (Vector3){ 5.0f, 5.0f, 6.0f });
    AddTube(&body, (Vector3){ 0, 6.0f, -44.0f }, (Vector3){ 0, 8.6f, -44.0f }, 2.0f, 1.5f, 14, true);
    AddTube(&body, (Vector3){ 0, 8.0f, -45.0f }, (Vector3){ 0, 9.2f, -52.0f }, 0.22f, 0.18f, 8, true);
    SetPaint(&marks, white, 0.2f);
    AddCircleLine(&marks, (Vector2){ 0, 48.0f }, 7.6f, 0.5f, 7.0f);
    AddPatch(&marks, -9.0f, 47.8f, -7.6f, 48.2f, 7.0f);
    AddPatch(&marks, 7.6f, 47.8f, 9.0f, 48.2f, 7.0f);
    SetPaint(&marks, yellow, 0.2f);
    AddLetterH(&marks, (Vector2){ 0, 48.0f }, 6.4f, 1.0f, 7.0f);
    for (int i = 0; i < 8; i++) {
        SetGlow(&body, (Color){ 120, 255, 160, 255 }, 0.7f);
        AddBox(&body, (Vector3){ i % 2 == 0 ? -9.2f : 9.2f, 7.1f, 32.0f + 10.0f * (float)(i / 2) }, (Vector3){ 0.35f, 0.25f, 0.35f });
    }
}

// --- Loading ---------------------------------------------------------------

static void BuildMarkers(void) {
    ResetBuilder(&body);
    SetGlow(&body, WHITE, 1.0f);
    AddRing(&body, (Vector3){ 0, 0, 0 }, (Vector3){ 0, 0, 1 }, 1.0f, 0.045f, 56, 10);
    ringMesh = UploadBuilder(&body);
    ResetBuilder(&body);
    SetGlow(&body, WHITE, 1.0f);
    for (int j = 0; j < 6; j++) {       // A net of thin lines over half a sphere.
        float a0 = (float)j / 6.0f * PI * 0.5f, a1 = (float)(j + 1) / 6.0f * PI * 0.5f;
        for (int i = 0; i < 24; i++) {
            float b0 = (float)i / 24.0f * 2.0f * PI, b1 = (float)(i + 1) / 24.0f * 2.0f * PI;
            Vector3 p00 = { cosf(a0) * cosf(b0), sinf(a0), cosf(a0) * sinf(b0) }, p01 = { cosf(a0) * cosf(b1), sinf(a0), cosf(a0) * sinf(b1) };
            Vector3 p10 = { cosf(a1) * cosf(b0), sinf(a1), cosf(a1) * sinf(b0) }, p11 = { cosf(a1) * cosf(b1), sinf(a1), cosf(a1) * sinf(b1) };
            AddQuad(&body, p00, p01, Vector3Lerp(p01, p11, 0.035f), Vector3Lerp(p00, p10, 0.035f), p00);
            AddQuad(&body, p00, p10, Vector3Lerp(p10, p11, 0.03f), Vector3Lerp(p00, p01, 0.03f), p00);
        }
    }
    domeMesh = UploadBuilder(&body);
    ResetBuilder(&body);
    for (int i = 0; i < 10; i++) {      // Studio floor for the hangar screen.
        float r0 = 6.0f * (float)i, r1 = r0 + 6.0f;
        SetPaint(&body, i % 2 == 0 ? (Color){ 58, 63, 72, 255 } : (Color){ 52, 57, 66, 255 }, 0.55f);
        for (int s = 0; s < 72; s++) {
            float a = (float)s / 72.0f * 2.0f * PI, b = (float)(s + 1) / 72.0f * 2.0f * PI;
            AddQuad(&body, (Vector3){ cosf(a) * r0, 0, sinf(a) * r0 }, (Vector3){ cosf(b) * r0, 0, sinf(b) * r0 }, (Vector3){ cosf(b) * r1, 0, sinf(b) * r1 }, (Vector3){ cosf(a) * r1, 0, sinf(a) * r1 }, (Vector3){ 0, 1, 0 });
        }
    }
    floorMesh = UploadBuilder(&body);
}

void LoadScenery(void) {
    static void (*const builders[OBJECT_TYPE_COUNT])(void) = {
        [OBJECT_HELIPAD] = BuildHelipad, [OBJECT_CARRIER] = BuildCarrier, [OBJECT_FRIGATE] = BuildFrigate, [OBJECT_HOSPITAL] = BuildHospital,
        [OBJECT_TOWER] = BuildTower, [OBJECT_HANGAR] = BuildHangar, [OBJECT_WINDSOCK] = BuildWindsock, [OBJECT_RADAR] = BuildRadar,
        [OBJECT_HOUSE] = BuildHouse, [OBJECT_CLIMBER] = BuildClimber,
        [OBJECT_RAFT] = BuildRaft, [OBJECT_FIRE] = BuildFire, [OBJECT_MAST] = BuildMast, [OBJECT_PARCEL] = BuildParcel, [OBJECT_AIRPLANE] = BuildBoom,
    };
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++) {
        models[i] = (ObjectModel){ 0 };
        if (builders[i] == NULL) continue;
        ResetBuilder(&body);
        ResetBuilder(&marks);
        ResetBuilder(&moving);
        builders[i]();
        models[i].body = UploadBuilder(&body);
        models[i].marks = UploadBuilder(&marks);
        models[i].moving = UploadBuilder(&moving);
        AnswerSystem();
    }
    BuildMarkers();
}

static void UnloadRunways(void) {
    for (int i = 0; i < runwayCount; i++) {
        UnloadMesh(runways[i].pavement);
        UnloadMesh(runways[i].marks);
        UnloadMesh(runways[i].lamps);
    }
    runwayCount = 0;
}

void UnloadScenery(void) {
    UnloadRunways();
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++) {
        if (models[i].body.vertexCount > 0) UnloadMesh(models[i].body);
        if (models[i].marks.vertexCount > 0) UnloadMesh(models[i].marks);
        if (models[i].moving.vertexCount > 0) UnloadMesh(models[i].moving);
        models[i] = (ObjectModel){ 0 };
    }
    UnloadMesh(ringMesh);
    UnloadMesh(domeMesh);
    UnloadMesh(floorMesh);
    FreeBuilder(&body);
    FreeBuilder(&marks);
    FreeBuilder(&moving);
}

void PrepareScenery(const World *world) {
    UnloadRunways();
    for (int i = 0; i < world->objectCount && runwayCount < MAX_RUNWAYS; i++) {
        if (world->objects[i].type != OBJECT_RUNWAY) continue;
        ResetBuilder(&body);
        ResetBuilder(&marks);
        BuildRunway(&runways[runwayCount], &world->objects[i]);
        runways[runwayCount++].object = i;
    }
}

Matrix GetTrafficTransform(const WorldObject *airplane) {
    // It leans into its circle.
    float bank = airplane->motion == MOTION_CIRCLE ? atanf(airplane->speed * fabsf(airplane->speed) / (airplane->circleRadius * GRAVITY)) : 0.0f;
    Matrix turned = MatrixMultiply(MatrixRotateZ(bank), MatrixRotateY(airplane->heading));
    return MatrixMultiply(turned, MatrixTranslate(airplane->position.x, airplane->position.y, airplane->position.z));
}

// --- Drawing ---------------------------------------------------------------

static Matrix GetMovingPart(const World *world, const WorldObject *object, Matrix transform) {
    const ObjectModel *model = &models[object->type];
    Matrix turn = MatrixIdentity();
    if (object->type == OBJECT_RADAR) turn = MatrixRotateY(world->time * 1.1f + object->x);
    if (object->type == OBJECT_CLIMBER) turn = MatrixRotateZ(sinf(world->time * 5.0f) * 0.5f);
    if (object->type == OBJECT_RAFT) turn = MatrixRotateX(sinf(world->time * 4.0f + object->x) * 0.22f);
    if (object->type == OBJECT_WINDSOCK) {
        Vector3 wind = GetWind(world, Vector3Add(object->position, model->pivot));
        float speed = sqrtf(wind.x * wind.x + wind.z * wind.z);
        float droop = (1.0f - Saturate(speed / 9.0f)) * 1.15f + 0.05f * sinf(world->time * 4.0f);
        turn = MatrixMultiply(MatrixRotateX(droop), MatrixRotateY(atan2f(wind.x, wind.z) - object->heading));
    }
    return MatrixMultiply(MatrixMultiply(turn, MatrixTranslate(model->pivot.x, model->pivot.y, model->pivot.z)), transform);
}

static bool IsSmall(ObjectType type) {
    return type == OBJECT_HOUSE || type == OBJECT_WINDSOCK || type == OBJECT_CLIMBER || type == OBJECT_RAFT || type == OBJECT_FIRE || type == OBJECT_PARCEL;
}

void DrawObjects(const World *world, SceneryLayer layer, Vector3 camera, float range, DrawMeshFunction draw) {
    for (int i = 0; i < world->objectCount; i++) {
        const WorldObject *object = &world->objects[i];
        float size = object->type == OBJECT_RUNWAY ? object->length * 0.6f : object->type == OBJECT_CARRIER ? 180.0f : 80.0f;
        float reach = IsSmall(object->type) ? fminf(range, 5000.0f) : range;
        if (object->type == OBJECT_AIRPLANE && object->length <= 0.0f) continue;
        float distance = Vector3Distance(camera, object->position);
        if (distance > reach + size || !IsInView(object->position, size)) continue;
        const ObjectModel *model = &models[object->type];
        Matrix transform = MatrixMultiply(MatrixRotateY(object->heading), MatrixTranslate(object->position.x, object->position.y, object->position.z));
        if (object->type != OBJECT_RUNWAY && object->type != OBJECT_HELIPAD && object->type != OBJECT_CARRIER) {
            // Grows from the ground instead of appearing all at once.
            float grown = SmoothStep(reach, reach * 0.82f, distance);
            if (grown <= 0.0f) continue;
            if (grown < 1.0f) transform = MatrixMultiply(MatrixScale(grown, grown, grown), transform);
        }
        if (object->type == OBJECT_RAFT) {
            Matrix waves = MatrixMultiply(MatrixRotateX(sinf(world->time * 1.3f + object->z) * 0.09f), MatrixRotateZ(sinf(world->time * 1.7f + object->x) * 0.09f));
            transform = MatrixMultiply(MatrixMultiply(waves, MatrixTranslate(0.0f, 0.12f * sinf(world->time * 1.5f + object->x), 0.0f)), transform);
        }
        if (object->type == OBJECT_AIRPLANE) {
            Matrix boom = MatrixMultiply(MatrixScale(1.0f, 1.0f, object->length), MatrixMultiply(MatrixRotateX(0.42f), MatrixTranslate(0.0f, 1.0f, 27.0f)));
            transform = MatrixMultiply(boom, GetTrafficTransform(object));
        }
        if (object->type == OBJECT_HELIPAD) transform = MatrixMultiply(MatrixScale(object->width, object->width, object->width), transform);
        if (object->type == OBJECT_RUNWAY) {
            for (int r = 0; r < runwayCount; r++) {
                if (runways[r].object != i) continue;
                draw(layer == LAYER_PAVEMENT ? runways[r].pavement : layer == LAYER_MARKINGS ? runways[r].marks : runways[r].lamps, transform);
            }
            continue;
        }
        bool isPad = object->type == OBJECT_HELIPAD;
        if (layer == LAYER_PAVEMENT) { if (isPad) draw(model->body, transform); continue; }
        if (layer == LAYER_MARKINGS) { if (model->marks.vertexCount > 0) draw(model->marks, transform); continue; }
        if (!isPad) draw(model->body, transform);
        bool gone = object->type == OBJECT_RAFT ? object->over : object->type == OBJECT_PARCEL && object->motion == MOTION_NONE;
        if (model->moving.vertexCount > 0 && !gone) draw(model->moving, isPad ? transform : GetMovingPart(world, object, transform));
    }
}

Mesh GetRingMesh(void) { return ringMesh; }
Mesh GetDomeMesh(void) { return domeMesh; }
Mesh GetStudioFloorMesh(void) { return floorMesh; }
