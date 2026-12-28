// The aircraft catalog. Adding an aircraft means adding one row in aircraft.c
// and one modeling function, declared in airframe.h.
#ifndef AIRCRAFT_H
#define AIRCRAFT_H

#include "core.h"

// Every list and every picture shows them in this order: by families, and each family from the smallest to
// the largest. Only the trainer goes before its place, because players begin with it.
typedef enum AircraftId {
    AIRCRAFT_CESSNA, AIRCRAFT_EXTRA,
    AIRCRAFT_FOKKER, AIRCRAFT_SPITFIRE,
    AIRCRAFT_F16, AIRCRAFT_TYPHOON, AIRCRAFT_TOMCAT, AIRCRAFT_BERKUT,
    AIRCRAFT_SR71, AIRCRAFT_B2,
    AIRCRAFT_FALCON, AIRCRAFT_A320, AIRCRAFT_CONCORDE, AIRCRAFT_TU144, AIRCRAFT_BELUGA, AIRCRAFT_JUMBO, AIRCRAFT_MRIYA,
    AIRCRAFT_H145, AIRCRAFT_APACHE, AIRCRAFT_MI26,
    AIRCRAFT_HINDENBURG,
    AIRCRAFT_COUNT
} AircraftId;

typedef enum AircraftFamily { FAMILY_LIGHT, FAMILY_CLASSIC, FAMILY_FIGHTER, FAMILY_STRATEGIC, FAMILY_CIVIL, FAMILY_HELICOPTER, FAMILY_AIRSHIP, FAMILY_COUNT } AircraftFamily;

typedef enum EngineKind { ENGINE_PISTON, ENGINE_JET, ENGINE_ROTOR, ENGINE_AIRSHIP } EngineKind;

typedef struct AircraftSpec {
    const char *key;            // Stable text id, used in saved records.
    const char *name;
    const char *role;
    const char *summary;
    AircraftFamily family;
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
    float ram;                  // How much thrust the air that rams into the intakes adds past Mach 0.8.
    float thrustStatic;         // Newtons. For helicopters: the maximum rotor lift.
    float power;                // Watts. Zero for jets.
    float maxG;

    // Handling, in degrees per second at cruise speed.
    float rollRate, pitchRate, yawRate, response;
    float maxBank, maxClimb;    // Limits used by the assisted mode, in degrees. What hovers climbs in m/s.
    float cruiseSpeed, maxSpeed;

    // Camera (meters).
    float cameraDistance, cameraHeight;
    Vector3 cockpit;

    // Ratings shown in the hangar, from 0 to 5.
    int speed, agility, stability;
} AircraftSpec;

#define COVER_AIRCRAFT AIRCRAFT_SR71     // The face of the game: the title screen and the pictures.

const AircraftSpec *GetAircraft(AircraftId id);
const char *GetFamilyName(AircraftFamily family);
bool IsHelicopter(AircraftId id);
bool CanHover(AircraftId id);       // Helicopters and airships: the assisted throttle asks for a speed, also backward.
// Returns AIRCRAFT_COUNT when the key is unknown.
AircraftId FindAircraft(const char *key);
// Speed in m/s at which the wing can just carry the weight at sea level.
float GetStallSpeed(const AircraftSpec *spec, bool flapsDown);

#endif
