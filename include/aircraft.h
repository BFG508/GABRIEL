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

// What makes the thrust decides how it changes with height and speed.
typedef enum EngineCycle { CYCLE_SHAFT, CYCLE_FAN, CYCLE_LOW_BYPASS, CYCLE_TURBOJET } EngineCycle;

#define ROTOR_TIP_SPEED 220.0f      // m/s. Almost the same for every helicopter, because sound sets the limit.

// The moments of the air around the center of gravity, without dimensions and per
// radian, as the books on flight dynamics give them. Turning rates count as
// p b / 2V and r b / 2V, and in pitch q c / 2V. The controls give their moment at full deflection.
typedef struct Derivatives {
    float margin;               // How far behind the center of gravity the lift acts, in mean chords.
    float pitchDamping, elevator;
    float dihedral, rollDamping, rollFromYaw;           // Roll: from sideslip, from its own rate, from the yaw rate.
    float weathercock, yawFromRoll, yawDamping, rudder; // Yaw: from sideslip, from the roll rate, from its own rate.
    float adverse;              // Yaw against the turn, as a part of the moment of the ailerons.
    float sideForce;
    float slack;                // Speed at which the ailerons reach the full roll rate, as a part of the cruise.
} Derivatives;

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
    float cd0, inducedDrag;     // Without lift, and for each unit of lift squared. A helicopter has here its flat area, in m2.
    float machCrit, waveDrag;   // Where shock waves begin, and the most drag that they add.
    float thrustStatic;         // Newtons, standing still at sea level. For helicopters: the lift at which the blades stall.
    float power;                // Watts. Zero for jets.
    float maxG;
    EngineCycle cycle;
    float throttleRatio;        // Jets: heat of the air in the engine, over that of sea level, at which it reaches its limit.
    float machTop;              // Jets: what the intakes were made for.
    float criticalAltitude;     // Pistons: up to here the supercharger keeps the power of sea level, in meters.
    float gasVolume;            // Airships: cubic meters.

    // Balance.
    const Derivatives *derivatives;
    Vector3 gyration;           // Radii of gyration for pitch, yaw and roll, as a part of half the length, of their mean and of half the span.
    bool flyByWire;             // Computers move the surfaces, and the stick only asks.

    // Handling, in degrees per second at cruise speed.
    float rollRate, pitchRate, yawRate, response;
    float maxBank, maxClimb;    // Limits used by the assisted mode, in degrees. What hovers climbs in m/s.
    float cruiseSpeed, maxSpeed;
    float topSpeed;             // What it reaches where the air is thin, for the few that go past `maxSpeed` there. 0 for the rest.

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
// The fastest level flight, in m/s, at the height that suits it best.
float GetTopSpeed(const AircraftSpec *spec);

#endif
