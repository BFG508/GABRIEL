// Shared pieces to model an aircraft, and the functions that build each one.
// Forward is -Z, right is +X, up is +Y. The origin is the center of gravity.
#ifndef AIRFRAME_H
#define AIRFRAME_H

#include "aircraft_models.h"
#include "meshbuild.h"

static const Color ivory = { 240, 236, 228, 255 }, ink = { 24, 26, 31, 255 }, orange = { 255, 106, 61, 255 };
static const Color sky = { 92, 200, 232, 255 }, red = { 196, 42, 38, 255 }, navy = { 28, 46, 88, 255 };
static const Color glass = { 30, 48, 62, 255 }, rubber = { 26, 26, 28, 255 }, steel = { 150, 154, 160, 255 };
static const Color darkSteel = { 72, 74, 80, 255 };

static const Color cabin = { 46, 48, 52, 255 }, cloth = { 70, 74, 80, 255 }, harness = { 150, 142, 118, 255 };
static const Color jetGray = { 128, 138, 148, 255 }, jetDark = { 92, 101, 112, 255 }, jetLight = { 168, 176, 184, 255 };
static const Color wingGray = { 196, 200, 206, 255 }, bellyGray = { 186, 190, 196, 255 };

// Lines on the moving surfaces: ribs or beads across them, and the outline of a trim tab.
typedef struct SurfaceLines {
    int ribs;
    float width;
    Color color;
    float tabFrom, tabTo;       // Parts of the span. Equal when there is no tab.
} SurfaceLines;

// A leg that folds around its top. Heavy aircraft have several wheels on each one.
typedef struct Leg {
    Vector3 top, wheel;
    float radius, width;
    int wheels;
    Vector3 axis;
    float travel;
    Color door, tire;
} Leg;

// A leg with a row of axles.
typedef struct Bogie {
    Vector3 top, wheel;
    float radius, width;
    int axles, wheels;          // How many axles, and wheels on each one.
    float pitch;                // Between axles.
    Vector3 axis;
    float travel;
    Color door;
} Bogie;

typedef struct Hull { const Section *sections; int count; } Hull;

typedef enum Headgear { HEADSET, LEATHER_CAP, JET_HELMET } Headgear;

// What does not move goes in `body`. Each moving part starts in `piece`, and FinishPart takes it.
extern MeshBuilder body, piece;
extern SurfaceLines surfaceLines;
extern float surfaceCross;       // Width of a black cross from corner to corner of the next surfaces, or 0.

