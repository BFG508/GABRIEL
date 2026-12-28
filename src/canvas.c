#include "canvas.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "rlgl.h"
#include "shaders.h"

// Blue from the darkest panel to the sliders, and one warm color for the main action of each screen.
const Color COLOR_INK = { 8, 28, 62, 255 }, COLOR_PANEL = { 14, 44, 92, 255 }, COLOR_RAISED = { 24, 68, 134, 255 }, COLOR_LINE = { 52, 96, 160, 255 };
const Color COLOR_IVORY = { 244, 248, 253, 255 }, COLOR_MUTED = { 170, 196, 230, 255 }, COLOR_ACCENT = { 102, 191, 255, 255 }, COLOR_ACTION = { 255, 194, 66, 255 }, COLOR_ORANGE = { 255, 106, 61, 255 }, COLOR_SKY = { 92, 200, 232, 255 };
const Color COLOR_GOLD = { 255, 200, 87, 255 }, COLOR_GREEN = { 122, 214, 138, 255 }, COLOR_RED = { 240, 84, 76, 255 }, COLOR_SILVER = { 200, 208, 216, 255 }, COLOR_BRONZE = { 205, 140, 94, 255 };

// --- The font --------------------------------------------------------------
// Each glyph is a set of pen strokes on a grid where capitals are 7 units tall.
//   M x,y    move the pen             L x,y    draw a line
//   A cx,cy,rx,ry,from,to             continue with an arc (degrees)
//   a cx,cy,rx,ry,from,to             start a new stroke with an arc

typedef struct GlyphSource { float width; const char *strokes; } GlyphSource;

