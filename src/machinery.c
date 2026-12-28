#include "machinery.h"

#include <math.h>

static const Color alloy = { 168, 172, 178, 255 }, iron = { 92, 95, 100, 255 }, dark = { 46, 48, 52, 255 }, black = { 24, 25, 28, 255 };
static const Color titanium = { 142, 146, 156, 255 }, bronze = { 164, 112, 70, 255 }, burnt = { 112, 84, 78, 255 }, copper = { 190, 116, 74, 255 };
static const Color cutRed = { 206, 52, 42, 255 }, wire = { 214, 116, 44, 255 }, brass = { 206, 172, 92, 255 }, green = { 112, 128, 96, 255 }, steelGray = { 176, 180, 186, 255 }, white = { 226, 228, 230, 255 };

static Vector3 At(float x, float y, float z) { return (Vector3){ x, y, z }; }
static Vector3 Around(float angle, float radius, float z) { return (Vector3){ cosf(angle) * radius, sinf(angle) * radius, z }; }

// --- Shared shapes ---------------------------------------------------------

// A bent pipe with round elbows.
static void AddPipe(MeshBuilder *b, const Vector3 *points, int count, float radius, int sides) {
    for (int i = 0; i + 1 < count; i++) {
        AddTube(b, points[i], points[i + 1], radius, radius, sides, false);
        if (i > 0) AddEllipsoid(b, points[i], At(radius, radius, radius), 4, sides);
    }
}

static void AddBolts(MeshBuilder *b, float radius, float z, int count, float size) {
    for (int i = 0; i < count; i++) {
        Vector3 at = Around((float)i / (float)count * 2.0f * PI, radius, z);
        AddTube(b, At(at.x, at.y, z - size), At(at.x, at.y, z + size), size * 0.8f, size * 0.8f, 6, true);
    }
}

static void AddFlange(MeshBuilder *b, float radius, float z, float width, int bolts, Color color) {
    SetPaint(b, color, 0.6f);
    AddTube(b, At(0, 0, z - width * 0.5f), At(0, 0, z + width * 0.5f), radius, radius, 28, false);
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 28; i++) {
            float a0 = (float)i / 28.0f * 2.0f * PI, a1 = (float)(i + 1) / 28.0f * 2.0f * PI, at = z + width * 0.5f * (float)side;
            AddQuad(b, Around(a0, radius, at), Around(a1, radius, at), Around(a1, radius * 0.90f, at), Around(a0, radius * 0.90f, at), At(0, 0, (float)side));
        }
    }
    AddBolts(b, radius * 0.955f, z, bolts, width * 0.8f);
}

// A box with its edges cut, which looks cast and not sawn.
static void AddCasting(MeshBuilder *b, Vector3 center, Vector3 size, float cut) {
    Vector3 h = Vector3Scale(size, 0.5f);
    AddBox(b, center, At(size.x - cut * 2.0f, size.y, size.z - cut * 2.0f));
    AddBox(b, center, At(size.x, size.y - cut * 2.0f, size.z - cut * 2.0f));
    AddBox(b, center, At(size.x - cut * 2.0f, size.y - cut * 2.0f, size.z));
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sy = -1; sy <= 1; sy += 2) {
            float x = (float)sx, y = (float)sy, z = h.z - cut;
            AddQuad(b, At(center.x + x * (h.x - cut), center.y + y * h.y, center.z - z), At(center.x + x * h.x, center.y + y * (h.y - cut), center.z - z),
                    At(center.x + x * h.x, center.y + y * (h.y - cut), center.z + z), At(center.x + x * (h.x - cut), center.y + y * h.y, center.z + z), At(x, y, 0));
            AddQuad(b, At(center.x + x * (h.x - cut), center.y - (h.y - cut), center.z + y * h.z), At(center.x + x * h.x, center.y - (h.y - cut), center.z + y * z),
                    At(center.x + x * h.x, center.y + h.y - cut, center.z + y * z), At(center.x + x * (h.x - cut), center.y + h.y - cut, center.z + y * h.z), At(x, 0, y));
            AddQuad(b, At(center.x - (h.x - cut), center.y + x * (h.y - cut), center.z + y * h.z), At(center.x - (h.x - cut), center.y + x * h.y, center.z + y * z),
                    At(center.x + h.x - cut, center.y + x * h.y, center.z + y * z), At(center.x + h.x - cut, center.y + x * (h.y - cut), center.z + y * h.z), At(0, x, y));
        }
    }
}

static Matrix Move(MeshBuilder *b, Matrix local) {
    Matrix saved = b->transform;
    b->transform = MatrixMultiply(local, saved);
    return saved;
}

// --- Piston engines --------------------------------------------------------

// One cylinder with its cooling fins, lying along +X from the crankcase.
static void AddCylinder(MeshBuilder *b, float side, float z) {
    const float bore = 0.066f;
    float inner = 0.115f, outer = 0.300f;
    SetPaint(b, iron, 0.45f);
    AddTube(b, At(side * inner, 0, z), At(side * outer, 0, z), bore, bore, 16, false);
    AddTube(b, At(side * inner, 0, z), At(side * (inner + 0.018f), 0, z), bore * 1.35f, bore * 1.35f, 16, true);
    for (int i = 0; i < 9; i++) {
        float x = side * (inner + 0.032f + 0.017f * (float)i);
        AddTube(b, At(x, 0, z), At(x + side * 0.005f, 0, z), bore * 1.30f, bore * 1.30f, 16, true);
    }
    // The head, with thicker fins, and the cover of its valves.
    SetPaint(b, alloy, 0.5f);
    AddCasting(b, At(side * 0.345f, 0, z), At(0.09f, 0.16f, 0.150f), 0.018f);
    for (int i = 0; i < 6; i++) AddBox(b, At(side * 0.345f, -0.065f + 0.026f * (float)i, z), At(0.096f, 0.008f, 0.176f));
    SetPaint(b, dark, 0.7f);
    AddCasting(b, At(side * 0.418f, 0, z), At(0.050f, 0.115f, 0.135f), 0.014f);
    SetPaint(b, alloy, 0.7f);
    for (int k = 0; k < 4; k++) AddTube(b, At(side * 0.440f, k < 2 ? 0.045f : -0.045f, z + (k % 2 == 0 ? 0.055f : -0.055f)), At(side * 0.450f, k < 2 ? 0.045f : -0.045f, z + (k % 2 == 0 ? 0.055f : -0.055f)), 0.007f, 0.007f, 6, true);
    // Two tubes with the rods that open the valves.
    SetPaint(b, alloy, 0.8f);
    for (int k = -1; k <= 1; k += 2) AddTube(b, At(side * 0.11f, 0.085f, z + 0.03f * (float)k), At(side * 0.395f, 0.055f, z + 0.04f * (float)k), 0.011f, 0.011f, 8, false);
    // Spark plugs above and below.
    for (int k = -1; k <= 1; k += 2) {
        SetPaint(b, white, 0.6f);
        AddTube(b, At(side * 0.325f, (float)k * 0.075f, z - 0.045f), At(side * 0.325f, (float)k * 0.118f, z - 0.045f), 0.010f, 0.010f, 8, true);
        SetPaint(b, wire, 0.3f);
        Vector3 lead[4] = { { side * 0.325f, (float)k * 0.116f, z - 0.045f }, { side * 0.26f, (float)k * 0.135f, z - 0.02f }, { side * 0.09f, (float)k * 0.150f + 0.02f, z + 0.05f }, { side * 0.075f, 0.130f, z + 0.20f } };
        AddPipe(b, lead, 4, 0.0055f, 5);
    }
}

