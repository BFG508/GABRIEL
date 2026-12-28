// The 3D models of the eight aircraft. Every vertex is generated in C.
#ifndef AIRCRAFT_MODELS_H
#define AIRCRAFT_MODELS_H

#include "aircraft.h"
#include "flight.h"
#include "meshbuild.h"

#define MAX_MODEL_PARTS 24

typedef enum PartKind {
    PART_PROPELLER, PART_MAIN_ROTOR, PART_TAIL_ROTOR,
    PART_AILERON_LEFT, PART_AILERON_RIGHT, PART_FLAP, PART_ELEVATOR, PART_RUDDER,
    PART_GEAR, PART_FLAME, PART_WELL, PART_LAMP
} PartKind;

typedef struct ModelPart {
    PartKind kind;
    Mesh mesh;
    Vector3 pivot, axis;
    float travel;               // Largest rotation in degrees.
} ModelPart;

typedef struct AircraftModel {
    Mesh body, glass;           // The glass is see-through, so it is drawn after everything else.
    ModelPart parts[MAX_MODEL_PARTS];
    int partCount;
    Vector3 wheels[3];          // Lowest points of the wheels or skids.
    Vector3 exhausts[2];
    int exhaustCount;
    Vector3 discCenter;         // Spinning propeller or rotor, drawn as a soft disc.
    float discRadius;
    Vector3 lights[3];          // Left, right, tail.
} AircraftModel;

typedef struct AircraftPose {
    Matrix transform;
    float gear, flaps, elevator, aileron, rudder, power, rotorAngle;
} AircraftPose;

void StartAircraftModels(void);     // Builds them in the worker, while the game loads other things.
void LoadAircraftModels(void);      // Waits for them and sends them to the GPU.
void UnloadAircraftModels(void);
const AircraftModel *GetAircraftModel(AircraftId id);
// `render` draws one mesh. The shadow pass and the main pass use different ones.
void DrawAircraftModel(AircraftId id, const AircraftPose *pose, void (*render)(Mesh mesh, Matrix transform));
// The windows and canopies, with the crew behind them.
void DrawAircraftGlass(AircraftId id, const AircraftPose *pose, void (*render)(Mesh mesh, Matrix transform));
// The inside view: panel, frame and pillars around the pilot's eyes.
// The needles show live readings.
void DrawCockpitModel(const Flight *flight, Matrix transform, void (*render)(Mesh mesh, Matrix transform));
AircraftPose GetFlightPose(const Flight *flight);
int CountAircraftTriangles(AircraftId id);
// Builds one aircraft again, whole and at rest, and says what each triangle is.
// Not while the models above are being built. The caller frees the builder.
void CollectAircraft(AircraftId id, MeshBuilder *to, ShapeLog *log, Vector3 wheels[3]);

#endif