static const GlyphSource glyphSources[96] = {
    ['!' - 32] = { 0.0f, "M0,7L0,2.3M0,0.1L0,0.12" },
    ['"' - 32] = { 1.8f, "M0,7L0,5.2M1.8,7L1.8,5.2" },
    ['#' - 32] = { 5.0f, "M1.5,0.4L2.2,6.6M3.4,0.4L4.1,6.6M0.3,4.6L5,4.6M0,2.4L4.7,2.4" },
    ['$' - 32] = { 4.4f, "a2.2,5.1,2.1,1.55,30,270A2.2,1.95,2.2,1.6,90,-150M2.2,7.6L2.2,-0.6" },
    ['%' - 32] = { 6.4f, "a1.4,5.4,1.4,1.6,0,360a5,1.6,1.4,1.6,0,360M5.4,7L1,0" },
    ['&' - 32] = { 5.2f, "M5.2,0L1.1,4.6A2.1,5.6,1.4,1.4,215,-45L1.2,3.4A1.9,1.8,1.9,1.8,130,330L5.1,3" },
    ['\'' - 32] = { 0.0f, "M0,7L0,5.2" },
    ['(' - 32] = { 1.7f, "a3.4,3.2,3.4,5.2,125,235" },
    [')' - 32] = { 1.7f, "a-1.7,3.2,3.4,5.2,55,-55" },
    ['*' - 32] = { 3.2f, "M1.6,7L1.6,3.8M0.2,6.2L3,4.6M3,6.2L0.2,4.6" },
    ['+' - 32] = { 4.2f, "M2.1,5.4L2.1,1.2M0,3.3L4.2,3.3" },
    [',' - 32] = { 0.4f, "M0.4,0.2L0,-1.3" },
    ['-' - 32] = { 2.6f, "M0,3L2.6,3" },
    ['.' - 32] = { 0.0f, "M0,0.1L0,0.12" },
    ['/' - 32] = { 3.2f, "M0,-0.6L3.2,7.4" },
    ['0' - 32] = { 4.4f, "a2.2,3.5,2.2,3.5,0,360" },
    ['1' - 32] = { 4.4f, "M0.9,5.6L2.7,7L2.7,0" },
    ['2' - 32] = { 4.4f, "a2.2,4.95,2.05,2.05,165,-38L0.1,0L4.4,0" },
    ['3' - 32] = { 4.4f, "a2.1,5.25,1.85,1.75,150,-90A2.1,1.75,2.2,1.75,90,-150" },
    ['4' - 32] = { 4.4f, "M3.3,0L3.3,7L0,2L4.5,2" },
    ['5' - 32] = { 4.4f, "M3.9,7L0.75,7L0.45,3.85A2.1,2.25,2.25,2.25,133,-150" },
    ['6' - 32] = { 4.4f, "a2.2,2.2,2.15,2.2,0,360a4.25,2.2,4.2,4.8,180,104" },
    ['7' - 32] = { 4.4f, "M0.1,7L4.3,7L1.5,0" },
    ['8' - 32] = { 4.4f, "a2.2,5.35,1.8,1.65,0,360a2.2,1.85,2.2,1.85,0,360" },
    ['9' - 32] = { 4.4f, "a2.2,4.8,2.15,2.2,0,360a0.15,4.8,4.2,4.8,0,-76" },
    [':' - 32] = { 0.0f, "M0,4.4L0,4.42M0,0.5L0,0.52" },
    [';' - 32] = { 0.4f, "M0.4,4.4L0.4,4.42M0.4,0.2L0,-1.3" },
    ['<' - 32] = { 3.6f, "M3.6,5.8L0,3.3L3.6,0.8" },
    ['=' - 32] = { 4.0f, "M0,4.4L4,4.4M0,2.2L4,2.2" },
    ['>' - 32] = { 3.6f, "M0,5.8L3.6,3.3L0,0.8" },
    ['?' - 32] = { 3.8f, "a1.9,5.1,1.9,1.9,165,-50L1.9,2.7L1.9,2.2M1.9,0.1L1.9,0.12" },
    ['@' - 32] = { 7.0f, "a3.5,2.8,1.6,1.7,0,360M5.1,4.4L5.1,2.2A6,2.2,0.9,1.1,180,360L6.9,3.2A3.5,3,3.5,3.9,0,300" },
    ['A' - 32] = { 5.2f, "M0,0L2.6,7L5.2,0M0.9,2.3L4.3,2.3" },
    ['B' - 32] = { 4.5f, "M2.4,3.7L0,3.7M0,0L0,7L2.4,7A2.4,5.35,1.65,1.65,90,-90L2.6,3.7A2.6,1.85,1.9,1.85,90,-90L0,0" },
    ['C' - 32] = { 5.3f, "a3.2,3.5,3.2,3.5,48,312" },
    ['D' - 32] = { 5.2f, "M0,0L0,7L1.8,7A1.8,3.5,3.4,3.5,90,-90L0,0" },
    ['E' - 32] = { 4.0f, "M4,7L0,7L0,0L4,0M0,3.6L3.4,3.6" },
    ['F' - 32] = { 3.8f, "M3.9,7L0,7L0,0M0,3.4L3.3,3.4" },
    ['G' - 32] = { 6.0f, "a3.2,3.5,3.2,3.5,48,350L6.35,3.3L3.6,3.3" },
    ['H' - 32] = { 5.0f, "M0,0L0,7M5,0L5,7M0,3.6L5,3.6" },
    ['I' - 32] = { 0.0f, "M0,0L0,7" },
    ['J' - 32] = { 3.4f, "M3.4,7L3.4,1.9A1.7,1.9,1.7,1.9,0,-160" },
    ['K' - 32] = { 4.7f, "M0,0L0,7M4.5,7L0,2.5M1.7,4.2L4.7,0" },
    ['L' - 32] = { 3.8f, "M0,7L0,0L3.8,0" },
    ['M' - 32] = { 6.2f, "M0,0L0,7L3.1,2.4L6.2,7L6.2,0" },
    ['N' - 32] = { 5.0f, "M0,0L0,7L5,0L5,7" },
    ['O' - 32] = { 6.4f, "a3.2,3.5,3.2,3.5,0,360" },
    ['P' - 32] = { 4.4f, "M0,0L0,7L2.4,7A2.4,5,2,2,90,-90L0,3" },
    ['Q' - 32] = { 6.4f, "a3.2,3.5,3.2,3.5,0,360M4,1.8L6.2,-0.5" },
    ['R' - 32] = { 4.6f, "M0,0L0,7L2.4,7A2.4,5,2,2,90,-90L0,3M2.3,3L4.6,0" },
    ['S' - 32] = { 4.5f, "a2.25,5.25,2.1,1.75,28,270A2.25,1.75,2.25,1.75,90,-152" },
    ['T' - 32] = { 5.0f, "M0,7L5,7M2.5,7L2.5,0" },
    ['U' - 32] = { 5.0f, "M0,7L0,2.5A2.5,2.5,2.5,2.5,180,360L5,7" },
    ['V' - 32] = { 5.2f, "M0,7L2.6,0L5.2,7" },
    ['W' - 32] = { 7.8f, "M0,7L1.95,0L3.9,6L5.85,0L7.8,7" },
    ['X' - 32] = { 4.8f, "M0,7L4.8,0M4.8,7L0,0" },
    ['Y' - 32] = { 5.0f, "M0,7L2.5,3.3L5,7M2.5,3.3L2.5,0" },
    ['Z' - 32] = { 4.6f, "M0.1,7L4.6,7L0,0L4.7,0" },
    ['[' - 32] = { 1.6f, "M1.6,8L0,8L0,-1.4L1.6,-1.4" },
    ['\\' - 32] = { 3.2f, "M0,7.4L3.2,-0.6" },
    [']' - 32] = { 1.6f, "M0,8L1.6,8L1.6,-1.4L0,-1.4" },
    ['^' - 32] = { 3.6f, "M0,4.4L1.8,7L3.6,4.4" },
    ['_' - 32] = { 4.4f, "M0,-0.8L4.4,-0.8" },
    ['`' - 32] = { 1.0f, "M0,7.2L1,5.9" },
    ['a' - 32] = { 4.0f, "a2,2.5,2,2.5,0,360M4,5L4,0" },
    ['b' - 32] = { 4.0f, "M0,7.4L0,0a2,2.5,2,2.5,0,360" },
    ['c' - 32] = { 3.6f, "a2.1,2.5,2.1,2.5,48,312" },
    ['d' - 32] = { 4.0f, "a2,2.5,2,2.5,0,360M4,7.4L4,0" },
    ['e' - 32] = { 4.1f, "M0.1,2.6L4.1,2.6A2.08,2.5,2.05,2.5,0,314" },
    ['f' - 32] = { 2.4f, "M1,0L1,5.9A2.4,5.9,1.4,1.5,180,92M0,4.7L2.4,4.7" },
    ['g' - 32] = { 4.0f, "a2,2.5,2,2.5,0,360M4,5L4,-0.2A2,-0.2,2,2,0,-150" },
    ['h' - 32] = { 3.9f, "M0,0L0,7.4M0,3A1.95,3,1.95,2,180,0L3.9,0" },
    ['i' - 32] = { 0.0f, "M0,0L0,5M0,6.95L0,6.97" },
    ['j' - 32] = { 1.2f, "M1.2,5L1.2,-0.7A-0.1,-0.7,1.3,1.5,0,-85M1.2,6.95L1.2,6.97" },
    ['k' - 32] = { 3.6f, "M0,0L0,7.4M3.4,5L0,1.8M1.3,3L3.7,0" },
    ['l' - 32] = { 0.0f, "M0,0L0,7.4" },
    ['m' - 32] = { 6.4f, "M0,0L0,5M0,3.2A1.6,3.2,1.6,1.8,180,0L3.2,0M3.2,3.2A4.8,3.2,1.6,1.8,180,0L6.4,0" },
    ['n' - 32] = { 3.9f, "M0,0L0,5M0,3A1.95,3,1.95,2,180,0L3.9,0" },
    ['o' - 32] = { 4.2f, "a2.1,2.5,2.1,2.5,0,360" },
    ['p' - 32] = { 4.0f, "M0,5L0,-2.2a2,2.5,2,2.5,0,360" },
    ['q' - 32] = { 4.0f, "a2,2.5,2,2.5,0,360M4,5L4,-2.2" },
    ['r' - 32] = { 2.3f, "M0,0L0,5M0,3A1.95,3,1.95,2,180,72" },
    ['s' - 32] = { 3.3f, "a1.65,3.75,1.5,1.25,28,270A1.65,1.25,1.65,1.25,90,-152" },
    ['t' - 32] = { 2.4f, "M1,6.6L1,1.4A2.3,1.4,1.3,1.4,180,272M0,4.8L2.4,4.8" },
    ['u' - 32] = { 3.9f, "M0,5L0,2A1.95,2,1.95,2,180,360M3.9,5L3.9,0" },
    ['v' - 32] = { 4.0f, "M0,5L2,0L4,5" },
    ['w' - 32] = { 6.0f, "M0,5L1.5,0L3,4.3L4.5,0L6,5" },
    ['x' - 32] = { 3.7f, "M0,5L3.7,0M3.7,5L0,0" },
    ['y' - 32] = { 4.0f, "M0,5L2.05,0.2M4,5L1.2,-2.1" },
    ['z' - 32] = { 3.5f, "M0,5L3.5,5L0,0L3.6,0" },
    ['{' - 32] = { 2.0f, "M2,8L1.2,7.6L1,6.5L1,4.2L0,3.3L1,2.4L1,0L1.2,-1L2,-1.4" },
    ['|' - 32] = { 0.0f, "M0,8L0,-1.4" },
    ['}' - 32] = { 2.0f, "M0,8L0.8,7.6L1,6.5L1,4.2L2,3.3L1,2.4L1,0L0.8,-1L0,-1.4" },
    ['~' - 32] = { 4.2f, "a1.1,3,1.1,0.9,180,20L3.1,2.7A3.3,3,0.9,0.7,220,360" },
    [127 - 32] = { 2.0f, "a1,6,1,1,0,360" },
};

