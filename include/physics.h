// The formulas behind the flight model, in SI units and without any state, so
// that the tests compare them with published tables. What each one leaves out is
// said beside it.
#ifndef PHYSICS_H
#define PHYSICS_H

#include "aircraft.h"

#define SEA_LEVEL_DENSITY 1.225f            // kg/m3
#define SEA_LEVEL_PRESSURE 101325.0f        // Pa
#define SEA_LEVEL_TEMPERATURE 288.15f       // K

typedef struct Air { float temperature, pressure, density, soundSpeed; } Air;

// The International Standard Atmosphere, up to 32 km.
Air GetAir(float altitude);

// How much the slope of the lift changes with the Mach number, for a wing of this aspect ratio.
float GetMachLift(float slope, float aspectRatio, float mach);
// Drag without lift that the shock waves add, as a coefficient.
float GetWaveDrag(const AircraftSpec *spec, float mach);
// Drag coefficient for each unit of the lift coefficient squared.
float GetInducedDrag(const AircraftSpec *spec, float mach, float slope);
// The part of the induced drag that is left this close to the ground.
float GetGroundEffect(float height, float span);

// Thrust of a jet at full power, in newtons.
float GetJetThrust(const AircraftSpec *spec, Air air, float mach);
// Shaft power of a piston engine at full power, in watts.
float GetPistonPower(const AircraftSpec *spec, float altitude);
// Thrust of a propeller that gets this shaft power, by the momentum theory. Forward speed in m/s.
float GetPropellerThrust(const AircraftSpec *spec, float power, float density, float speed);
// Pressure that the propeller adds to the air that reaches the tail.
float GetSlipstream(const AircraftSpec *spec, float thrust);

// Speed of the air that a rotor pushes down. `climb` goes through the disc, positive upward, and `across` along it.
float GetRotorInflow(float lift, float density, float area, float climb, float across);
// Power that the rotor needs for this lift, in watts. Negative when the air that comes up turns it.
float GetRotorPower(const AircraftSpec *spec, float lift, float density, float climb, float across);
// The lift that a rotor gains from the ground below it.
float GetRotorCushion(float height, float radius);

// Moments of inertia in kg m2: x = pitch, y = yaw, z = roll, like the rates of a flight.
Vector3 GetInertia(const AircraftSpec *spec);

#endif