void AddFlatEngine(MeshBuilder *b, int cylinders) {
    const float pitch = 0.185f;
    float first = 0.20f, last = first + pitch * (float)(cylinders - 1), length = last + 0.22f;
    // Flange, shaft and the toothed wheel of the starter.
    SetPaint(b, alloy, 0.8f);
    AddTube(b, At(0, 0, 0.0f), At(0, 0, 0.016f), 0.070f, 0.070f, 20, true);
    AddBolts(b, 0.052f, -0.004f, 6, 0.008f);
    AddTube(b, At(0, 0, 0.016f), At(0, 0, 0.12f), 0.034f, 0.040f, 14, false);
    SetPaint(b, iron, 0.6f);
    AddTube(b, At(0, 0, 0.032f), At(0, 0, 0.050f), 0.150f, 0.150f, 40, true);
    for (int i = 0; i < 40; i++) {
        float a = (float)i / 40.0f * 2.0f * PI;
        AddTube(b, Around(a, 0.153f, 0.033f), Around(a, 0.153f, 0.049f), 0.006f, 0.006f, 4, true);
    }
    // The crankcase, split along the middle, and the sump below.
    SetPaint(b, alloy, 0.4f);
    AddCasting(b, At(0, 0, (0.11f + length) * 0.5f), At(0.23f, 0.23f, length - 0.11f), 0.035f);
    AddTube(b, At(0, 0, 0.09f), At(0, 0, 0.14f), 0.062f, 0.100f, 18, true);
    SetPaint(b, iron, 0.4f);
    AddBox(b, At(0, 0.118f, (0.13f + length) * 0.5f), At(0.022f, 0.014f, length - 0.17f));
    SetPaint(b, alloy, 0.8f);
    for (int i = 0; i < cylinders * 3; i++) AddTube(b, At(-0.018f, 0.121f, 0.17f + (length - 0.25f) * (float)i / (float)(cylinders * 3 - 1)), At(0.018f, 0.121f, 0.17f + (length - 0.25f) * (float)i / (float)(cylinders * 3 - 1)), 0.007f, 0.007f, 6, true);
    SetPaint(b, iron, 0.35f);
    AddCasting(b, At(0, -0.170f, (0.16f + length) * 0.5f), At(0.30f, 0.12f, length - 0.20f), 0.030f);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        for (int i = 0; i < cylinders; i++) {
            float z = first + pitch * (float)i + (side > 0 ? 0.0f : 0.045f);
            AddCylinder(b, s, z);
            // Intake from the sump, and exhaust toward the pipe that collects it.
            SetPaint(b, alloy, 0.7f);
            Vector3 intake[4] = { { s * 0.12f, -0.175f, z + 0.03f }, { s * 0.24f, -0.185f, z + 0.04f }, { s * 0.335f, -0.145f, z + 0.045f }, { s * 0.35f, -0.070f, z + 0.045f } };
            AddPipe(b, intake, 4, 0.020f, 9);
            SetPaint(b, burnt, 0.5f);
            Vector3 exhaust[3] = { { s * 0.35f, -0.075f, z - 0.045f }, { s * 0.355f, -0.17f, z - 0.045f }, { s * 0.315f, -0.235f, z + 0.02f } };
            AddPipe(b, exhaust, 3, 0.022f, 9);
        }
        SetPaint(b, burnt, 0.5f);
        Vector3 collector[3] = { { s * 0.315f, -0.235f, first - 0.05f }, { s * 0.315f, -0.235f, last + 0.10f }, { s * 0.12f, -0.33f, last + 0.24f } };
        AddPipe(b, collector, 3, 0.032f, 12);
        // The magnetos, which make the sparks without any battery.
        SetPaint(b, black, 0.6f);
        AddTube(b, At(s * 0.075f, 0.070f, length), At(s * 0.075f, 0.070f, length + 0.10f), 0.046f, 0.042f, 14, true);
        SetPaint(b, wire, 0.4f);
        AddTube(b, At(s * 0.075f, 0.070f, length + 0.10f), At(s * 0.075f, 0.070f, length + 0.118f), 0.036f, 0.030f, 12, true);
        // Four arms hold the engine on the firewall.
        SetPaint(b, dark, 0.5f);
        AddTube(b, At(s * 0.13f, 0.10f, length - 0.03f), At(s * 0.27f, 0.22f, length + 0.30f), 0.013f, 0.013f, 8, true);
        AddTube(b, At(s * 0.13f, -0.12f, length - 0.03f), At(s * 0.27f, -0.24f, length + 0.30f), 0.013f, 0.013f, 8, true);
        AddTube(b, At(s * 0.13f, 0.10f, length - 0.03f), At(s * 0.27f, -0.24f, length + 0.30f), 0.010f, 0.010f, 8, false);
    }
    // Alternator with its belt, oil filter and starter.
    SetPaint(b, alloy, 0.6f);
    AddTube(b, At(0.185f, -0.150f, 0.045f), At(0.185f, -0.150f, 0.150f), 0.058f, 0.058f, 16, true);
    SetPaint(b, dark, 0.5f);
    AddTube(b, At(0.185f, -0.150f, 0.018f), At(0.185f, -0.150f, 0.040f), 0.036f, 0.036f, 14, true);
    SetPaint(b, black, 0.2f);
    AddTube(b, At(0.028f, 0.145f, 0.026f), At(0.210f, -0.122f, 0.026f), 0.007f, 0.007f, 5, false);
    AddTube(b, At(-0.080f, -0.128f, 0.026f), At(0.160f, -0.178f, 0.026f), 0.007f, 0.007f, 5, false);
    AddTube(b, At(-0.170f, -0.130f, 0.045f), At(-0.170f, -0.130f, 0.20f), 0.036f, 0.036f, 14, true);
    SetPaint(b, white, 0.5f);
    AddTube(b, At(0, -0.03f, length), At(0, -0.03f, length + 0.13f), 0.043f, 0.043f, 16, true);
    SetPaint(b, cutRed, 0.5f);
    AddTube(b, At(0, -0.03f, length + 0.045f), At(0, -0.03f, length + 0.075f), 0.0445f, 0.0445f, 16, false);
}

void AddVeeEngine(MeshBuilder *b, int cylinders) {
    const float start = 0.42f, pitch = 0.168f, end = start + pitch * (float)cylinders + 0.04f;
    // Reduction gear: the shaft of the propeller runs above the crankshaft.
    SetPaint(b, alloy, 0.8f);
    AddTube(b, At(0, 0, 0), At(0, 0, 0.17f), 0.055f, 0.070f, 18, true);
    AddTube(b, At(0, 0, 0.015f), At(0, 0, 0.040f), 0.115f, 0.115f, 24, true);
    AddBolts(b, 0.090f, 0.010f, 10, 0.009f);
    SetPaint(b, dark, 0.45f);
    AddTube(b, At(0, 0, 0.16f), At(0, 0, 0.26f), 0.13f, 0.20f, 24, true);
    AddTube(b, At(0, 0, 0.26f), At(0, 0, start - 0.02f), 0.20f, 0.21f, 24, true);
    AddTube(b, At(0, -0.16f, 0.24f), At(0, -0.16f, start - 0.02f), 0.13f, 0.18f, 20, true);
    SetPaint(b, alloy, 0.8f);
    AddBolts(b, 0.185f, 0.262f, 16, 0.008f);
    // Crankcase and sump.
    float middle = (start + end) * 0.5f, length = end - start;
    SetPaint(b, dark, 0.45f);
    AddCasting(b, At(0, -0.15f, middle), At(0.40f, 0.26f, length), 0.06f);
    AddCasting(b, At(0, -0.32f, middle), At(0.30f, 0.12f, length - 0.05f), 0.045f);
    SetPaint(b, alloy, 0.7f);
    for (int side = -1; side <= 1; side += 2) for (int i = 0; i < 14; i++) AddTube(b, At(0.200f * (float)side, -0.19f, start + 0.05f + (length - 0.10f) * (float)i / 13.0f), At(0.212f * (float)side, -0.19f, start + 0.05f + (length - 0.10f) * (float)i / 13.0f), 0.008f, 0.008f, 6, true);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        // Both banks lean 30 degrees. In here, +Y goes along the cylinders.
        Matrix saved = Move(b, MatrixMultiply(MatrixTranslate(0, 0.02f, 0), MatrixMultiply(MatrixRotateZ(-s * 30.0f * DEG2RAD), MatrixTranslate(0, -0.16f, 0))));
        SetPaint(b, dark, 0.45f);
        AddCasting(b, At(0, 0.27f, middle), At(0.215f, 0.26f, length), 0.02f);
        SetPaint(b, iron, 0.45f);
        AddCasting(b, At(0, 0.435f, middle), At(0.235f, 0.075f, length + 0.02f), 0.016f);
        SetPaint(b, black, 0.75f);
        AddCasting(b, At(0, 0.510f, middle), At(0.180f, 0.085f, length + 0.01f), 0.032f);
        SetPaint(b, alloy, 0.8f);
        for (int i = 0; i < 9; i++) for (int k = -1; k <= 1; k += 2) AddTube(b, At(0.082f * (float)k, 0.485f, start + 0.03f + (length - 0.06f) * (float)i / 8.0f), At(0.092f * (float)k, 0.495f, start + 0.03f + (length - 0.06f) * (float)i / 8.0f), 0.009f, 0.009f, 6, true);
        for (int i = 0; i < cylinders; i++) {
            float z = start + 0.10f + pitch * (float)i;
            SetPaint(b, burnt, 0.5f);       // The mouth of each exhaust.
            AddTube(b, At(s * 0.112f, 0.415f, z), At(s * 0.175f, 0.385f, z), 0.034f, 0.031f, 12, true);
            for (int k = -1; k <= 1; k += 2) {
                SetPaint(b, white, 0.6f);
                AddTube(b, At(0.112f * (float)k, 0.340f, z + 0.030f), At(0.150f * (float)k, 0.352f, z + 0.030f), 0.010f, 0.010f, 8, true);
                SetPaint(b, brass, 0.6f);
                AddTube(b, At(0.150f * (float)k, 0.352f, z + 0.030f), At(0.158f * (float)k, 0.300f, z + 0.030f), 0.006f, 0.006f, 5, false);
            }
            SetPaint(b, iron, 0.4f);
            AddBox(b, At(s * 0.110f, 0.250f, z - 0.05f), At(0.012f, 0.18f, 0.020f));
        }
        SetPaint(b, brass, 0.6f);       // The conduit of the ignition wires, on both sides.
        for (int k = -1; k <= 1; k += 2) AddTube(b, At(0.158f * (float)k, 0.300f, start + 0.02f), At(0.158f * (float)k, 0.300f, end), 0.013f, 0.013f, 8, true);
        SetPaint(b, alloy, 0.7f);       // Coolant pipe above the exhausts.
        AddTube(b, At(s * 0.135f, 0.475f, start - 0.03f), At(s * 0.135f, 0.475f, end + 0.03f), 0.021f, 0.021f, 10, true);
        b->transform = saved;
        // Magnetos, coolant pump pipes and the feet that rest on the mount.
        SetPaint(b, black, 0.6f);
        AddTube(b, At(s * 0.19f, -0.02f, end + 0.02f), At(s * 0.27f, 0.03f, end + 0.10f), 0.050f, 0.050f, 14, true);
        SetPaint(b, alloy, 0.7f);
        Vector3 coolant[4] = { { s * 0.08f, -0.40f, end - 0.02f }, { s * 0.25f, -0.36f, end - 0.06f }, { s * 0.30f, -0.18f, end - 0.10f }, { s * 0.27f, 0.02f, end - 0.12f } };
        AddPipe(b, coolant, 4, 0.024f, 10);
        SetPaint(b, green, 0.4f);
        AddTube(b, At(s * 0.25f, -0.12f, start + 0.10f), At(s * 0.29f, -0.26f, end + 0.42f), 0.024f, 0.024f, 10, true);
        AddTube(b, At(s * 0.25f, -0.12f, end - 0.12f), At(s * 0.29f, 0.16f, end + 0.42f), 0.020f, 0.020f, 10, true);
        AddTube(b, At(s * 0.25f, -0.12f, end - 0.12f), At(s * 0.29f, -0.26f, end + 0.42f), 0.016f, 0.016f, 8, false);
        AddCasting(b, At(s * 0.235f, -0.12f, start + 0.10f), At(0.08f, 0.06f, 0.10f), 0.014f);
        AddCasting(b, At(s * 0.235f, -0.12f, end - 0.12f), At(0.08f, 0.06f, 0.10f), 0.014f);
    }
    // Between the banks, the pipe that feeds both. Behind, the supercharger and the carburetor.
    SetPaint(b, iron, 0.5f);
    AddTube(b, At(0, 0.215f, start + 0.05f), At(0, 0.215f, end + 0.06f), 0.062f, 0.062f, 14, true);
    for (int i = 0; i < cylinders; i++) for (int side = -1; side <= 1; side += 2) AddTube(b, At(0, 0.205f, start + 0.10f + pitch * (float)i), At(0.105f * (float)side, 0.215f, start + 0.10f + pitch * (float)i), 0.030f, 0.030f, 8, false);
    SetPaint(b, dark, 0.45f);
    AddTube(b, At(0, -0.08f, end), At(0, -0.08f, end + 0.08f), 0.21f, 0.24f, 28, true);
    SetPaint(b, alloy, 0.55f);
    AddTube(b, At(0, -0.06f, end + 0.08f), At(0, -0.06f, end + 0.17f), 0.255f, 0.255f, 32, true);
    AddTube(b, At(0, -0.06f, end + 0.17f), At(0, -0.06f, end + 0.29f), 0.225f, 0.12f, 32, true);
    AddTube(b, At(0, -0.06f, end + 0.20f), At(0, -0.06f, end + 0.225f), 0.205f, 0.200f, 32, false);
    SetPaint(b, iron, 0.7f);
    AddBolts(b, 0.242f, end + 0.170f, 20, 0.008f);
    SetPaint(b, alloy, 0.55f);
    Vector3 delivery[4] = { { 0.10f, 0.12f, end + 0.125f }, { 0.07f, 0.21f, end + 0.125f }, { 0.0f, 0.225f, end + 0.10f }, { 0.0f, 0.215f, end + 0.05f } };
    AddPipe(b, delivery, 4, 0.058f, 12);
    SetPaint(b, dark, 0.5f);
    Vector3 elbow[3] = { { 0, -0.06f, end + 0.27f }, { 0, -0.10f, end + 0.37f }, { 0, -0.34f, end + 0.37f } };
    AddPipe(b, elbow, 3, 0.085f, 14);
    SetPaint(b, alloy, 0.5f);
    AddCasting(b, At(0, -0.40f, end + 0.37f), At(0.22f, 0.12f, 0.24f), 0.025f);
    AddTube(b, At(0.13f, -0.42f, end + 0.05f), At(0.13f, -0.42f, end + 0.22f), 0.055f, 0.055f, 14, true);     // Coolant pump.
}