#define ATLAS_COLUMNS 12
#define ATLAS_ROWS 8
#define CELL 80
#define UNITS_PER_CELL 12.0f        // Grid units covered by one cell.
#define CELL_LEFT 1.9f              // Grid units left of and below the glyph origin.
#define CELL_DOWN 3.0f
#define SPREAD 1.15f                // How far the distance field reaches, in grid units.
#define PEN 0.40f                   // Half width of the regular pen.
#define SIDE_BEARING 0.86f
#define SPACE_WIDTH 2.7f
#define MAX_SEGMENTS 128
#define DISC_X 64.0f                // Center of the disc, below the letters.
#define DISC_Y (ATLAS_ROWS * CELL + 64.0f)
#define DISC_RADIUS 40.0f
#define DISC_SPREAD 16.0f           // Pixels from half to full value.

typedef struct Segment { Vector2 a, b; } Segment;

// Letters and shapes share one texture and one shader, so the whole interface
// reaches the graphics card in very few calls.
static Texture2D atlas;
static Shader shader;
static bool drawing;
static float scale = 1.0f, groupAlpha = 1.0f;
static Vector2 groupShift;          // Pixels.
static Vector2 canvasSize = { 1120.0f, 630.0f };
static float insets[4];

static float ReadNumber(const char **text) {
    while (**text == ',' || **text == ' ') (*text)++;
    char *end = NULL;
    float value = strtof(*text, &end);
    *text = end;
    return value;
}

