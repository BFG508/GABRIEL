// The logo of Zoriox Entertainment. The Z is for Zeus, with his bolt as its
// diagonal, and the belt of Orion crosses it, so there is an X inside. These are
// the shapes of brand/zoriox.svg.
#include "studio.h"
#include "canvas.h"
#include "raymath.h"
#include <math.h>

typedef struct Facet { signed char x[4], y[4]; Color color; } Facet;        // With three corners the last one repeats.

static const Color NIGHT = { 7, 14, 38, 255 };

static const Facet TOP_BAR[] = {
    { { -42, 44, 29, -30 }, { -50, -50, -34, -34 }, { 227, 240, 252, 255 } },
    { { -42, -30, -42, -42 }, { -50, -34, -34, -34 }, { 118, 178, 238, 255 } },
};
static const Facet LOW_BAR[] = {
    { { 42, -44, -29, 30 }, { 50, 50, 34, 34 }, { 156, 203, 245, 255 } },
    { { 42, 30, 42, 42 }, { 50, 34, 34, 34 }, { 58, 127, 203, 255 } },
};
static const Facet BOLT[] = {       // From the top to the bottom, as it falls.
    { { 44, 12, 29, 29 }, { -50, -34, -34, -34 }, { 255, 224, 138, 255 } },
    { { 12, 29, 3, 3 }, { -34, -34, -7, -7 }, { 255, 224, 138, 255 } },
    { { 12, 3, -19, -19 }, { -34, -7, 7, 7 }, { 255, 194, 66, 255 } },
    { { 3, 19, -19, -19 }, { -7, -7, 7, 7 }, { 255, 224, 138, 255 } },
    { { 19, -3, -19, -19 }, { -7, 7, 7, 7 }, { 232, 156, 28, 255 } },
    { { 19, -3, -29, -29 }, { -7, 7, 34, 34 }, { 255, 194, 66, 255 } },
    { { 19, -29, -12, -12 }, { -7, 34, 34, 34 }, { 232, 156, 28, 255 } },
    { { -29, -12, -44, -44 }, { 34, 34, 50, 50 }, { 232, 156, 28, 255 } },
};

// The shapes overlap, so they come out of the night with their color instead of their transparency.
static Color Appear(Color color, float amount) { return ColorLerp(NIGHT, color, amount); }

static float GetStep(float time, float from, float length) { return SmoothStep(from, from + length, time); }

static void DrawFacet(const Facet *f, Vector2 at, float scale, float amount) {
    if (amount <= 0.0f) return;
    Vector2 p[4];
    for (int i = 0; i < 4; i++) p[i] = (Vector2){ at.x + (float)f->x[i] * scale, at.y + (float)f->y[i] * scale };
    Color color = Appear(f->color, amount);
    FillTriangle2(p[0], p[1], p[2], color);
    if (f->x[3] != f->x[2] || f->y[3] != f->y[2]) FillTriangle2(p[0], p[2], p[3], color);
}

// --- The name --------------------------------------------------------------
// Its letters are straight cuts and circles, 1 unit tall, and only these exist.

typedef struct Pen { float x, y, size, weight; Color color; } Pen;

static void Cut(const Pen *pen, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3) {
    Vector2 a = { pen->x + x0 * pen->size, pen->y + y0 * pen->size }, b = { pen->x + x1 * pen->size, pen->y + y1 * pen->size };
    Vector2 c = { pen->x + x2 * pen->size, pen->y + y2 * pen->size }, d = { pen->x + x3 * pen->size, pen->y + y3 * pen->size };
    FillTriangle2(a, b, c, pen->color);
    FillTriangle2(a, c, d, pen->color);
}

static void Post(const Pen *pen, float x) { Cut(pen, x, 0.0f, x + pen->weight, 0.0f, x + pen->weight, 1.0f, x, 1.0f); }
static void Beam(const Pen *pen, float x0, float x1, float y) { Cut(pen, x0, y, x1, y, x1, y + pen->weight, x0, y + pen->weight); }
// A leaning stroke with flat ends, `wide` across.
static void Lean(const Pen *pen, float x0, float y0, float x1, float y1, float wide) { Cut(pen, x0, y0, x0 + wide, y0, x1 + wide, y1, x1, y1); }

// Part of a ring. It turns clockwise, and 0 degrees is at the right.
static void Bend(const Pen *pen, float x, float y, float radius, float from, float to) {
    const float inner = radius - pen->weight * 0.5f, outer = radius + pen->weight * 0.5f;
    const int steps = (int)((to - from) / 5.0f);
    for (int i = 0; i < steps; i++) {
        float a = Lerp(from, to, (float)i / (float)steps) * DEG2RAD, b = Lerp(from, to, (float)(i + 1) / (float)steps) * DEG2RAD;
        Cut(pen, x + cosf(a) * inner, y + sinf(a) * inner, x + cosf(a) * outer, y + sinf(a) * outer, x + cosf(b) * outer, y + sinf(b) * outer, x + cosf(b) * inner, y + sinf(b) * inner);
    }
}

static float GetLetterWidth(char letter, float weight) {
    switch (letter) {
        case 'Z': return 0.80f;
        case 'O': return 1.04f;
        case 'I': return weight;
        case 'E': return 0.56f;
        case 'T': return 0.66f;
        case 'M': return 0.90f;
        case 'X': case 'A': return 0.84f;
        case 'R': case 'N': default: return 0.74f;
    }
}

