// What an aircraft carries under its skin. Only the hangar shows it, once the
// aircraft is in pieces. Every machine looks to -Z, with its front at the origin
// unless a comment says something else. Sizes are in meters.
#ifndef MACHINERY_H
#define MACHINERY_H

#include "meshbuild.h"

// Piston engines. The origin is the flange of the propeller.
void AddFlatEngine(MeshBuilder *b, int cylindersOnASide);
void AddVeeEngine(MeshBuilder *b, int cylinders);       // On each side.
void AddRotaryEngine(MeshBuilder *b);

// A jet engine with a part of its casing cut away, as in a museum.
typedef struct Turbine {
    float fanRadius, coreRadius, turbineRadius;
    float fan, compressor, burner, turbine, tail;       // Lengths of the sections, from front to back.
    int fanStages, compressorStages, turbineStages, fanBlades;
    int bypassPipes;            // Pipes that take air from the compressor to the back.
    float ductRadius;           // Of the outer duct, or 0 when there is none.
    bool afterburner;
    bool plain;                 // Fewer bolts and holes, for an aircraft with many engines.
    Color casing;
} Turbine;
void AddTurbine(MeshBuilder *b, const Turbine *turbine);

// Helicopters. The origin is the center of the main shaft, at the foot of the gearbox.
void AddGearbox(MeshBuilder *b, float height, float width, float mast, float inputs);

void AddRadar(MeshBuilder *b, float radius, float depth);
void AddRotaryCannon(MeshBuilder *b, float length);
void AddWingGuns(MeshBuilder *b, float cannonLength);      // One cannon and its drum. The origin is the breech.
void AddMachineGun(MeshBuilder *b);
void AddTank(MeshBuilder *b, Vector3 center, Vector3 size, Color color);
void AddCameraPack(MeshBuilder *b);
void AddStarTracker(MeshBuilder *b);
// For one person, from the place where the head rests.
typedef enum SeatKind { SEAT_LIGHT, SEAT_METAL, SEAT_ARMORED, SEAT_EJECTION } SeatKind;
void AddPilotSeat(MeshBuilder *b, Vector3 head, Color color, SeatKind kind);
void AddSeatRow(MeshBuilder *b, int seats, float width, Color color, bool plain);   // The origin is on the floor, at the middle. A large cabin needs plain ones.
void AddStretcher(MeshBuilder *b);

void AddTruck(MeshBuilder *b, Color cab, Color bed);                    // The origin is on the floor, at the middle.
void AddCrate(MeshBuilder *b, Vector3 size, Color color);               // The same.
void AddBombLauncher(MeshBuilder *b, float length);
void AddGasCell(MeshBuilder *b, float length, float front, float back); // For an airship. The last two are radii.

#endif