static int ParseStrokes(const char *text, Segment *segments) {
    int count = 0;
    Vector2 pen = { 0 };
    while (text != NULL && *text != '\0') {
        char command = *text++;
        if (command == 'M' || command == 'L') {
            Vector2 next;
            next.x = ReadNumber(&text);
            next.y = ReadNumber(&text);
            if (command == 'L' && count < MAX_SEGMENTS) segments[count++] = (Segment){ pen, next };
            pen = next;
        } else {
            float v[6];
            for (int i = 0; i < 6; i++) v[i] = ReadNumber(&text);
            int steps = (int)(fabsf(v[5] - v[4]) / 14.0f) + 2;
            for (int i = 0; i <= steps; i++) {
                float a = Lerp(v[4], v[5], (float)i / (float)steps) * DEG2RAD;
                Vector2 next = { v[0] + cosf(a) * v[2], v[1] + sinf(a) * v[3] };
                if ((i > 0 || command == 'A') && count < MAX_SEGMENTS) segments[count++] = (Segment){ pen, next };
                pen = next;
            }
        }
    }
    return count;
}

static float DistanceToSegment(Vector2 p, const Segment *s) {
    Vector2 ab = Vector2Subtract(s->b, s->a), ap = Vector2Subtract(p, s->a);
    float t = Saturate(Vector2DotProduct(ap, ab) / fmaxf(Vector2DotProduct(ab, ab), 1.0e-6f));
    return Vector2Distance(p, Vector2Add(s->a, Vector2Scale(ab, t)));
}

