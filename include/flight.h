// The flight model. It advances in fixed steps, uses real units and never
// touches the screen, the keyboard or the clock.
#ifndef FLIGHT_H
#define FLIGHT_H

#include "aircraft.h"
#include "world.h"

#define FLIGHT_STEP (1.0f / 120.0f)

typedef enum CrashReason {
    CRASH_NONE, CRASH_TERRAIN, CRASH_WATER, CRASH_OBSTACLE, CRASH_HARD_LANDING,
    CRASH_WING_STRIKE, CRASH_NOSE_STRIKE, CRASH_GEAR_UP, CRASH_ROUGH_GROUND, CRASH_SLIDING
} CrashReason;

// What the pilot asks for. Every axis goes from -1 to 1.
typedef struct PilotInput {
    float pitch;            // + pulls the nose up. Helicopters in assisted mode: + climbs.
    float roll;             // + to the right.
    float yaw;              // + to the right.
    float throttleChange;   // How fast to move the throttle.
    float throttleSet;      // Absolute throttle from a slider, 0..1. Negative when unused.
    bool brake;
    bool toggleGear, toggleFlaps;
} PilotInput;

typedef struct Flight {
    AircraftId id;
    const AircraftSpec *spec;
    bool assisted;
    bool aerobatic;         // Lets the assisted mode fly full loops.
    bool engineFailed;
    bool ditching;          // It may come down on the water.
    float sinkLimit;        // Fastest safe touchdown in m/s.

    // Motion.
    Vector3 position, velocity;
    Quaternion attitude;
    Vector3 rates;          // rad/s: x = pitch up, y = yaw right, z = roll right.

    // Controls and machinery.
    float throttle;         // 0..1. Helicopters in assisted mode: -0.25..1, the wanted speed.
    float power;            // The engine follows the throttle with a delay.
    float gear, flaps;      // 0 = up, 1 = down.
    bool gearDown, flapsDown;
    float elevator, aileron, rudder;   // Surface positions, for the model.
    float rotorAngle;
    float rotorSpeed;       // Helicopters: 1 = the speed that the governor holds. Without an engine it falls.
    float trim;             // Angle of attack at which the airplane stays with the stick in the middle.

    // Readings.
    float airspeed, verticalSpeed, altitude, heightAboveGround;
    float pitch, bank, heading;        // Radians. Heading: 0 = north (-Z), clockwise.
    float angleOfAttack, sideslip, gLoad, mach;
    float stall;                       // 0 = flying cleanly, 1 = fully stalled.
    float lift;
    bool onGround;
    GroundInfo ground;
    float touchdownSink;               // Sink rate of the last touchdown, in m/s.
    bool brakesOn;

    CrashReason crash;
} Flight;

void StartFlight(Flight *flight, const World *world, AircraftId id, Vector3 position,
                 float headingDegrees, float speed, bool onGround, bool assisted);
void StepFlight(Flight *flight, const World *world, PilotInput input, float dt);

Vector3 GetForward(const Flight *flight);
Vector3 GetRight(const Flight *flight);
Vector3 GetUp(const Flight *flight);
// How much faster an airplane must fly at this altitude to hold its weight. 1 in the lower air.
float GetThinAir(float altitude);
const char *GetCrashText(CrashReason reason);
// Ground track speed relative to the surface below, in m/s.
float GetGroundSpeed(const Flight *flight);

#endif