static void DrawLetter(const Pen *pen, char letter) {
    const float w = pen->weight, width = GetLetterWidth(letter, w);
    switch (letter) {
        case 'Z': {
            const float wide = w * 1.32f, lean = width - wide;
            Cut(pen, 0.0f, 0.0f, width, 0.0f, width - lean * w, w, 0.0f, w);
            Cut(pen, lean - lean * w, w, width - lean * w, w, wide + lean * w, 1.0f - w, lean * w, 1.0f - w);
            Cut(pen, lean * w, 1.0f - w, width, 1.0f - w, width, 1.0f, 0.0f, 1.0f);
            break;
        }
        case 'O': Bend(pen, width * 0.5f, 0.5f, 0.512f - w * 0.5f, 0.0f, 360.0f); break;
        case 'R':
            Post(pen, 0.0f);
            Beam(pen, w, 0.38f, 0.0f);
            Beam(pen, w, 0.38f, 0.60f - w);
            Bend(pen, 0.38f, 0.30f, (0.60f - w) * 0.5f, -90.0f, 90.0f);
            Lean(pen, 0.32f, 0.56f, width - w * 1.25f, 1.0f, w * 1.25f);
            break;
        case 'I': Post(pen, 0.0f); break;
        case 'X': Lean(pen, 0.0f, 0.0f, width - w * 1.28f, 1.0f, w * 1.28f); Lean(pen, width - w * 1.28f, 0.0f, 0.0f, 1.0f, w * 1.28f); break;
        case 'E': Post(pen, 0.0f); Beam(pen, w, width, 0.0f); Beam(pen, w, 0.48f, 0.5f - w * 0.5f); Beam(pen, w, width, 1.0f - w); break;
        case 'N': Post(pen, 0.0f); Post(pen, width - w); Lean(pen, 0.0f, 0.0f, width - w * 1.15f, 1.0f, w * 1.15f); break;
        case 'T': Beam(pen, 0.0f, width, 0.0f); Post(pen, (width - w) * 0.5f); break;
        case 'A':
            Lean(pen, (width - w * 1.1f) * 0.5f, 0.0f, 0.0f, 1.0f, w * 1.1f);
            Lean(pen, (width - w * 1.1f) * 0.5f, 0.0f, width - w * 1.1f, 1.0f, w * 1.1f);
            Beam(pen, 0.17f, width - 0.17f, 0.62f);
            break;
        case 'M':
            Post(pen, 0.0f);
            Post(pen, width - w);
            Lean(pen, 0.0f, 0.0f, (width - w * 1.1f) * 0.5f, 0.74f, w * 1.1f);
            Lean(pen, width - w * 1.1f, 0.0f, (width - w * 1.1f) * 0.5f, 0.74f, w * 1.1f);
            break;
        default: break;
    }
}

static void DrawName(const char *name, float x, float y, float size, float weight, float gap, Color color) {
    float width = -gap;
    for (const char *c = name; *c != '\0'; c++) width += GetLetterWidth(*c, weight) + gap;
    Pen pen = { x - width * size * 0.5f, y, size, weight, color };
    for (const char *c = name; *c != '\0'; c++) {
        DrawLetter(&pen, *c);
        pen.x += (GetLetterWidth(*c, weight) + gap) * size;
    }
}

// --- The screen ------------------------------------------------------------

void DrawStudio(float time) {
    Vector2 size = GetCanvasSize();
    float unit = fminf(size.x / 960.0f, size.y / 540.0f);
    Vector2 mark = { size.x * 0.5f, size.y * 0.5f - 62.0f * unit };
    float scale = 1.95f * unit;
    FillRect((Rectangle){ 0.0f, 0.0f, size.x, size.y }, NIGHT);

    // The two bars slide in, the bolt falls between them, and the stars light up where it hit.
    float bars = GetStep(time, 0.0f, 0.30f);
    Vector2 slide = { (1.0f - bars) * 40.0f * unit, 0.0f };
    for (int i = 0; i < COUNT_OF(TOP_BAR); i++) DrawFacet(&TOP_BAR[i], Vector2Subtract(mark, slide), scale, bars);
    for (int i = 0; i < COUNT_OF(LOW_BAR); i++) DrawFacet(&LOW_BAR[i], Vector2Add(mark, slide), scale, bars);
    for (int i = 0; i < COUNT_OF(BOLT); i++) DrawFacet(&BOLT[i], mark, scale, GetStep(time, 0.26f + 0.018f * (float)i, 0.05f));
    static const Vector2 belt[3] = { { -27.0f, -15.0f }, { 0.0f, 0.0f }, { 27.0f, 15.0f } };
    for (int i = 0; i < 3; i++) {
        float light = GetStep(time, 0.46f + 0.07f * (float)i, 0.14f);
        Vector2 star = Vector2Add(mark, Vector2Scale(belt[i], scale));
        if (i == 1) FillDot(star, 8.2f * scale * light, NIGHT);
        FillDot(star, 5.4f * scale * light, COLOR_IVORY);
    }

    float name = GetStep(time, 0.50f, STUDIO_ENTRY - 0.50f), rise = (1.0f - name) * 10.0f * unit;
    DrawName("ZORIOX", mark.x, mark.y + 142.0f * unit + rise, 58.0f * unit, 0.17f, 0.27f, Appear(COLOR_IVORY, name));
    DrawName("ENTERTAINMENT", mark.x, mark.y + 229.0f * unit + rise, 17.4f * unit, 0.14f, 0.62f, Appear(COLOR_MUTED, name));
}