// The crankshaft stays still and all the rest turns around it, with the propeller.
void AddRotaryEngine(MeshBuilder *b) {
    const float z = 0.36f;              // Of the cylinders.
    SetPaint(b, alloy, 0.7f);
    AddTube(b, At(0, 0, 0), At(0, 0, 0.16f), 0.050f, 0.060f, 16, true);
    AddTube(b, At(0, 0, 0.020f), At(0, 0, 0.045f), 0.100f, 0.100f, 24, true);
    AddBolts(b, 0.080f, 0.018f, 8, 0.008f);
    SetPaint(b, iron, 0.6f);
    AddTube(b, At(0, 0, 0.14f), At(0, 0, 0.24f), 0.080f, 0.150f, 24, true);
    AddTube(b, At(0, 0, 0.24f), At(0, 0, 0.48f), 0.155f, 0.155f, 27, true);
    AddTube(b, At(0, 0, 0.48f), At(0, 0, 0.55f), 0.150f, 0.100f, 24, true);
    SetPaint(b, alloy, 0.7f);
    AddBolts(b, 0.135f, 0.245f, 18, 0.007f);
    for (int i = 0; i < 9; i++) {
        Matrix saved = Move(b, MatrixRotateZ((float)i * 40.0f * DEG2RAD));      // In here, the cylinder lies along +X.
        SetPaint(b, iron, 0.55f);
        AddTube(b, At(0.150f, 0, z), At(0.400f, 0, z), 0.050f, 0.050f, 14, false);
        for (int k = 0; k < 11; k++) AddTube(b, At(0.176f + 0.0195f * (float)k, 0, z), At(0.180f + 0.0195f * (float)k, 0, z), 0.052f + 0.0016f * (float)k, 0.052f + 0.0016f * (float)k, 14, true);
        SetPaint(b, alloy, 0.6f);
        AddTube(b, At(0.395f, 0, z), At(0.418f, 0, z), 0.066f, 0.058f, 14, true);
        SetPaint(b, copper, 0.7f);              // The mixture arrives through these pipes.
        Vector3 feed[3] = { { 0.140f, 0.030f, 0.46f }, { 0.300f, 0.030f, 0.455f }, { 0.408f, 0.020f, 0.405f } };
        AddPipe(b, feed, 3, 0.017f, 8);
        SetPaint(b, steelGray, 0.8f);           // One rod for each pair of valves, in front.
        AddTube(b, At(0.140f, 0, 0.250f), At(0.425f, 0, 0.292f), 0.007f, 0.007f, 6, false);
        AddBox(b, At(0.432f, 0, 0.345f), At(0.016f, 0.018f, 0.125f));
        for (int k = -1; k <= 1; k += 2) AddTube(b, At(0.418f, 0, z + 0.034f * (float)k), At(0.438f, 0, z + 0.034f * (float)k), 0.012f, 0.012f, 8, true);
        SetPaint(b, white, 0.6f);
        AddTube(b, At(0.385f, 0.055f, z + 0.02f), At(0.385f, 0.085f, z + 0.03f), 0.008f, 0.008f, 7, true);
        SetPaint(b, wire, 0.4f);
        AddTube(b, At(0.385f, 0.084f, z + 0.03f), At(0.120f, 0.060f, 0.50f), 0.0035f, 0.0035f, 4, false);
        b->transform = saved;
    }
    // The mount, which never turns, with the oil pump and the magneto.
    SetPaint(b, dark, 0.5f);
    AddTube(b, At(0, 0, 0.55f), At(0, 0, 0.62f), 0.24f, 0.24f, 28, true);
    AddTube(b, At(0, 0, 0.62f), At(0, 0, 0.78f), 0.040f, 0.036f, 14, true);
    for (int i = 0; i < 4; i++) AddTube(b, Around(PI * (0.25f + 0.5f * (float)i), 0.22f, 0.62f), Around(PI * (0.25f + 0.5f * (float)i), 0.30f, 0.80f), 0.013f, 0.013f, 8, true);
    SetPaint(b, brass, 0.6f);
    AddTube(b, At(0.11f, 0.05f, 0.62f), At(0.11f, 0.05f, 0.73f), 0.040f, 0.040f, 14, true);
    SetPaint(b, black, 0.5f);
    AddCasting(b, At(-0.11f, 0.05f, 0.675f), At(0.085f, 0.10f, 0.11f), 0.014f);
}

// --- Jet engines -----------------------------------------------------------

#define CUT_FROM 14.0f             // The open part of the casing, in degrees.
#define CUT_TO 118.0f

// A shell turned around the shaft through some points (z, radius). Its open edges are red.
static void AddShell(MeshBuilder *b, const Vector2 *profile, int count, float thickness, bool cut, Color skin, Color inside) {
    enum { SEGMENTS = 32 };
    float from = cut ? CUT_TO * DEG2RAD : 0.0f, to = cut ? (CUT_FROM + 360.0f) * DEG2RAD : 2.0f * PI;
    for (int i = 0; i + 1 < count; i++) {
        Vector2 p = profile[i], q = profile[i + 1];
        float slope = (p.y - q.y) / fmaxf(q.x - p.x, 0.001f);
        for (int k = 0; k < SEGMENTS; k++) {
            float a0 = Lerp(from, to, (float)k / (float)SEGMENTS), a1 = Lerp(from, to, (float)(k + 1) / (float)SEGMENTS);
            Vector3 n0 = Vector3Normalize(At(cosf(a0), sinf(a0), slope)), n1 = Vector3Normalize(At(cosf(a1), sinf(a1), slope));
            for (int face = 0; face < 2; face++) {
                float t = face == 0 ? 0.0f : thickness;
                if (face == 0) SetPaint(b, skin, 0.6f); else SetPaint(b, inside, 0.4f);
                Vector3 m0 = face == 0 ? n0 : Vector3Negate(n0), m1 = face == 0 ? n1 : Vector3Negate(n1);
                Vector3 v0 = Around(a0, p.y - t, p.x), v1 = Around(a1, p.y - t, p.x), v2 = Around(a1, q.y - t, q.x), v3 = Around(a0, q.y - t, q.x);
                AddTriangle(b, v0, v1, v2, m0, m1, m1);
                AddTriangle(b, v0, v2, v3, m0, m1, m0);
            }
        }
        for (int end = 0; end < 2 && cut; end++) {
            float a = end == 0 ? from : to;
            SetPaint(b, cutRed, 0.4f);
            AddQuad(b, Around(a, p.y, p.x), Around(a, q.y, q.x), Around(a, q.y - thickness, q.x), Around(a, p.y - thickness, p.x), At(sinf(a), -cosf(a), 0));
        }
    }
    for (int end = 0; end < 2; end++) {     // The rims at the front and at the back.
        Vector2 p = profile[end == 0 ? 0 : count - 1];
        SetPaint(b, skin, 0.6f);
        for (int k = 0; k < SEGMENTS; k++) {
            float a0 = Lerp(from, to, (float)k / (float)SEGMENTS), a1 = Lerp(from, to, (float)(k + 1) / (float)SEGMENTS);
            AddQuad(b, Around(a0, p.y, p.x), Around(a1, p.y, p.x), Around(a1, p.y - thickness, p.x), Around(a0, p.y - thickness, p.x), At(0, 0, end == 0 ? -1.0f : 1.0f));
        }
    }
}

