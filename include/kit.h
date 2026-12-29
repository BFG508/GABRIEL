// An aircraft in pieces, for the hangar. The same code that builds it for a
// flight builds it again here. A table of rules in kit_data.c then sorts its
// triangles into pieces, and machinery.c adds what the skin hides.
#ifndef KIT_H
#define KIT_H

#include "aircraft_models.h"

#define MAX_KIT_PIECES 18

typedef enum PieceSide { SIDE_FRONT, SIDE_BACK, SIDE_LEVEL } PieceSide;     // A flat piece also shows more from above, unless it is SIDE_LEVEL.

// One piece of the list, with its story.
typedef struct PieceDef {
    const char *name, *note, *story;
    const char *plainNote, *plainStory;     // The same without the flag of 1936, only for the fins that can wear it.
    Vector3 away;               // Where it goes when the aircraft comes apart, in meters. A pair goes to both sides.
    bool pair;                  // A right half and a left half. Seen alone, only the right one stays.
    PieceSide side;             // From where it shows more.
    bool metal;                 // Bare metal inside, and not the paint of the skin.
    float turns;                // Turns around its own axis on the way, as if somebody unscrewed it.
} PieceDef;

// Sends to a piece the shapes of some kinds whose center is inside a box. The
// first rule that fits wins, and the piece 0 takes the rest. X counts from the
// middle, the same on both sides.
typedef struct KitRule {
    int piece;                  // Or -1 for what must not appear at all.
    unsigned int kinds;         // Bits of ShapeKind.
    float x0, x1, y0, y1, z0, z1;
} KitRule;

typedef struct KitDef {
    const char *maker, *firstFlight, *story;
    const PieceDef *pieces;
    int pieceCount;
    const KitRule *rules;
    int ruleCount;
    float cuts[4];              // Depths where the hull parts, in order. The rest are 0.
    int cutCount;
    float frameGap;             // Between the frames inside the hull.
    float openFrom, openTo;     // Where the cabin leaves no room for the upper half of a frame.
    Color lining;               // The paint inside.
    void (*addMachines)(MeshBuilder *pieces, const ShapeLog *log);      // One builder for each piece.
} KitDef;

const KitDef *GetKitDef(AircraftId id);
const char *GetPieceNote(const PieceDef *piece);
const char *GetPieceStory(const PieceDef *piece);

// What moves as one: a piece, or a half of it.
typedef struct KitPart {
    int piece;
    float side;                 // 1 or -1 for the halves of a pair, and 0 for the rest.
    Mesh mesh, glass;
    float *points;              // Copy of the triangles, to know what the player points at.
    int pointCount;
    Vector3 center, half;       // Of its box.
    float radius;
} KitPart;

typedef struct Kit {
    AircraftId id;
    KitPart parts[MAX_KIT_PIECES * 2];
    int partCount, triangleCount;
    Vector3 wheels[3];
    BoundingBox whole, apart;   // Together and in pieces.
    bool sent;
} Kit;

void BuildKit(Kit *kit, AircraftId id);     // For the worker: it only fills memory.
void SendKit(Kit *kit);                     // To the graphics card.
void FreeKit(Kit *kit);
// How far each piece is on its way, from 0 to 1, when the whole aircraft is `apart`. They leave one after another.
float GetPieceProgress(const KitDef *def, int piece, float apart);
Matrix GetPartTransform(const Kit *kit, int part, float apart);
// The part that a line touches first, or -1. In the space of the aircraft.
int FindKitPart(const Kit *kit, Ray line, float apart);

#endif
