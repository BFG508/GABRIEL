// Builds 3D models from code. Shapes are added one by one to a MeshBuilder,
// which is then uploaded to the GPU as a single raylib mesh.
#ifndef MESHBUILD_H
#define MESHBUILD_H

#include "core.h"

typedef struct Paint {
    Color color;        // Alpha 0 leaves a hole. Between 1 and 254 it is a glass, for TakeGlass().
    float gloss;        // 0 = matte, 1 = glass or polished metal.
    float glow;         // 0 = lit by the sun, 1 = shines by itself.
} Paint;

// What a triangle is part of. The hangar takes the aircraft apart with it. The
// hulls of a model come after the last one, in the order that they are added.
typedef enum ShapeKind {
    SHAPE_OTHER, SHAPE_WING, SHAPE_CREW, SHAPE_SEAT, SHAPE_COCKPIT, SHAPE_NOZZLE, SHAPE_PROPELLER, SHAPE_ROTOR, SHAPE_TAIL_ROTOR,
    SHAPE_AILERON, SHAPE_FLAP, SHAPE_ELEVATOR, SHAPE_RUDDER, SHAPE_GEAR, SHAPE_NOSE, SHAPE_HIDDEN, SHAPE_HULL
} ShapeKind;

typedef struct ShapeLog ShapeLog;

typedef struct MeshBuilder {
    float *positions, *normals, *surface;
    unsigned char *colors, *kinds;      // One color for each vertex, and one kind for each triangle.
    unsigned char kind;
    unsigned short *shapes;     // One for each triangle: the box, tube or disc that it belongs to, or 0.
    unsigned short shape, shapeCount;
    ShapeLog *log;              // Writes down the hulls and wings that it receives, or NULL.
    int count, capacity;
    Matrix transform;
    Paint paint;
    int slices;                 // Slices of a painted loft. 0 means 80, enough for thin stripes.
    bool openEnds;              // Lofts leave their ends open, for intakes and nozzles.
} MeshBuilder;

// One cross-section of a fuselage, in the XY plane at depth z.
typedef struct Section {
    float z, y;                 // Center.
    float width, up, down;      // Half width and the heights above and below the center.
    float power;                // 2 = ellipse, higher = boxier, lower = sharp edges at the sides.
} Section;

// Chooses the paint for a point of a loft. `angle` is 0 at the right side and
// grows counterclockwise, so 90 degrees is the top. On a wing it is 90 degrees
// for the upper surface and -90 for the lower one. Triangles are cut where the
// paint changes, so the edges stay clean.
typedef Paint (*PaintFunction)(Vector3 point, float angle);

// A wing, tail or fin between a root and a tip.
typedef struct Wing {
    Vector3 root, tip;          // Leading edge points.
    float rootChord, tipChord;
    float thickness;            // Relative to the chord.
    Vector3 up;                 // Which way the upper surface faces.
    float round;                // How much of the span is a rounded tip, from 0 to 1.
    float pin;                  // The part of the chord that stays straight there: the hinge.
} Wing;

void ResetBuilder(MeshBuilder *builder);
void FreeBuilder(MeshBuilder *builder);
void SendMesh(Mesh *mesh);                      // To the graphics card, and frees the copy of the processor.
Mesh UploadBuilder(MeshBuilder *builder);       // Also clears the builder.
// The same mesh before it reaches the GPU, for work beside the game. The main thread calls UploadMesh() later.
Mesh TakeMesh(MeshBuilder *builder);
Mesh TakeGlass(MeshBuilder *builder);           // Takes only the see-through triangles out of it.
void SetPaint(MeshBuilder *builder, Color color, float gloss);
void SetGlow(MeshBuilder *builder, Color color, float glow);