// A wheel with blades. Fixed ones between the wheels lean the other way.
static void AddStage(MeshBuilder *b, float z, float inner, float outer, int blades, float chord, float twist, Color color, bool fixed) {
    if (!fixed) {
        SetPaint(b, ShadeColor(color, 0.72f), 0.5f);
        AddTube(b, At(0, 0, z - chord * 0.45f), At(0, 0, z + chord * 0.45f), inner, inner, 24, true);
    }
    for (int i = 0; i < blades; i++) {
        float a = ((float)i + (fixed ? 0.5f : 0.0f)) / (float)blades * 2.0f * PI;
        if (fixed && a > CUT_FROM * DEG2RAD && a < CUT_TO * DEG2RAD) continue;      // They hang from the casing.
        Vector3 out = { cosf(a), sinf(a), 0 }, across = { -sinf(a), cosf(a), 0 };
        Vector3 p[2][3];
        for (int end = 0; end < 2; end++) {
            float r = end == 0 ? inner : outer, lean = twist * (end == 0 ? 0.55f : 1.0f) * DEG2RAD * (fixed ? -1.0f : 1.0f);
            Vector3 half = Vector3Add(Vector3Scale(across, sinf(lean) * chord * 0.5f), At(0, 0, cosf(lean) * chord * 0.5f));
            Vector3 center = Vector3Add(Vector3Scale(out, r), At(0, 0, z));
            // Blades are curved: the middle of the chord stands to one side.
            Vector3 belly = Vector3Scale(across, cosf(lean) * chord * 0.10f);
            p[end][0] = Vector3Subtract(center, half);
            p[end][1] = Vector3Add(center, belly);
            p[end][2] = Vector3Add(center, half);
        }
        SetPaint(b, color, 0.75f);
        for (int k = 0; k < 2; k++) {
            AddQuad(b, p[0][k], p[0][k + 1], p[1][k + 1], p[1][k], across);
            AddQuad(b, p[0][k], p[0][k + 1], p[1][k + 1], p[1][k], Vector3Negate(across));
        }
    }
}

void AddTurbine(MeshBuilder *b, const Turbine *t) {
    float core = t->coreRadius, hot = t->turbineRadius, wall = core * 0.035f;
    float compressorAt = t->fan, burnerAt = compressorAt + t->compressor, turbineAt = burnerAt + t->burner, tailAt = turbineAt + t->turbine, end = tailAt + t->tail;
    // The shaft through the whole engine.
    SetPaint(b, alloy, 0.8f);
    AddTube(b, At(0, 0, t->fan * 0.2f), At(0, 0, tailAt), core * 0.14f, core * 0.14f, 14, true);
    // The nose cone and the fan.
    if (t->fanStages > 0) {
        float hub = t->fanRadius * 0.36f;
        SetPaint(b, dark, 0.6f);
        AddTube(b, At(0, 0, -hub * 0.8f), At(0, 0, 0), hub * 0.10f, hub * 0.72f, 24, true);
        AddTube(b, At(0, 0, 0), At(0, 0, t->fan * 0.18f), hub * 0.72f, hub, 24, false);
        float step = t->fan * 0.80f / (float)t->fanStages;
        for (int i = 0; i < t->fanStages; i++) {
            float at = step * ((float)i + 0.5f), reach = Lerp(t->fanRadius, fmaxf(core * 1.08f, t->fanRadius * 0.86f), (float)i / (float)t->fanStages) * 0.965f;
            AddStage(b, at, hub, reach, t->fanBlades + i * 6, step * 0.62f, 48.0f, titanium, false);
            if (t->fanStages > 1) AddStage(b, at + step * 0.55f, hub, reach, t->fanBlades + 8, step * 0.30f, 24.0f, alloy, true);
        }
    }
    // The compressor: the blades get shorter as the air gets denser.
    float step = t->compressor / (float)t->compressorStages;
    for (int i = 0; i < t->compressorStages; i++) {
        float part = (float)i / (float)t->compressorStages, inner = Lerp(core * 0.42f, core * 0.76f, part), at = compressorAt + step * ((float)i + 0.4f);
        AddStage(b, at, inner, core * 0.94f, 26 + i * 2, step * 0.55f, 42.0f, MixColor(titanium, bronze, part * 0.6f), false);
        AddStage(b, at + step * 0.5f, inner * 1.01f, core * 0.95f, 28 + i * 2, step * 0.34f, 26.0f, alloy, true);
    }
    // The ring where the fuel burns, with its holes and the nozzles around it.
    Vector2 liner[4] = { { burnerAt + t->burner * 0.06f, core * 0.74f }, { burnerAt + t->burner * 0.25f, core * 0.88f }, { burnerAt + t->burner * 0.75f, core * 0.88f }, { burnerAt + t->burner, core * 0.80f } };
    AddShell(b, liner, 4, core * 0.02f, true, copper, burnt);
    SetPaint(b, burnt, 0.4f);
    AddTube(b, At(0, 0, burnerAt), At(0, 0, turbineAt), core * 0.50f, core * 0.46f, 24, true);
    for (int i = 0; i < 16; i++) {
        float a = ((float)i + 0.5f) / 16.0f * 2.0f * PI;
        bool open = a > CUT_FROM * DEG2RAD && a < CUT_TO * DEG2RAD;
        SetGlow(b, (Color){ 255, 150, 64, 255 }, 0.9f);
        AddEllipsoid(b, Around(a, core * 0.67f, burnerAt + t->burner * 0.42f), At(core * 0.075f, core * 0.075f, t->burner * 0.22f), t->plain ? 4 : 6, t->plain ? 5 : 8);
        SetPaint(b, black, 0.1f);
        for (int k = 0; k < 3 && !open && !t->plain; k++) AddDisc(b, Around(a, core * 0.884f, burnerAt + t->burner * (0.32f + 0.17f * (float)k)), At(cosf(a), sinf(a), 0), core * 0.028f, 8);
        SetPaint(b, brass, 0.7f);
        AddTube(b, Around(a, core * 0.62f, burnerAt + t->burner * 0.03f), Around(a, core * (open ? 0.98f : 1.10f), burnerAt + t->burner * 0.03f), core * 0.022f, core * 0.022f, 7, true);
    }
    // The turbine drives everything in front of it.
    step = t->turbine / (float)t->turbineStages;
    for (int i = 0; i < t->turbineStages; i++) {
        float part = t->turbineStages > 1 ? (float)i / (float)(t->turbineStages - 1) : 1.0f, at = turbineAt + step * ((float)i + 0.6f), inner = Lerp(core * 0.52f, hot * 0.52f, part);
        AddStage(b, at - step * 0.45f, inner, Lerp(core, hot, part) * 0.94f, 34, step * 0.30f, 34.0f, burnt, true);
        AddStage(b, at, inner, Lerp(core, hot, part) * 0.93f, 38, step * 0.44f, 36.0f, bronze, false);
    }
    SetPaint(b, burnt, 0.5f);
    AddTube(b, At(0, 0, tailAt), At(0, 0, tailAt + hot * 0.9f), hot * 0.50f, hot * 0.05f, 22, true);
    if (t->afterburner) {
        // Rings that hold the flame, and the bars that spray the fuel.
        SetPaint(b, burnt, 0.5f);
        for (int i = 1; i <= 3; i++) AddRing(b, At(0, 0, tailAt + hot * 0.75f), At(0, 0, 1), hot * 0.26f * (float)i, hot * 0.022f, 28, 5);
        for (int i = 0; i < 12; i++) {
            float a = (float)i / 12.0f * 2.0f * PI;
            AddTube(b, Around(a, hot * 0.16f, tailAt + hot * 0.66f), Around(a, hot * 0.92f, tailAt + hot * 0.66f), hot * 0.016f, hot * 0.016f, 5, false);
        }
    }
    // Casing: compressor, burner, turbine and tail pipe, joined by flanges.
    Vector2 shell[7] = { { compressorAt * 0.94f + 0.0f, core * 1.06f }, { burnerAt, core * 1.02f }, { burnerAt + t->burner * 0.25f, core * 1.12f }, { turbineAt, core * 1.10f },
                         { tailAt, hot * 1.05f }, { tailAt + t->tail * 0.4f, hot * 1.05f }, { end, hot * (t->afterburner ? 1.02f : 0.84f) } };
    AddShell(b, shell, 3, wall, true, t->casing, iron);
    AddShell(b, &shell[2], 3, wall, true, MixColor(t->casing, bronze, 0.55f), burnt);
    AddShell(b, &shell[4], 3, wall, true, MixColor(t->casing, burnt, 0.75f), burnt);
    if (t->ductRadius > 0.0f) {
        Vector2 duct[3] = { { 0, t->fanRadius * 1.03f }, { t->fan, t->ductRadius }, { t->afterburner ? tailAt : t->fan * 1.6f, t->ductRadius * 0.98f } };
        AddShell(b, duct, 3, wall, true, t->casing, iron);
    } else if (t->fanStages > 0) {
        Vector2 duct[2] = { { -t->fan * 0.1f, t->fanRadius * 1.03f }, { t->fan, t->fanRadius * 1.03f } };
        AddShell(b, duct, 2, wall * 1.5f, true, t->casing, iron);
    }
    // Outside: pipes, wires, pumps and the gearbox below.
    float skin = t->ductRadius > 0.0f && t->afterburner ? t->ductRadius : core * 1.12f;
    for (int i = 0; i < 5; i++) {
        float a = (150.0f + 36.0f * (float)i) * DEG2RAD, bend = a + 0.16f;
        SetPaint(b, i % 2 == 0 ? alloy : wire, 0.6f);
        Vector3 line[4] = { Around(a, skin * 1.05f, compressorAt + t->compressor * 0.1f), Around(a, skin * 1.06f, compressorAt + t->compressor * 0.7f), Around(bend, skin * 1.06f, burnerAt + t->burner * 0.2f), Around(bend, skin * 1.05f, turbineAt + t->turbine * 0.6f) };
        AddPipe(b, line, 4, core * (i % 2 == 0 ? 0.026f : 0.015f), 6);
    }
    for (int i = 0; i < t->bypassPipes; i++) {
        float a = (i < t->bypassPipes / 2 ? 150.0f + 30.0f * (float)i : -30.0f + 30.0f * (float)(i - t->bypassPipes / 2)) * DEG2RAD;
        SetPaint(b, alloy, 0.75f);
        Vector3 line[4] = { Around(a, core * 0.98f, compressorAt + t->compressor * 0.35f), Around(a, core * 1.24f, compressorAt + t->compressor * 0.55f), Around(a, fmaxf(core, hot) * 1.24f, tailAt), Around(a, hot * 1.00f, tailAt + t->tail * 0.25f) };
        AddPipe(b, line, 4, core * 0.125f, 12);
    }
    float shelf = -skin * 1.16f, box = core * 0.20f;
    SetPaint(b, iron, 0.45f);
    AddCasting(b, At(0, shelf, compressorAt + t->compressor * 0.62f), At(core * 0.95f, box, core * 0.50f), core * 0.04f);
    for (int i = 0; i < 4; i++) {
        float x = (-0.36f + 0.24f * (float)i) * core, front = compressorAt + t->compressor * 0.62f + core * 0.25f * (i % 2 == 0 ? 1.0f : -1.0f), way = i % 2 == 0 ? 1.0f : -1.0f;
        SetPaint(b, i % 2 == 0 ? alloy : dark, 0.6f);
        AddTube(b, At(x, shelf, front), At(x, shelf, front + way * core * 0.42f), core * 0.105f, core * 0.090f, 14, true);
    }
    AddFlange(b, core * 1.10f, compressorAt, core * 0.05f, t->plain ? 8 : 24, t->casing);
    AddFlange(b, core * 1.15f, turbineAt, core * 0.05f, t->plain ? 8 : 28, MixColor(t->casing, bronze, 0.5f));
    AddFlange(b, hot * 1.09f, tailAt, core * 0.05f, t->plain ? 8 : 28, MixColor(t->casing, burnt, 0.5f));
}