// The atlas stores distances to the pen strokes, so text stays sharp at every size.
static void BuildAtlas(void) {
    static Segment segments[MAX_SEGMENTS];
    const int width = ATLAS_COLUMNS * CELL, height = ATLAS_ROWS * CELL + 128;
    unsigned char *pixels = (unsigned char *)MemAlloc((unsigned int)(width * height));
    if (pixels == NULL) return;
    for (int g = 0; g < 96; g++) {
        int count = ParseStrokes(glyphSources[g].strokes, segments);
        int left = g % ATLAS_COLUMNS * CELL, top = g / ATLAS_COLUMNS * CELL;
        for (int y = 0; count > 0 && y < CELL; y++) {
            for (int x = 0; x < CELL; x++) {
                Vector2 p = { ((float)x + 0.5f) / CELL * UNITS_PER_CELL - CELL_LEFT, UNITS_PER_CELL - ((float)y + 0.5f) / CELL * UNITS_PER_CELL - CELL_DOWN };
                float distance = 1.0e6f;
                for (int s = 0; s < count; s++) distance = fminf(distance, DistanceToSegment(p, &segments[s]));
                float value = Saturate(1.0f - distance / SPREAD);
                pixels[(top + y) * width + left + x] = (unsigned char)(value * 255.0f + 0.5f);
            }
        }
    }
    // A disc that stores the distance to its edge. Every rounded shape is a piece of it.
    for (int y = 0; y < 128; y++) {
        for (int x = 0; x < 128; x++) {
            float d = Vector2Distance((Vector2){ (float)x + 0.5f, (float)y + 0.5f }, (Vector2){ 64.0f, 64.0f });
            pixels[(ATLAS_ROWS * CELL + y) * width + x] = (unsigned char)(Saturate(0.5f + (DISC_RADIUS - d) / (2.0f * DISC_SPREAD)) * 255.0f + 0.5f);
        }
    }
    atlas = LoadTextureFromImage((Image){ pixels, width, height, 1, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE });
    MemFree(pixels);
    SetTextureFilter(atlas, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(atlas, TEXTURE_WRAP_CLAMP);
}

// The normal of each corner carries how sharp the edge is and where it lies.
static const char vertexCode[] = SHADER_VERSION
    "attribute vec3 vertexPosition;\nattribute vec2 vertexTexCoord;\nattribute vec3 vertexNormal;\nattribute vec4 vertexColor;\nuniform mat4 mvp;\n"
    "varying vec2 uv;\nvarying vec2 edge;\nvarying vec4 tint;\n"
    "void main() { uv = vertexTexCoord; edge = vertexNormal.xy / vertexNormal.z; tint = vertexColor; gl_Position = mvp * vec4(vertexPosition, 1.0); }\n";
static const char fragmentCode[] = SHADER_VERSION
    "varying vec2 uv;\nvarying vec2 edge;\nvarying vec4 tint;\nuniform sampler2D texture0;\n"
    "void main() { gl_FragColor = vec4(tint.rgb, tint.a * clamp((texture2D(texture0, uv).r - edge.y) * edge.x + 0.5, 0.0, 1.0)); }\n";

void InitCanvas(void) {
    BuildAtlas();
    shader = LoadShaderFromMemory(vertexCode, fragmentCode);
}

void ShutdownCanvas(void) {
    UnloadTexture(atlas);
    UnloadShader(shader);
    drawing = false;
}

// --- Drawing ---------------------------------------------------------------

void FlushCanvas(void) {
    if (drawing) EndShaderMode();
    drawing = false;
}

void SetCanvasGroup(float alpha, float shiftX, float shiftY) {
    groupAlpha = Saturate(alpha);
    groupShift = (Vector2){ shiftX * scale, shiftY * scale };
}

static void BeginQuads(float sharpness, float threshold) {
    if (!drawing) BeginShaderMode(shader);
    drawing = true;
    rlSetTexture(atlas.id);
    rlBegin(RL_QUADS);
    rlNormal3f(sharpness, threshold, 1.0f);
}

static void SetPen(Color color) { rlColor4ub(color.r, color.g, color.b, (unsigned char)((float)color.a * groupAlpha + 0.5f)); }

static void PutCorner(float x, float y, float u, float v) {
    rlTexCoord2f(u / (float)atlas.width, v / (float)atlas.height);
    rlVertex2f(x + groupShift.x, y + groupShift.y);
}

static void PutQuad(Rectangle source, Rectangle target) {
    float right = target.x + target.width, bottom = target.y + target.height, u = source.x + source.width, v = source.y + source.height;
    PutCorner(target.x, target.y, source.x, source.y);
    PutCorner(target.x, bottom, source.x, v);
    PutCorner(right, bottom, u, v);
    PutCorner(right, target.y, u, source.y);
}

// Four corners in pixels, counterclockwise on the screen, filled without soft edges.
static void PutSolid(const Vector2 *corners, const Color *colors) {
    BeginQuads(2.0f, 0.5f);
    for (int i = 0; i < 4; i++) {
        SetPen(colors[i]);
        PutCorner(corners[i].x, corners[i].y, DISC_X, DISC_Y);
    }
    rlEnd();
}

// --- Layout ----------------------------------------------------------------

void BeginCanvas(float minWidth, float minHeight, float zoom) {
    float width = (float)GetScreenWidth(), height = (float)GetScreenHeight();
    scale = fmaxf(fminf(width / minWidth, height / minHeight) * zoom, 0.1f);
    canvasSize = (Vector2){ width / scale, height / scale };
}

float GetCanvasScale(void) { return scale; }
Vector2 GetCanvasSize(void) { return canvasSize; }
Vector2 ScreenToCanvas(Vector2 point) { return Vector2Scale(point, 1.0f / scale); }

void SetCanvasInsets(float left, float top, float right, float bottom) {
    insets[0] = left;
    insets[1] = top;
    insets[2] = right;
    insets[3] = bottom;
}

Rectangle GetCanvasArea(void) {
    return (Rectangle){ insets[0] / scale, insets[1] / scale, canvasSize.x - (insets[0] + insets[2]) / scale, canvasSize.y - (insets[1] + insets[3]) / scale };
}

void DrawCanvasTexture(Texture2D texture, Rectangle area) {
    FlushCanvas();
    Rectangle target = { area.x * scale + groupShift.x, area.y * scale + groupShift.y, area.width * scale, area.height * scale };
    DrawTexturePro(texture, (Rectangle){ 0.0f, 0.0f, (float)texture.width, (float)texture.height }, target, (Vector2){ 0.0f, 0.0f }, 0.0f, Fade(WHITE, groupAlpha));
}

// --- Text ------------------------------------------------------------------

static int GlyphIndex(char c) {
    int code = (int)(unsigned char)c - 32;
    return code < 0 || code >= 96 ? '?' - 32 : code;
}

// Letters that only the skin of an aircraft needs, so they are not in the atlas:
// six of the Cyrillic alphabet and one of the Spanish one. See canvas.h.
static const GlyphSource paintedSources[] = {
    { 4.5f, "M4,7L0,7L0,0L2.5,0A2.5,2,2,2,-90,90L0,4" },
    { 3.8f, "M0,0L0,7L3.9,7" },
    { 4.9f, "M0,7L2.6,2.4M5,7L1.9,0.9L1.1,0L0.3,0" },
    { 5.3f, "a2.1,3.5,3.2,3.5,132,-132M2.2,3.6L5.3,3.6" },
    { 6.4f, "a3.2,3.6,3.2,2.3,0,360M3.2,7.2L3.2,-0.2" },
    { 5.0f, "M0,0L0.8,0.4L1.5,7L5,7L5,0" },
    { 5.0f, "M0,0L0,7L5,0L5,7M1.1,8.4L1.9,8.9L3.1,8.4L3.9,8.9" },
};

static float GlyphAdvance(char c) { return c == ' ' ? SPACE_WIDTH : glyphSources[GlyphIndex(c)].width + SIDE_BEARING * 2.0f; }

int GetLetterStrokes(char letter, Vector2 *points, int capacity, float *advance) {
    static Segment segments[MAX_SEGMENTS];
    const bool painted = letter > 0 && letter <= COUNT_OF(paintedSources);
    const GlyphSource *source = painted ? &paintedSources[letter - 1] : &glyphSources[GlyphIndex(letter)];
    *advance = painted ? source->width + SIDE_BEARING * 2.0f : GlyphAdvance(letter);
    int count = letter == ' ' ? 0 : ParseStrokes(source->strokes, segments), used = 0;
    for (int i = 0; i < count && used + 1 < capacity; i++) {
        points[used++] = segments[i].a;
        points[used++] = segments[i].b;
    }
    return used;
}

// `size` is the height of a line: capitals take 70 % of it.
float MeasureLabel(const char *text, float size, Weight weight) {
    float width = 0.0f, extra = weight == WEIGHT_BOLD ? 0.26f : 0.0f;
    for (const char *c = text; *c != '\0'; c++) width += GlyphAdvance(*c) + extra;
    return width * size * 0.1f;
}

void DrawLabel(const char *text, float x, float y, float size, Color color, Weight weight, Align align) {
    if (text == NULL || *text == '\0' || color.a == 0 || groupAlpha <= 0.0f) return;
    if (align == ALIGN_CENTER) x -= MeasureLabel(text, size, weight) * 0.5f;
    if (align == ALIGN_RIGHT) x -= MeasureLabel(text, size, weight);
    float unit = size * 0.1f * scale, extra = weight == WEIGHT_BOLD ? 0.26f : 0.0f;
    float pen = weight == WEIGHT_BOLD ? PEN * 1.5f : PEN, threshold = 1.0f - pen / SPREAD;
    float sharpness = fmaxf(SPREAD * unit, 0.52f / threshold);     // A softer edge would tint the whole cell of a tiny letter.
    float penX = roundf(x * scale), baseline = roundf((y + size * 0.85f) * scale);
    BeginQuads(sharpness, threshold);
    SetPen(color);
    for (const char *c = text; *c != '\0'; c++) {
        if (*c != ' ') {
            int g = GlyphIndex(*c);
            Rectangle source = { (float)(g % ATLAS_COLUMNS * CELL), (float)(g / ATLAS_COLUMNS * CELL), CELL, CELL };
            float side = UNITS_PER_CELL * unit;
            Rectangle target = { penX + (SIDE_BEARING - CELL_LEFT) * unit, baseline + CELL_DOWN * unit - side, side, side };
            PutQuad(source, target);
        }
        penX += (GlyphAdvance(*c) + extra) * unit;
    }
    rlEnd();
}

float DrawParagraph(const char *text, float x, float y, float width, float size, Color color, Align align) {
    char line[256];
    float top = y;
    const char *start = text;
    while (*start != '\0') {
        size_t best = 0, i = 0;
        while (true) {
            if (start[i] == '\0' || start[i] == ' ' || start[i] == '\n') {
                size_t length = i < sizeof(line) - 1 ? i : sizeof(line) - 1;
                memcpy(line, start, length);
                line[length] = '\0';
                if (best > 0 && MeasureLabel(line, size, WEIGHT_REGULAR) > width) break;
                best = i;
                if (start[i] != ' ' || i >= sizeof(line) - 1) break;
            }
            i++;
        }
        size_t length = best < sizeof(line) - 1 ? best : sizeof(line) - 1;
        memcpy(line, start, length);
        line[length] = '\0';
        float at = align == ALIGN_CENTER ? x + width * 0.5f : align == ALIGN_RIGHT ? x + width : x;
        DrawLabel(line, at, y, size, color, WEIGHT_REGULAR, align);
        y += size * 1.32f;
        start += best;
        if (*start == ' ' || *start == '\n') start++;
    }
    return y - top;
}

// --- Shapes ----------------------------------------------------------------

static Rectangle ToPixels(Rectangle r) { return (Rectangle){ r.x * scale, r.y * scale, r.width * scale, r.height * scale }; }

static void FillCorners(Rectangle area, Color topLeft, Color bottomLeft, Color bottomRight, Color topRight) {
    Rectangle r = ToPixels(area);
    const Vector2 corners[4] = { { r.x, r.y }, { r.x, r.y + r.height }, { r.x + r.width, r.y + r.height }, { r.x + r.width, r.y } };
    const Color colors[4] = { topLeft, bottomLeft, bottomRight, topRight };
    PutSolid(corners, colors);
}

void FillRect(Rectangle area, Color color) { FillCorners(area, color, color, color, color); }
void FillGradient(Rectangle area, Color top, Color bottom) { FillCorners(area, top, bottom, bottom, top); }
void FillGradientH(Rectangle area, Color left, Color right) { FillCorners(area, left, left, right, right); }

// How the disc of the atlas has to be read to get a corner of this many pixels.
static float GetDiscSharpness(float corner) { return fmaxf(2.0f * DISC_SPREAD * corner / DISC_RADIUS, 1.0f); }

// A rounded rectangle made of nine pieces of a smooth disc. The pieces reach a
// little beyond the shape, to make room for the soft edge.
void FillRound(Rectangle area, float radius, Color color) {
    if (area.width <= 0.0f || area.height <= 0.0f || color.a == 0) return;
    Rectangle r = ToPixels(area);
    float corner = fmaxf(fminf(radius * scale, fminf(r.width, r.height) * 0.5f), 0.25f), edge = fminf(corner * 0.55f, 1.0f), reach = DISC_RADIUS * (1.0f + edge / corner);
    float xs[4] = { r.x - edge, r.x + corner, r.x + r.width - corner, r.x + r.width + edge }, ys[4] = { r.y - edge, r.y + corner, r.y + r.height - corner, r.y + r.height + edge };
    const float cuts[4] = { -reach, 0.0f, 0.0f, reach };
    BeginQuads(GetDiscSharpness(corner), 0.5f);
    SetPen(color);
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) {
            Rectangle target = { xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j] };
            if (target.width <= 0.0f || target.height <= 0.0f) continue;
            PutQuad((Rectangle){ DISC_X + cuts[i], DISC_Y + cuts[j], cuts[i + 1] - cuts[i], cuts[j + 1] - cuts[j] }, target);
        }
    }
    rlEnd();
}