Paint Matte(Color color);
Paint Glossy(Color color);
Paint Glass(void);
Paint ClearGlass(void);
Paint Hole(void);
ModelPart *FinishPart(AircraftModel *model, PartKind kind, Vector3 pivot, Vector3 axis, float travel);
void AddSurface(AircraftModel *model, const Wing *wing, float from, float to, float cut, PartKind kind, float travel, Color color, float gloss);
void AddPaintedSurface(AircraftModel *model, const Wing *wing, float from, float to, float cut, PartKind kind, float travel, PaintFunction paint);
void AddTire(MeshBuilder *builder, Vector3 center, float radius, float width, Color tire);
void AddRoundTire(MeshBuilder *builder, Vector3 center, float radius, float width, Color tire, int sides);
void AddWheel(MeshBuilder *builder, Vector3 center, float radius, float width);
void AddRetractableLeg(AircraftModel *model, Leg leg);
void SetWheels(AircraftModel *model, Vector3 nose, Vector3 main);
void AddBlades(int count, float length, float chordRoot, float chordTip, float twist, Color color, Color tipColor, bool vertical);
void AddSpinner(float radius, float length, Color color);
void AddLights(AircraftModel *model, Vector3 right, Vector3 tail, float size);
void AddFlame(AircraftModel *model, Vector3 nozzle, float radius, float length);
void AddPod(Vector3 center, const Section *sections, int count, PaintFunction paint);
float GetSideAngle(float side, float degrees);
void AddHullRings(Hull hull, const float *places, int count, float fromDegrees, float toDegrees, float width);
void AddDoor(Hull hull, float side, float zFrom, float zTo, float low, float high, float width);
void AddWingJoints(const Wing *wing, const float *places, int count, float cut, float width);
void AddGrille(Hull hull, float side, float zFrom, float zTo, float low, float high, int slats, Color hole, Color slat);
void AddHatch(Hull hull, float side, float zFrom, float zTo, float low, float high, float width, int screws);
void AddRingRivets(Hull hull, const float *places, int count, float fromDegrees, float toDegrees, int number, float gap, float size);
void AddSparRivets(const Wing *wing, const float *chords, int count, float from, float to, int number, float size);
void AddWingDoor(const Wing *wing, float side, float spanFrom, float chordFrom, float spanTo, float chordTo, float width);
void AddCap(Vector3 at, Vector3 normal, float radius, Color ring, Color cap);
void AddScoop(Vector3 at, float side, float width, float height, float length, Color color);
void AddWell(AircraftModel *model, Hull hull, float zFrom, float zTo, float fromDegrees, float toDegrees);
void AddWingWell(AircraftModel *model, const Wing *wing, float spanFrom, float chordFrom, float spanTo, float chordTo);
void AddAntenna(Vector3 base, float height, float chord, Color color);
void AddNozzle(Vector3 center, float radiusFrom, float radiusTo, float length, int petals);
void AddWicks(const Wing *wing, float from, float to, int count, float length);
void AddCenteredText(Hull hull, float side, const char *text, float z, float y, float height);
bool IsOpening(Vector3 p, float angle, float half, float from, float to);
void AddTub(Hull hull, float half, float from, float to, float floorHeight);
void AddPerson(Vector3 head, Headgear gear, Color suit, Color helmet);
void AddSeat(Vector3 head, Color color, bool ejects);
void AddDashboard(Vector3 center, float half, float height, int gauges);
void AddCabin(float half, float from, float to, float low, float high, Color wall);
void AddBulkhead(float half, float z, float low, float high, Color color);
void AddLandingLight(Vector3 at, float radius);
void AddBeacon(Vector3 at, float radius);
void AddFan(Vector3 center, float radius);
void AddRotorHub(int blades, float radius, float reach);

void AddSkinLines(const Wing *wing, int joints, float cut, int rivets, Color seam, Color screw, float width);
void AddWindows(Hull hull, float side, float zFrom, float zTo, float pitch, float low, float high, float width, const float *gaps, int gapCount);
void AddTurbofan(AircraftModel *model, Vector3 center, float scale, float side, PaintFunction paint, Color seam, Color strakeColor);
void AddBogie(AircraftModel *model, Bogie bogie);
void BeginMovingPart(Vector3 pivot);
ModelPart *EndMovingPart(AircraftModel *model, PartKind kind, Vector3 pivot, Vector3 axis, float travel);
void AddRoundel(Vector3 at, Vector3 normal, float radius, const Color *rings, const float *shares, int count);
void AddThroat(const Section *throat, int count, int slices, Color wall, Color deep);
void AddMissile(Vector3 nose, float length, float radius, float finSpan, bool canards, Color paint, Color tip);

void BuildTyphoon(AircraftModel *model);
void BuildTomcat(AircraftModel *model);
void BuildBerkut(AircraftModel *model);
void BuildB2(AircraftModel *model);
void BuildFalcon(AircraftModel *model);
void BuildConcorde(AircraftModel *model);
void BuildTu144(AircraftModel *model);
void BuildJumbo(AircraftModel *model);
void BuildBeluga(AircraftModel *model);
void BuildMriya(AircraftModel *model);
void BuildFokker(AircraftModel *model);
void BuildMi26(AircraftModel *model);
void BuildHindenburg(AircraftModel *model, bool flag);     // The usual edition of the game has no flag to show.

#endif