// --- Helicopters -----------------------------------------------------------

void AddGearbox(MeshBuilder *b, float height, float width, float mast, float inputs) {
    float r = width * 0.5f;
    // Three castings on top of each other, each with its ring of bolts and its ribs.
    static const float levels[4] = { 0.0f, 0.36f, 0.72f, 1.0f }, sizes[4] = { 0.86f, 1.0f, 0.82f, 0.42f };
    for (int i = 0; i < 3; i++) {
        Vector3 low = At(0, height * levels[i], 0), high = At(0, height * levels[i + 1], 0);
        SetPaint(b, i == 1 ? MixColor(green, alloy, 0.3f) : green, 0.45f);
        AddTube(b, low, high, r * sizes[i], r * sizes[i + 1] * (i == 0 ? 0.98f : 1.0f), 24, true);
        SetPaint(b, alloy, 0.6f);
        AddTube(b, At(0, high.y - height * 0.020f, 0), At(0, high.y + height * 0.020f, 0), r * sizes[i + 1] * 1.08f, r * sizes[i + 1] * 1.08f, 24, true);
        for (int k = 0; k < 16; k++) {
            float a = (float)k / 16.0f * 2.0f * PI, ring = r * sizes[i + 1] * 1.04f;
            SetPaint(b, dark, 0.6f);
            AddTube(b, At(cosf(a) * ring, high.y, sinf(a) * ring), At(cosf(a) * ring, high.y + height * 0.045f, sinf(a) * ring), r * 0.030f, r * 0.030f, 6, true);
            SetPaint(b, green, 0.45f);
            if (k % 2 == 0) AddTube(b, At(cosf(a) * r * sizes[i] * 1.01f, low.y, sinf(a) * r * sizes[i] * 1.01f), At(cosf(a) * r * sizes[i + 1] * 1.01f, high.y, sinf(a) * r * sizes[i + 1] * 1.01f), r * 0.025f, r * 0.025f, 5, false);
        }
    }
    // The mast, with splines at the end, and the plate that tilts the rotor.
    SetPaint(b, alloy, 0.8f);
    AddTube(b, At(0, height, 0), At(0, mast, 0), r * 0.24f, r * 0.20f, 18, true);
    SetPaint(b, iron, 0.7f);
    for (int k = 0; k < 14; k++) {
        float a = (float)k / 14.0f * 2.0f * PI;
        AddTube(b, At(cosf(a) * r * 0.20f, mast * 0.92f, sinf(a) * r * 0.20f), At(cosf(a) * r * 0.20f, mast * 0.99f, sinf(a) * r * 0.20f), r * 0.022f, r * 0.022f, 4, true);
    }
    float plate = Lerp(height, mast, 0.42f);
    SetPaint(b, dark, 0.6f);
    AddTube(b, At(0, plate, 0), At(0, plate + height * 0.05f, 0), r * 0.56f, r * 0.56f, 26, true);
    SetPaint(b, alloy, 0.7f);
    AddTube(b, At(0, plate + height * 0.06f, 0), At(0, plate + height * 0.11f, 0), r * 0.52f, r * 0.52f, 26, true);
    for (int k = 0; k < 4; k++) {
        float a = ((float)k + 0.5f) / 4.0f * 2.0f * PI;
        AddTube(b, At(cosf(a) * r * 0.50f, height * 0.75f, sinf(a) * r * 0.50f), At(cosf(a) * r * 0.50f, plate, sinf(a) * r * 0.50f), r * 0.045f, r * 0.045f, 8, true);
        // Struts that carry the whole weight of the helicopter.
        SetPaint(b, iron, 0.6f);
        AddTube(b, At(cosf(a) * r * 0.70f, height * 0.72f, sinf(a) * r * 0.70f), At(cosf(a) * r * 1.70f, -height * 0.10f, sinf(a) * r * 1.70f), r * 0.050f, r * 0.050f, 8, true);
        AddEllipsoid(b, At(cosf(a) * r * 1.70f, -height * 0.10f, sinf(a) * r * 1.70f), At(r * 0.09f, r * 0.09f, r * 0.09f), 6, 8);
        SetPaint(b, alloy, 0.7f);
    }
    // One shaft comes from each engine, and another leaves for the tail.
    for (int side = -1; side <= 1; side += 2) {
        float x = inputs * (float)side;
        SetPaint(b, green, 0.45f);
        AddTube(b, At(x * 0.45f, height * 0.36f, 0), At(x * 0.72f, height * 0.36f, r * 0.55f), r * 0.26f, r * 0.20f, 16, true);
        SetPaint(b, alloy, 0.8f);
        AddTube(b, At(x * 0.72f, height * 0.36f, r * 0.55f), At(x, height * 0.36f, r * 1.75f), r * 0.075f, r * 0.075f, 12, true);
        SetPaint(b, wire, 0.5f);
        AddTube(b, At(x * 0.98f, height * 0.36f, r * 1.67f), At(x * 1.01f, height * 0.36f, r * 1.80f), r * 0.17f, r * 0.17f, 16, true);
        SetPaint(b, dark, 0.6f);
        AddTube(b, At(r * 0.55f * (float)side, height * 0.18f, -r * 0.75f), At(r * 0.55f * (float)side, height * 0.18f, -r * 1.20f), r * 0.17f, r * 0.15f, 14, true);      // Pumps.
    }
    SetPaint(b, alloy, 0.8f);
    AddTube(b, At(0, height * 0.22f, r * 0.8f), At(0, height * 0.22f, r * 2.4f), r * 0.070f, r * 0.070f, 12, true);
    SetPaint(b, wire, 0.6f);
    Vector3 oil[4] = { { r * 0.75f, height * 0.10f, -r * 0.55f }, { r * 1.10f, height * 0.12f, -r * 0.35f }, { r * 1.12f, height * 0.52f, 0 }, { r * 0.84f, height * 0.60f, r * 0.12f } };
    AddPipe(b, oil, 4, r * 0.035f, 7);
}

// --- Sensors and weapons ---------------------------------------------------

void AddRadar(MeshBuilder *b, float radius, float depth) {
    // A flat plate with hundreds of slots, which a motor points at the target.
    SetPaint(b, brass, 0.5f);
    AddTube(b, At(0, 0, 0), At(0, 0, radius * 0.10f), radius, radius, 32, true);
    SetPaint(b, dark, 0.3f);
    int rows = 15;
    for (int i = 0; i < rows; i++) {
        float y = (((float)i + 0.5f) / (float)rows * 2.0f - 1.0f) * radius * 0.94f, half = sqrtf(fmaxf(radius * radius * 0.90f - y * y, 0.0f));
        int count = (int)(half / radius * 9.0f) + 1;
        for (int k = 0; k < count; k++) {
            float x = (((float)k + 0.5f) / (float)count * 2.0f - 1.0f) * half;
            AddQuad(b, At(x - radius * 0.045f, y - radius * 0.013f, -radius * 0.012f), At(x + radius * 0.045f, y - radius * 0.013f, -radius * 0.012f), At(x + radius * 0.045f, y + radius * 0.013f, -radius * 0.012f), At(x - radius * 0.045f, y + radius * 0.013f, -radius * 0.012f), At(0, 0, -1));
        }
    }
    SetPaint(b, alloy, 0.6f);
    AddRing(b, At(0, 0, radius * 0.05f), At(0, 0, 1), radius, radius * 0.035f, 32, 6);
    // Its two motors and the arms that let it turn.
    SetPaint(b, iron, 0.6f);
    AddTube(b, At(0, 0, radius * 0.10f), At(0, 0, radius * 0.55f), radius * 0.20f, radius * 0.26f, 18, true);
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        AddCasting(b, At(s * radius * 0.42f, 0, radius * 0.42f), At(radius * 0.12f, radius * 0.24f, radius * 0.62f), radius * 0.03f);
        SetPaint(b, black, 0.6f);
        AddTube(b, At(s * radius * 0.40f, 0, radius * 0.30f), At(s * radius * 0.62f, 0, radius * 0.30f), radius * 0.12f, radius * 0.12f, 16, true);
        SetPaint(b, wire, 0.4f);
        Vector3 line[3] = { { s * radius * 0.20f, radius * 0.22f, radius * 0.15f }, { s * radius * 0.34f, radius * 0.36f, radius * 0.45f }, { s * radius * 0.26f, radius * 0.22f, radius * 0.82f } };
        AddPipe(b, line, 3, radius * 0.018f, 5);
        SetPaint(b, iron, 0.6f);
    }
    // The boxes that make the pulse and listen to its echo.
    float start = radius * 0.78f, rest = depth - start;
    SetPaint(b, dark, 0.4f);
    AddTube(b, At(0, 0, start), At(0, 0, start + radius * 0.06f), radius * 0.92f, radius * 0.92f, 28, true);
    for (int i = 0; i < 4 && rest > 0.05f; i++) {
        float x = (i % 2 == 0 ? -0.36f : 0.36f) * radius, y = (i < 2 ? 0.30f : -0.30f) * radius;
        SetPaint(b, i == 1 ? black : dark, 0.4f);
        AddCasting(b, At(x, y, start + radius * 0.06f + rest * 0.45f), At(radius * 0.62f, radius * 0.52f, rest * 0.86f), radius * 0.03f);
        SetPaint(b, alloy, 0.6f);
        for (int k = 0; k < 5; k++) AddBox(b, At(x, y + (i < 2 ? 1.0f : -1.0f) * radius * 0.27f, start + radius * 0.06f + rest * (0.12f + 0.16f * (float)k)), At(radius * 0.50f, radius * 0.03f, rest * 0.05f));
    }
}