void FillDot(Vector2 center, float radius, Color color) { FillRound((Rectangle){ center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f }, radius, color); }

void FillTriangle2(Vector2 a, Vector2 b, Vector2 c, Color color) {
    const Vector2 p = Vector2Scale(a, scale), q = Vector2Scale(b, scale), r = Vector2Scale(c, scale);
    bool clockwise = (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x) > 0.0f;      // The card skips those.
    const Vector2 corners[4] = { p, clockwise ? r : q, clockwise ? q : r, clockwise ? q : r };
    const Color colors[4] = { color, color, color, color };
    PutSolid(corners, colors);
    if (color.a < 255) return;
    // Thin lines over the edges make them smooth.
    DrawStroke(a, b, 1.0f / scale, color);
    DrawStroke(b, c, 1.0f / scale, color);
    DrawStroke(c, a, 1.0f / scale, color);
}

void DrawStroke(Vector2 a, Vector2 b, float width, Color color) {
    a = Vector2Scale(a, scale);
    b = Vector2Scale(b, scale);
    float length = Vector2Distance(a, b), half = fmaxf(width * scale, 1.0f) * 0.5f, edge = fminf(half * 0.55f, 1.0f), reach = DISC_RADIUS * (1.0f + edge / half);
    if (length < 1.0e-4f || color.a == 0) return;
    Vector2 side = { -(b.y - a.y) / length * (half + edge), (b.x - a.x) / length * (half + edge) };
    BeginQuads(GetDiscSharpness(half), 0.5f);
    SetPen(color);
    PutCorner(a.x - side.x, a.y - side.y, DISC_X, DISC_Y - reach);
    PutCorner(a.x + side.x, a.y + side.y, DISC_X, DISC_Y + reach);
    PutCorner(b.x + side.x, b.y + side.y, DISC_X, DISC_Y + reach);
    PutCorner(b.x - side.x, b.y - side.y, DISC_X, DISC_Y - reach);
    rlEnd();
}

