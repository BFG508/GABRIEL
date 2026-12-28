// The aircraft catalog. Adding an aircraft means adding one row in aircraft.c
// and one modeling function in aircraft_models.c.
#ifndef AIRCRAFT_H
#define AIRCRAFT_H

#include "core.h"

typedef enum AircraftId {
    AIRCRAFT_CESSNA, AIRCRAFT_EXTRA, AIRCRAFT_SPITFIRE, AIRCRAFT_F16,
    AIRCRAFT_SR71, AIRCRAFT_A320, AIRCRAFT_APACHE, AIRCRAFT_H145,
    AIRCRAFT_COUNT
} AircraftId;

typedef enum EngineKind { ENGINE_PISTON, ENGINE_JET, ENGINE_ROTOR } EngineKind;

typedef struct AircraftSpec {
    const char *key;            // Stable text id, used in saved records.
    const char *name;
    const char *role;
    const char *summary;
    EngineKind engine;

    // Body (meters, kilograms).
    float mass, wingArea, wingSpan, length;
    float gearHeight;           // From the center of gravity down to the wheels or skids.
    float bodyRadius;           // From the center of gravity down to the belly.
    float groundPitch;          // Resting attitude in degrees. Tail-draggers sit nose up.
    bool retractableGear, hasFlaps;

    // Aerodynamics.
    float clSlope, clMax, clFlaps;
    float cd0, inducedDrag, machCrit, waveDrag;
    float thrustStatic;         // Newtons. For helicopters: the maximum rotor lift.
    float power;                // Watts. Zero for jets.
    float maxG;

    // Handling, in degrees per second at cruise speed.
    float rollRate, pitchRate, yawRate, response;
    float maxBank, maxClimb;    // Limits used by the assisted mode, in degrees.
    float cruiseSpeed, maxSpeed;

    // Camera (meters).
    float cameraDistance, cameraHeight;
    Vector3 cockpit;

    // Ratings shown in the hangar, from 0 to 5.
    int speed, agility, stability;
} AircraftSpec;

#define COVER_AIRCRAFT AIRCRAFT_SR71     // The face of the game: the title screen and the pictures.

const AircraftSpec *GetAircraft(AircraftId id);
bool IsHelicopter(AircraftId id);
// Returns AIRCRAFT_COUNT when the key is unknown.
AircraftId FindAircraft(const char *key);
// Speed in m/s at which the wing can just carry the weight at sea level.
float GetStallSpeed(const AircraftSpec *spec, bool flapsDown);

#endif