void AddRotaryCannon(MeshBuilder *b, float length) {
    float r = length * 0.052f;
    SetPaint(b, iron, 0.7f);
    for (int i = 0; i < 6; i++) {
        float a = (float)i / 6.0f * 2.0f * PI;
        AddTube(b, Around(a, r, 0), Around(a, r, length * 0.80f), r * 0.27f, r * 0.36f, 10, true);
        SetPaint(b, black, 0.1f);
        AddDisc(b, Around(a, r, -0.002f), At(0, 0, -1), r * 0.16f, 8);
        SetPaint(b, iron, 0.7f);
    }
    SetPaint(b, dark, 0.6f);
    for (int i = 0; i < 3; i++) {
        float z = length * (0.03f + 0.27f * (float)i);
        AddTube(b, At(0, 0, z), At(0, 0, z + length * 0.022f), r * 1.48f, r * 1.48f, 24, true);
    }
    AddTube(b, At(0, 0, length * 0.76f), At(0, 0, length * 1.02f), r * 1.75f, r * 1.95f, 24, true);
    SetPaint(b, alloy, 0.6f);
    AddTube(b, At(0, 0, length * 1.02f), At(0, 0, length * 1.07f), r * 1.60f, r * 1.30f, 24, true);
    AddTube(b, At(r * 2.2f, 0, length * 0.88f), At(r * 2.2f, 0, length * 1.08f), r * 0.80f, r * 0.80f, 14, true);      // The motor that turns it.
    // The drum with 511 shells, and the chute between them.
    SetPaint(b, (Color){ 196, 200, 204, 255 }, 0.45f);
    float drum = length * 0.175f, at = length * 1.24f;
    AddTube(b, At(0, 0, at), At(0, 0, at + length * 0.42f), drum, drum, 30, true);
    SetPaint(b, iron, 0.5f);
    for (int i = 0; i < 4; i++) AddTube(b, At(0, 0, at + length * (0.02f + 0.12f * (float)i)), At(0, 0, at + length * (0.04f + 0.12f * (float)i)), drum * 1.03f, drum * 1.03f, 30, false);
    SetPaint(b, brass, 0.7f);
    for (int i = 0; i < 26; i++) {
        float t = (float)i / 25.0f, a = -0.9f + t * 1.6f;
        Vector3 place = { r * 2.2f + (drum - r * 1.6f) * sinf(t * PI * 0.5f), Lerp(-r * 1.4f, sinf(a) * drum * 0.9f, t), Lerp(length * 0.94f, at + length * 0.06f, t) };
        AddTube(b, place, At(place.x + r * 1.1f, place.y, place.z), r * 0.19f, r * 0.13f, 7, true);
    }
}

void AddWingGuns(MeshBuilder *b, float length) {
    // The long barrel leaves the wing. Its recoil spring is around it.
    SetPaint(b, iron, 0.7f);
    AddTube(b, At(0, 0, -length), At(0, 0, -0.10f), 0.018f, 0.026f, 12, true);
    SetPaint(b, dark, 0.6f);
    AddTube(b, At(0, 0, -length * 0.62f), At(0, 0, -length * 0.30f), 0.036f, 0.036f, 14, true);
    for (int i = 0; i < 12; i++) AddRing(b, At(0, 0, -length * 0.60f + length * 0.024f * (float)i), At(0, 0, 1), 0.037f, 0.005f, 14, 4);
    AddCasting(b, At(0, 0, 0.18f), At(0.085f, 0.095f, 0.62f), 0.014f);
    SetPaint(b, alloy, 0.6f);
    AddCasting(b, At(0, -0.005f, 0.54f), At(0.070f, 0.070f, 0.14f), 0.014f);
    AddTube(b, At(0, 0.055f, -0.30f), At(0, 0.055f, 0.05f), 0.014f, 0.014f, 8, true);
    // The drum of 60 shells, and some of them in sight.
    SetPaint(b, green, 0.4f);
    AddTube(b, At(0, 0.105f, 0.02f), At(0, 0.105f, 0.22f), 0.112f, 0.112f, 26, true);
    SetPaint(b, dark, 0.5f);
    for (int i = 0; i < 3; i++) AddTube(b, At(0, 0.105f, 0.03f + 0.08f * (float)i), At(0, 0.105f, 0.04f + 0.08f * (float)i), 0.115f, 0.115f, 26, false);
}

void AddMachineGun(MeshBuilder *b) {
    SetPaint(b, dark, 0.6f);
    AddTube(b, At(0, 0, -0.60f), At(0, 0, -0.02f), 0.018f, 0.018f, 12, true);
    SetPaint(b, black, 0.2f);
    for (int i = 0; i < 6; i++) for (int k = 0; k < 4; k++) {       // Holes that cool the barrel.
        float a = ((float)k + 0.5f) * PI * 0.5f;
        AddDisc(b, Around(a, 0.0185f, -0.52f + 0.085f * (float)i), At(cosf(a), sinf(a), 0), 0.007f, 6);
    }
    SetPaint(b, iron, 0.6f);
    AddCasting(b, At(0, 0, 0.17f), At(0.055f, 0.105f, 0.38f), 0.010f);
    SetPaint(b, brass, 0.7f);
    for (int i = 0; i < 14; i++) AddTube(b, At(0.04f + 0.0165f * (float)i, 0.045f - 0.010f * sinf((float)i * 0.45f), 0.04f), At(0.04f + 0.0165f * (float)i, 0.045f - 0.010f * sinf((float)i * 0.45f), 0.11f), 0.0065f, 0.004f, 6, true);
    SetPaint(b, green, 0.4f);
    AddCasting(b, At(0.33f, 0.0f, 0.10f), At(0.13f, 0.11f, 0.24f), 0.012f);
}

void AddTank(MeshBuilder *b, Vector3 center, Vector3 size, Color color) {
    float cut = fminf(size.x, fminf(size.y, size.z)) * 0.18f;
    SetPaint(b, color, 0.4f);
    AddCasting(b, center, size, cut);
    SetPaint(b, ShadeColor(color, 0.75f), 0.4f);       // Straps, the cap and the outlet.
    for (int i = -1; i <= 1; i += 2) {
        float z = center.z + size.z * 0.24f * (float)i;
        AddBox(b, At(center.x, center.y, z), At(size.x * 1.015f, size.y - cut * 2.0f, size.z * 0.045f));
        AddBox(b, At(center.x, center.y, z), At(size.x - cut * 2.0f, size.y * 1.02f, size.z * 0.045f));
    }
    SetPaint(b, cutRed, 0.5f);
    AddTube(b, At(center.x, center.y + size.y * 0.5f, center.z - size.z * 0.05f), At(center.x, center.y + size.y * 0.5f + 0.035f, center.z - size.z * 0.05f), 0.050f, 0.050f, 16, true);
    SetPaint(b, alloy, 0.7f);
    AddTube(b, At(center.x, center.y - size.y * 0.5f, center.z + size.z * 0.3f), At(center.x, center.y - size.y * 0.5f - 0.05f, center.z + size.z * 0.3f), 0.022f, 0.022f, 10, true);
}

void AddCameraPack(MeshBuilder *b) {
    // The camera looks down through its window. The film goes from one reel to the other.
    SetPaint(b, dark, 0.45f);
    AddCasting(b, At(0, 0, 0.75f), At(0.46f, 0.50f, 1.15f), 0.04f);
    SetPaint(b, alloy, 0.6f);
    for (int i = 0; i < 5; i++) AddBox(b, At(0, 0.02f, 0.28f + 0.235f * (float)i), At(0.47f, 0.42f, 0.018f));
    SetPaint(b, black, 0.6f);
    AddTube(b, At(0, -0.24f, 0.62f), At(0, -0.44f, 0.62f), 0.17f, 0.19f, 28, true);
    SetPaint(b, alloy, 0.8f);
    AddRing(b, At(0, -0.44f, 0.62f), At(0, 1, 0), 0.185f, 0.014f, 28, 6);
    SetPaint(b, (Color){ 58, 74, 128, 255 }, 1.0f);
    AddEllipsoid(b, At(0, -0.435f, 0.62f), At(0.165f, 0.045f, 0.165f), 6, 24);
    for (int i = 0; i < 2; i++) {
        float z = 0.52f + 0.50f * (float)i;
        SetPaint(b, alloy, 0.7f);
        for (int side = -1; side <= 1; side += 2) AddTube(b, At(0.13f * (float)side, 0.36f, z), At(0.145f * (float)side, 0.36f, z), 0.20f, 0.20f, 28, true);
        SetPaint(b, (Color){ 72, 50, 40, 255 }, 0.7f);
        AddTube(b, At(-0.13f, 0.36f, z), At(0.13f, 0.36f, z), i == 0 ? 0.17f : 0.12f, i == 0 ? 0.17f : 0.12f, 26, false);
    }
    AddQuad(b, At(-0.12f, 0.23f, 0.41f), At(0.12f, 0.23f, 0.41f), At(0.12f, 0.27f, 1.08f), At(-0.12f, 0.27f, 1.08f), At(0, 1, 0));
    SetPaint(b, wire, 0.4f);
    Vector3 cable[3] = { { 0.20f, 0.20f, 1.32f }, { 0.20f, 0.02f, 1.42f }, { 0.05f, -0.10f, 1.32f } };
    AddPipe(b, cable, 3, 0.016f, 6);
}