void DrawArc(Vector2 center, float radius, float startDegrees, float endDegrees, float width, Color color) {
    int steps = (int)(fabsf(endDegrees - startDegrees) / 6.0f) + 1;
    for (int i = 0; i < steps; i++) {
        float a = Lerp(startDegrees, endDegrees, (float)i / (float)steps) * DEG2RAD, b = Lerp(startDegrees, endDegrees, (float)(i + 1) / (float)steps) * DEG2RAD;
        DrawStroke((Vector2){ center.x + cosf(a) * radius, center.y + sinf(a) * radius }, (Vector2){ center.x + cosf(b) * radius, center.y + sinf(b) * radius }, width, color);
    }
}

void DrawOutline(Rectangle r, float radius, float width, Color color) {
    radius = fminf(radius, fminf(r.width, r.height) * 0.5f);
    float right = r.x + r.width, bottom = r.y + r.height;
    DrawStroke((Vector2){ r.x + radius, r.y }, (Vector2){ right - radius, r.y }, width, color);
    DrawStroke((Vector2){ r.x + radius, bottom }, (Vector2){ right - radius, bottom }, width, color);
    DrawStroke((Vector2){ r.x, r.y + radius }, (Vector2){ r.x, bottom - radius }, width, color);
    DrawStroke((Vector2){ right, r.y + radius }, (Vector2){ right, bottom - radius }, width, color);
    DrawArc((Vector2){ r.x + radius, r.y + radius }, radius, 180.0f, 270.0f, width, color);
    DrawArc((Vector2){ right - radius, r.y + radius }, radius, 270.0f, 360.0f, width, color);
    DrawArc((Vector2){ right - radius, bottom - radius }, radius, 0.0f, 90.0f, width, color);
    DrawArc((Vector2){ r.x + radius, bottom - radius }, radius, 90.0f, 180.0f, width, color);
}

void BeginClip(Rectangle area) {
    Rectangle r = ToPixels(area);
    BeginScissorMode((int)r.x, (int)r.y, (int)ceilf(r.width), (int)ceilf(r.height));
}

void EndClip(void) { EndScissorMode(); }