void AddTriangle(MeshBuilder *builder, Vector3 a, Vector3 b, Vector3 c, Vector3 na, Vector3 nb, Vector3 nc);
void AddQuad(MeshBuilder *builder, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 outward);
void AddBox(MeshBuilder *builder, Vector3 center, Vector3 size);
// A box with its own rotation around Y, in degrees.
void AddTurnedBox(MeshBuilder *builder, Vector3 center, Vector3 size, float yaw);
void AddTube(MeshBuilder *builder, Vector3 from, Vector3 to, float radiusFrom, float radiusTo, int segments, bool caps);
void AddEllipsoid(MeshBuilder *builder, Vector3 center, Vector3 radii, int rings, int segments);
void AddDisc(MeshBuilder *builder, Vector3 center, Vector3 normal, float radius, int segments);
void AddRing(MeshBuilder *builder, Vector3 center, Vector3 axis, float radius, float thickness, int segments, int sides);
// The inside of a tube.
void AddDuct(MeshBuilder *builder, Vector3 from, Vector3 to, float radiusFrom, float radiusTo, int segments);
void AddLoft(MeshBuilder *builder, const Section *sections, int count, int segments, PaintFunction paint);
Vector3 GetHullPoint(const Section *sections, int count, float z, float angle);
// The point of the right side (1) or the left side (-1) at a height.
Vector3 GetHullSide(const Section *sections, int count, float z, float y, float side);
// A thin line on the skin, such as the joint between two panels or the edge of a door.
void AddHullSeam(MeshBuilder *builder, const Section *sections, int count, float zFrom, float angleFrom, float zTo, float angleTo, float width);
void AddWingSeam(MeshBuilder *builder, const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo, float width);
// A painted patch between two lines of the skin, such as a grille or a walkway.
void AddHullPatch(MeshBuilder *builder, const Section *sections, int count, float zFrom, float angleFrom, float zTo, float angleTo);
void AddWingPatch(MeshBuilder *builder, const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo);
// A row of rivets or screws.
void AddHullRivets(MeshBuilder *builder, const Section *sections, int count, float zFrom, float angleFrom, float zTo, float angleTo, int number, float size);
void AddWingRivets(MeshBuilder *builder, const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo, int number, float size);
// A point on the skin and the way it faces.
Vector3 GetHullSkin(const Section *sections, int count, float z, float angle, Vector3 *normal);
Vector3 GetWingSkin(const Wing *wing, float side, float span, float chord, Vector3 *normal);
// A star on a disc with two bars, painted on the skin. On a wing it lies along the span.
void AddHullStar(MeshBuilder *builder, const Section *sections, int count, float side, float z, float y, float radius, Color disc, Color star);
void AddWingStar(MeshBuilder *builder, const Wing *wing, float side, float span, float chord, float radius, Color disc, Color star);
void AddRedStar(MeshBuilder *builder, const Wing *wing, float side, float span, float chord, float radius, Vector3 along, Vector3 rise);
// Letters painted on the skin, with the font of the game. `height` is the one of a capital.
void AddHullText(MeshBuilder *builder, const Section *sections, int count, float side, const char *text, float z, float y, float height);
// The text starts at a point of the wing. `along` and `rise` are the directions of the line and of the letters.
void AddWingText(MeshBuilder *builder, const Wing *wing, float side, const char *text, float span, float chord, Vector3 along, Vector3 rise, float height);
// `cut` is where the fixed part of the chord ends. A paint function needs some steps along the span.
void AddWing(MeshBuilder *builder, const Wing *wing, float cut);
void AddPaintedWing(MeshBuilder *builder, const Wing *wing, float cut, int steps, PaintFunction paint);
// The moving rear part of a wing between two span fractions. It is built around
// its own hinge: the caller receives the pivot and the axis.
void AddFlap(MeshBuilder *builder, const Wing *wing, float from, float to, float cut, PaintFunction paint, Vector3 *pivot, Vector3 *axis);
Vector3 GetWingPoint(const Wing *wing, float span, float chord);
Wing MirrorWing(Wing wing);

#define MAX_LOG_HULLS 8
#define MAX_LOG_WINGS 64
#define MAX_LOG_SEATS 8
struct ShapeLog {
    struct { const Section *sections; int count; } hulls[MAX_LOG_HULLS];
    Wing wings[MAX_LOG_WINGS];
    Vector3 seats[MAX_LOG_SEATS];           // Where each head rests.
    int hullCount, wingCount, seatCount;
};
// Adds a mesh from TakeMesh(), moved to a place, and FreeMeshCopy() forgets it.
void AppendMesh(MeshBuilder *builder, Mesh mesh, Vector3 place, ShapeKind kind);
void FreeMeshCopy(Mesh *mesh);
// Copies one triangle of another builder with its colors, normals and kind.
void CopyTriangle(MeshBuilder *to, const MeshBuilder *from, int triangle);
// Cuts every triangle of a hull at a depth, so that both sides can part there.
void CutHulls(MeshBuilder *builder, float z);

#endif