void AddStarTracker(MeshBuilder *b) {
    SetPaint(b, white, 0.4f);
    AddCasting(b, At(0, -0.28f, 0), At(0.50f, 0.52f, 0.62f), 0.04f);
    SetPaint(b, alloy, 0.6f);
    for (int i = 0; i < 6; i++) AddBox(b, At(0.255f, -0.44f + 0.065f * (float)i, 0), At(0.012f, 0.018f, 0.48f));
    AddTube(b, At(0, -0.02f, 0), At(0, 0.05f, 0), 0.22f, 0.22f, 30, true);
    SetPaint(b, dark, 0.5f);
    AddTube(b, At(0, 0.05f, 0), At(0, 0.07f, 0), 0.19f, 0.17f, 30, true);
    // A small telescope on two rings finds the stars, also by day.
    SetPaint(b, brass, 0.7f);
    AddRing(b, At(0, 0.17f, 0), At(0.3f, 0, 1), 0.125f, 0.012f, 26, 6);
    AddRing(b, At(0, 0.17f, 0), At(1, 0.2f, 0), 0.100f, 0.010f, 26, 6);
    SetPaint(b, black, 0.6f);
    AddTube(b, At(-0.03f, 0.10f, 0.03f), At(0.05f, 0.29f, -0.06f), 0.044f, 0.052f, 18, true);
    SetPaint(b, (Color){ 74, 96, 160, 255 }, 1.0f);
    AddTube(b, At(0.05f, 0.29f, -0.06f), At(0.0508f, 0.292f, -0.061f), 0.045f, 0.040f, 18, true);
    b->paint = (Paint){ { 120, 150, 176, 70 }, 1.0f, 0.0f };
    AddEllipsoid(b, At(0, 0.06f, 0), At(0.20f, 0.27f, 0.20f), 12, 24);
}

// --- Cabins ----------------------------------------------------------------

// The belts of the shoulders and the lap, with their buckle.
static void AddBelts(MeshBuilder *b, Vector3 head) {
    SetPaint(b, (Color){ 172, 160, 122, 255 }, 0.15f);
    for (int side = -1; side <= 1; side += 2) {
        float x = head.x + 0.085f * (float)side;
        AddBox(b, At(x, head.y - 0.40f, head.z + 0.150f), At(0.045f, 0.52f, 0.008f));
        AddTube(b, At(head.x + 0.20f * (float)side, head.y - 0.69f, head.z + 0.10f), At(head.x, head.y - 0.655f, head.z - 0.10f), 0.018f, 0.018f, 6, false);
    }
    SetPaint(b, alloy, 0.8f);
    AddEllipsoid(b, At(head.x, head.y - 0.65f, head.z - 0.11f), At(0.040f, 0.020f, 0.040f), 6, 12);
}

void AddPilotSeat(MeshBuilder *b, Vector3 head, Color color, SeatKind kind) {
    float x = head.x, y = head.y, z = head.z;
    if (kind == SEAT_METAL) {               // A bucket, with the parachute as its cushion.
        SetPaint(b, color, 0.3f);
        AddCasting(b, At(x, y - 0.40f, z + 0.225f), At(0.42f, 0.66f, 0.035f), 0.015f);
        AddCasting(b, At(x, y - 0.80f, z), At(0.42f, 0.035f, 0.44f), 0.015f);
        for (int side = -1; side <= 1; side += 2) {
            AddCasting(b, At(x + 0.205f * (float)side, y - 0.70f, z + 0.01f), At(0.022f, 0.20f, 0.42f), 0.010f);
            AddCasting(b, At(x + 0.205f * (float)side, y - 0.42f, z + 0.17f), At(0.022f, 0.50f, 0.11f), 0.010f);
        }
        SetPaint(b, (Color){ 30, 30, 32, 255 }, 0.15f);
        AddCasting(b, At(x, y - 0.36f, z + 0.185f), At(0.34f, 0.46f, 0.05f), 0.02f);
        SetPaint(b, (Color){ 176, 164, 126, 255 }, 0.1f);
        AddCasting(b, At(x, y - 0.75f, z - 0.01f), At(0.37f, 0.08f, 0.38f), 0.03f);
    } else {
        bool ejects = kind == SEAT_EJECTION, armored = kind == SEAT_ARMORED;
        SetPaint(b, color, 0.12f);
        AddCasting(b, At(x, y - 0.755f, z - 0.03f), At(0.42f, 0.11f, 0.46f), 0.035f);
        AddCasting(b, At(x, y - 0.42f, z + 0.215f), At(0.40f, 0.58f, 0.10f), 0.035f);
        SetPaint(b, ShadeColor(color, 1.25f), 0.10f);           // Softer pads on the back and under the legs.
        for (int i = 0; i < 3; i++) AddCasting(b, At(x, y - 0.22f - 0.17f * (float)i, z + 0.160f), At(0.26f, 0.15f, 0.03f), 0.012f);
        AddCasting(b, At(x, y - 0.695f, z - 0.04f), At(0.30f, 0.03f, 0.36f), 0.012f);
        SetPaint(b, color, 0.12f);
        AddCasting(b, At(x, y - 0.03f, z + 0.205f), At(ejects ? 0.30f : 0.24f, 0.18f, 0.09f), 0.03f);
        SetPaint(b, alloy, 0.7f);
        for (int side = -1; side <= 1; side += 2) {
            float s = (float)side;
            if (kind == SEAT_LIGHT) {       // Rails on the floor, and the posts of the headrest.
                AddTube(b, At(x + 0.05f * s, y - 0.16f, z + 0.21f), At(x + 0.05f * s, y - 0.08f, z + 0.21f), 0.008f, 0.008f, 8, false);
                AddBox(b, At(x + 0.17f * s, y - 0.985f, z), At(0.03f, 0.02f, 0.62f));
                AddTube(b, At(x + 0.17f * s, y - 0.98f, z - 0.16f), At(x + 0.17f * s, y - 0.80f, z - 0.10f), 0.012f, 0.012f, 8, false);
                AddTube(b, At(x + 0.17f * s, y - 0.98f, z + 0.18f), At(x + 0.17f * s, y - 0.80f, z + 0.14f), 0.012f, 0.012f, 8, false);
            }
            if (armored) {
                SetPaint(b, (Color){ 74, 80, 66, 255 }, 0.35f);
                AddCasting(b, At(x + 0.245f * s, y - 0.40f, z + 0.10f), At(0.035f, 0.66f, 0.34f), 0.012f);
                AddCasting(b, At(x + 0.245f * s, y - 0.76f, z - 0.04f), At(0.035f, 0.18f, 0.46f), 0.012f);
                SetPaint(b, alloy, 0.7f);
                AddTube(b, At(x + 0.17f * s, y - 1.02f, z + 0.31f), At(x + 0.17f * s, y + 0.06f, z + 0.31f), 0.018f, 0.018f, 10, true);
            }
            if (ejects) {
                AddBox(b, At(x + 0.165f * s, y - 0.34f, z + 0.315f), At(0.045f, 1.10f, 0.07f));
                for (int i = 0; i < 5; i++) AddTube(b, At(x + 0.145f * s, y - 0.80f + 0.24f * (float)i, z + 0.355f), At(x + 0.195f * s, y - 0.80f + 0.24f * (float)i, z + 0.355f), 0.022f, 0.022f, 10, true);
                SetPaint(b, dark, 0.4f);
                AddTube(b, At(x + 0.235f * s, y - 0.62f, z + 0.24f), At(x + 0.235f * s, y - 0.12f, z + 0.24f), 0.032f, 0.032f, 12, true);     // Bottles that inflate and guide it.
                AddCasting(b, At(x + 0.225f * s, y - 0.72f, z - 0.02f), At(0.045f, 0.16f, 0.44f), 0.012f);
                SetPaint(b, (Color){ 228, 186, 48, 255 }, 0.35f);
                AddRing(b, At(x + 0.225f * s, y - 0.61f, z - 0.17f), At(1, 0, 0), 0.050f, 0.010f, 16, 6);
                SetPaint(b, alloy, 0.7f);
                AddTube(b, At(x + 0.12f * s, y + 0.06f, z + 0.27f), At(x + 0.12f * s, y + 0.22f, z + 0.25f), 0.014f, 0.007f, 8, true);         // They break the canopy.
            }
        }
        if (armored) {
            SetPaint(b, (Color){ 74, 80, 66, 255 }, 0.35f);
            AddCasting(b, At(x, y - 0.38f, z + 0.275f), At(0.50f, 0.80f, 0.03f), 0.012f);
        }
        if (ejects) {
            SetPaint(b, (Color){ 88, 92, 74, 255 }, 0.12f);     // The parachute, behind the head.
            AddCasting(b, At(x, y - 0.02f, z + 0.275f), At(0.36f, 0.26f, 0.10f), 0.03f);
            SetPaint(b, dark, 0.4f);
            AddTube(b, At(x - 0.09f, y - 0.86f, z + 0.20f), At(x + 0.09f, y - 0.86f, z + 0.20f), 0.055f, 0.055f, 14, true);     // The rocket.
        }
    }
    AddBelts(b, head);
}

void AddSeatRow(MeshBuilder *b, int seats, float width, Color color, bool plain) {
    float pitch = width / (float)seats;
    SetPaint(b, alloy, 0.5f);
    for (int side = -1; side <= 1; side += 2) AddBox(b, At(width * 0.33f * (float)side, 0.18f, 0), At(0.04f, 0.36f, 0.34f));
    for (int i = 0; i < seats; i++) {
        float x = -width * 0.5f + pitch * ((float)i + 0.5f);
        SetPaint(b, color, 0.15f);
        if (plain) {
            AddBox(b, At(x, 0.42f, -0.02f), At(pitch * 0.86f, 0.12f, 0.44f));
            AddBox(b, At(x, 0.80f, 0.23f), At(pitch * 0.84f, 0.66f, 0.09f));
            SetPaint(b, white, 0.15f);
            AddQuad(b, At(x - pitch * 0.3f, 0.96f, 0.180f), At(x + pitch * 0.3f, 0.96f, 0.180f), At(x + pitch * 0.3f, 1.12f, 0.180f), At(x - pitch * 0.3f, 1.12f, 0.180f), At(0, 0, -1));
            continue;
        }
        AddCasting(b, At(x, 0.42f, -0.02f), At(pitch * 0.88f, 0.12f, 0.44f), 0.03f);
        AddCasting(b, At(x, 0.80f, 0.23f), At(pitch * 0.86f, 0.66f, 0.09f), 0.03f);
        SetPaint(b, white, 0.15f);      // The cloth of the headrest.
        AddBox(b, At(x, 1.04f, 0.183f), At(pitch * 0.60f, 0.16f, 0.012f));
    }
    SetPaint(b, dark, 0.4f);
    for (int i = 0; i <= seats; i += plain ? seats : 1) AddBox(b, At(-width * 0.5f + pitch * (float)i, 0.60f, 0.0f), At(0.04f, 0.05f, 0.38f));
}

void AddStretcher(MeshBuilder *b) {
    SetPaint(b, alloy, 0.7f);
    for (int side = -1; side <= 1; side += 2) {
        float x = 0.27f * (float)side;
        AddTube(b, At(x, 0.40f, -0.95f), At(x, 0.40f, 0.95f), 0.017f, 0.017f, 8, true);
        AddTube(b, At(x, 0.40f, -0.60f), At(x, 0.08f, 0.45f), 0.014f, 0.014f, 8, true);
        AddTube(b, At(x, 0.40f, 0.60f), At(x, 0.08f, -0.45f), 0.014f, 0.014f, 8, true);
        AddTube(b, At(x, 0.40f, 0.10f), At(x, 0.56f, 0.10f), 0.011f, 0.011f, 6, false);
        AddTube(b, At(x, 0.40f, 0.62f), At(x, 0.56f, 0.62f), 0.011f, 0.011f, 6, false);
        AddTube(b, At(x, 0.56f, 0.10f), At(x, 0.56f, 0.62f), 0.013f, 0.013f, 6, true);
    }
    for (int i = 0; i < 4; i++) {
        float x = i % 2 == 0 ? 0.27f : -0.27f, z = i < 2 ? 0.45f : -0.45f;
        SetPaint(b, black, 0.3f);
        AddTube(b, At(x - 0.018f, 0.06f, z), At(x + 0.018f, 0.06f, z), 0.058f, 0.058f, 16, true);
        SetPaint(b, alloy, 0.7f);
        AddTube(b, At(x - 0.021f, 0.06f, z), At(x + 0.021f, 0.06f, z), 0.026f, 0.026f, 10, true);
    }
    SetPaint(b, (Color){ 226, 128, 40, 255 }, 0.25f);
    AddCasting(b, At(0, 0.455f, 0.30f), At(0.50f, 0.075f, 1.24f), 0.025f);
    Matrix saved = Move(b, MatrixMultiply(MatrixRotateX(28.0f * DEG2RAD), MatrixTranslate(0, 0.455f, -0.30f)));
    AddCasting(b, At(0, 0.0f, -0.32f), At(0.50f, 0.075f, 0.66f), 0.025f);
    SetPaint(b, white, 0.2f);
    AddCasting(b, At(0, 0.06f, -0.52f), At(0.36f, 0.07f, 0.22f), 0.025f);
    b->transform = saved;
    SetPaint(b, dark, 0.3f);
    for (int i = 0; i < 3; i++) AddBox(b, At(0, 0.496f, -0.12f + 0.42f * (float)i), At(0.515f, 0.012f, 0.05f));
    // The monitor and the oxygen that travel with the patient.
    SetPaint(b, (Color){ 210, 214, 60, 255 }, 0.4f);
    AddCasting(b, At(0.0f, 0.20f, 0.62f), At(0.30f, 0.22f, 0.18f), 0.02f);
    SetGlow(b, (Color){ 70, 210, 150, 255 }, 0.8f);
    AddQuad(b, At(-0.10f, 0.14f, 0.712f), At(0.10f, 0.14f, 0.712f), At(0.10f, 0.27f, 0.712f), At(-0.10f, 0.27f, 0.712f), At(0, 0, 1));
    SetPaint(b, white, 0.6f);
    AddTube(b, At(0.0f, 0.22f, -0.62f), At(0.0f, 0.22f, -0.10f), 0.065f, 0.065f, 16, true);
    AddEllipsoid(b, At(0.0f, 0.22f, -0.10f), At(0.065f, 0.065f, 0.05f), 6, 16);
    SetPaint(b, green, 0.5f);
    AddTube(b, At(0.0f, 0.22f, -0.68f), At(0.0f, 0.22f, -0.62f), 0.022f, 0.022f, 8, true);
}

// --- Cargo and airships ----------------------------------------------------

void AddTruck(MeshBuilder *b, Color cab, Color bed) {
    SetPaint(b, dark, 0.3f);
    AddBox(b, At(0, 0.62f, 0), At(0.9f, 0.18f, 5.6f));
    SetPaint(b, cab, 0.5f);
    AddCasting(b, At(0, 1.12f, -2.35f), At(1.9f, 0.70f, 1.05f), 0.10f);
    AddCasting(b, At(0, 1.42f, -1.20f), At(2.1f, 1.35f, 1.35f), 0.12f);
    SetPaint(b, (Color){ 40, 58, 74, 255 }, 0.9f);
    AddBox(b, At(0, 1.74f, -1.86f), At(1.7f, 0.46f, 0.06f));
    for (int side = -1; side <= 1; side += 2) AddBox(b, At(1.04f * (float)side, 1.74f, -1.20f), At(0.05f, 0.44f, 0.80f));
    SetPaint(b, bed, 0.2f);
    AddCasting(b, At(0, 1.66f, 1.20f), At(2.2f, 1.75f, 3.30f), 0.18f);
    SetPaint(b, ShadeColor(bed, 0.8f), 0.2f);
    for (int i = 0; i < 5; i++) AddBox(b, At(0, 1.70f, -0.30f + 0.75f * (float)i), At(2.24f, 1.70f, 0.04f));
    SetPaint(b, white, 0.8f);
    for (int side = -1; side <= 1; side += 2) AddTube(b, At(0.68f * (float)side, 1.12f, -2.90f), At(0.68f * (float)side, 1.12f, -2.84f), 0.12f, 0.12f, 14, true);
    for (int i = 0; i < 6; i++) {
        float s = i % 2 == 0 ? 1.0f : -1.0f, z = i < 2 ? -2.05f : i < 4 ? 1.00f : 2.15f;
        SetPaint(b, black, 0.2f);
        AddTube(b, At(s * 0.78f, 0.48f, z), At(s * 1.08f, 0.48f, z), 0.48f, 0.48f, 22, true);
        SetPaint(b, alloy, 0.4f);
        AddTube(b, At(s * 1.07f, 0.48f, z), At(s * 1.10f, 0.48f, z), 0.22f, 0.20f, 14, true);
    }
}

void AddCrate(MeshBuilder *b, Vector3 size, Color color) {
    SetPaint(b, color, 0.15f);
    AddBox(b, At(0, size.y * 0.5f, 0), At(size.x * 0.96f, size.y * 0.96f, size.z * 0.96f));
    SetPaint(b, ShadeColor(color, 0.72f), 0.15f);
    int slats = (int)ClampF(roundf(size.z / 0.9f), 2.0f, 8.0f);
    for (int i = 0; i <= slats; i++) AddBox(b, At(0, size.y * 0.5f, (-0.48f + 0.96f * (float)i / (float)slats) * size.z), At(size.x, size.y, 0.10f));
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 2; k++) AddBox(b, At(size.x * 0.48f * (float)side, k == 0 ? 0.06f : size.y - 0.06f, 0), At(0.08f, 0.12f, size.z));
}

void AddBombLauncher(MeshBuilder *b, float length) {
    SetPaint(b, alloy, 0.6f);
    AddTube(b, At(0, 0, 0), At(0, 0, length), 0.12f, 0.12f, 20, true);
    AddFlange(b, 0.34f, 0.10f, 0.07f, 12, iron);
    AddFlange(b, 0.34f, length - 0.10f, 0.07f, 12, iron);
    for (int i = 0; i < 8; i++) {
        Matrix saved = Move(b, MatrixRotateZ((float)i * 45.0f * DEG2RAD));
        SetPaint(b, iron, 0.5f);
        AddBox(b, At(0.24f, 0, length * 0.5f), At(0.18f, 0.08f, length * 0.62f));
        SetPaint(b, (Color){ 104, 112, 102, 255 }, 0.3f);
        AddTube(b, At(0.50f, 0, length * 0.14f), At(0.50f, 0, length * 0.28f), 0.04f, 0.15f, 14, false);
        AddTube(b, At(0.50f, 0, length * 0.28f), At(0.50f, 0, length * 0.70f), 0.15f, 0.15f, 14, false);
        AddTube(b, At(0.50f, 0, length * 0.70f), At(0.50f, 0, length * 0.88f), 0.15f, 0.08f, 14, true);
        SetPaint(b, brass, 0.4f);
        AddTube(b, At(0.50f, 0, length * 0.31f), At(0.50f, 0, length * 0.33f), 0.153f, 0.153f, 14, false);
        SetPaint(b, dark, 0.4f);
        for (int k = 0; k < 4; k++) {
            float a = PI * (0.25f + 0.5f * (float)k);
            AddBox(b, At(0.50f + cosf(a) * 0.14f, sinf(a) * 0.14f, length * 0.83f), At(0.10f, 0.10f, length * 0.07f));
        }
        b->transform = saved;
    }
}

void AddGasCell(MeshBuilder *b, float length, float front, float back) {
    const Color skin = { 206, 192, 158, 255 };
    enum { STEPS = 6, SIDES = 24 };
    SetPaint(b, skin, 0.25f);
    Vector2 edge[STEPS + 1];
    for (int i = 0; i <= STEPS; i++) {
        float t = (float)i / (float)STEPS, bulge = 1.0f - powf(fabsf(t * 2.0f - 1.0f), 6.0f) * 0.22f;
        edge[i] = (Vector2){ t * length, Lerp(front, back, t) * bulge };
    }
    for (int i = 0; i < STEPS; i++) AddTube(b, At(0, 0, edge[i].x), At(0, 0, edge[i + 1].x), edge[i].y, edge[i + 1].y, SIDES, i == 0 || i == STEPS - 1);
    // The net that passes the lift on to the frame.
    SetPaint(b, (Color){ 150, 134, 104, 255 }, 0.2f);
    float wide = (front + back) * 0.5f;
    for (int i = 0; i < 12; i++) {
        float a = (float)i / 12.0f * 2.0f * PI;
        for (int k = 0; k < STEPS; k++) AddTube(b, Around(a, edge[k].y * 1.005f, edge[k].x), Around(a, edge[k + 1].y * 1.005f, edge[k + 1].x), wide * 0.006f, wide * 0.006f, 4, false);
    }
    SetPaint(b, brass, 0.5f);       // The valves, above.
    AddTube(b, At(0, wide * 0.96f, length * 0.5f), At(0, wide * 1.04f, length * 0.5f), wide * 0.06f, wide * 0.05f, 14, true);
}
