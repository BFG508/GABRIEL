#include "aircraft.h"

#include <math.h>
#include <string.h>

static const AircraftSpec catalog[AIRCRAFT_COUNT] = {
    [AIRCRAFT_CESSNA] = {
        .key = "cessna172", .name = "Cessna 172", .role = "Trainer",
        .summary = "Slow, Gentle and Forgiving. The Best Place to Start.",
        .engine = ENGINE_PISTON,
        .mass = 1000.0f, .wingArea = 16.2f, .wingSpan = 11.0f, .length = 8.3f,
        .gearHeight = 1.35f, .bodyRadius = 0.75f, .groundPitch = 1.0f, .hasFlaps = true,
        .clSlope = 4.9f, .clMax = 1.55f, .clFlaps = 0.65f,
        .cd0 = 0.031f, .inducedDrag = 0.056f, .machCrit = 0.7f, .waveDrag = 0.5f,
        .thrustStatic = 2900.0f, .power = 125000.0f, .maxG = 3.8f,
        .rollRate = 85.0f, .pitchRate = 42.0f, .yawRate = 26.0f, .response = 4.5f,
        .maxBank = 50.0f, .maxClimb = 12.0f, .cruiseSpeed = 56.0f, .maxSpeed = 72.0f,
        .cameraDistance = 15.0f, .cameraHeight = 3.6f, .cockpit = { -0.28f, 0.52f, -0.35f },
        .speed = 1, .agility = 2, .stability = 5,
    },
    [AIRCRAFT_EXTRA] = {
        .key = "extra300", .name = "Extra 300", .role = "Aerobatics",
        .summary = "Rolls in Under a Second. Built for Rings and Loops.",
        .engine = ENGINE_PISTON,
        .mass = 870.0f, .wingArea = 10.7f, .wingSpan = 8.0f, .length = 7.1f,
        .gearHeight = 1.25f, .bodyRadius = 0.6f, .groundPitch = 10.0f,
        .clSlope = 5.1f, .clMax = 1.6f, .clFlaps = 0.0f,
        .cd0 = 0.029f, .inducedDrag = 0.062f, .machCrit = 0.7f, .waveDrag = 0.5f,
        .thrustStatic = 5600.0f, .power = 235000.0f, .maxG = 9.0f,
        .rollRate = 330.0f, .pitchRate = 95.0f, .yawRate = 45.0f, .response = 8.5f,
        .maxBank = 72.0f, .maxClimb = 28.0f, .cruiseSpeed = 82.0f, .maxSpeed = 110.0f,
        .cameraDistance = 13.0f, .cameraHeight = 3.0f, .cockpit = { 0.0f, 0.72f, 0.55f },
        .speed = 2, .agility = 5, .stability = 3,
    },
    [AIRCRAFT_SPITFIRE] = {
        .key = "spitfire", .name = "Spitfire", .role = "Classic Fighter",
        .summary = "A Balanced Classic: Quick, Graceful and Honest.",
        .engine = ENGINE_PISTON,
        .mass = 3000.0f, .wingArea = 22.5f, .wingSpan = 11.2f, .length = 9.1f,
        .gearHeight = 1.75f, .bodyRadius = 0.8f, .groundPitch = 11.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 4.8f, .clMax = 1.5f, .clFlaps = 0.45f,
        .cd0 = 0.021f, .inducedDrag = 0.062f, .machCrit = 0.74f, .waveDrag = 0.8f,
        .thrustStatic = 15500.0f, .power = 1150000.0f, .maxG = 7.0f,
        .rollRate = 140.0f, .pitchRate = 62.0f, .yawRate = 30.0f, .response = 5.5f,
        .maxBank = 66.0f, .maxClimb = 25.0f, .cruiseSpeed = 125.0f, .maxSpeed = 175.0f,
        .cameraDistance = 17.0f, .cameraHeight = 3.8f, .cockpit = { 0.0f, 0.98f, 0.62f },
        .speed = 3, .agility = 4, .stability = 3,
    },
    [AIRCRAFT_F16] = {
        .key = "f16", .name = "F-16", .role = "Jet Fighter",
        .summary = "More Thrust Than Weight. Climbs Straight Up and Turns Hard.",
        .engine = ENGINE_JET,
        .mass = 11500.0f, .wingArea = 34.0f, .wingSpan = 9.8f, .length = 15.0f,
        .gearHeight = 1.95f, .bodyRadius = 1.0f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 4.0f, .clMax = 1.55f, .clFlaps = 0.35f,
        .cd0 = 0.021f, .inducedDrag = 0.105f, .machCrit = 0.92f, .waveDrag = 1.0f,
        .thrustStatic = 118000.0f, .power = 0.0f, .maxG = 9.0f,
        .rollRate = 260.0f, .pitchRate = 58.0f, .yawRate = 24.0f, .response = 7.0f,
        .maxBank = 76.0f, .maxClimb = 45.0f, .cruiseSpeed = 210.0f, .maxSpeed = 420.0f,
        .cameraDistance = 23.0f, .cameraHeight = 4.8f, .cockpit = { 0.0f, 1.08f, -3.55f },
        .speed = 4, .agility = 5, .stability = 3,
    },
    [AIRCRAFT_SR71] = {
        .key = "sr71", .name = "SR-71 Blackbird", .role = "Extreme Speed",
        .summary = "Nothing Is Faster, and Nothing Needs More Room to Turn.",
        .engine = ENGINE_JET,
        .mass = 42000.0f, .wingArea = 175.0f, .wingSpan = 16.9f, .length = 32.7f,
        .gearHeight = 2.6f, .bodyRadius = 1.3f, .groundPitch = 0.0f, .retractableGear = true,
        .clSlope = 2.7f, .clMax = 0.95f, .clFlaps = 0.0f,
        .cd0 = 0.0105f, .inducedDrag = 0.24f, .machCrit = 0.95f, .waveDrag = 0.09f,
        .thrustStatic = 330000.0f, .power = 0.0f, .maxG = 3.5f,
        .rollRate = 80.0f, .pitchRate = 24.0f, .yawRate = 12.0f, .response = 3.6f,
        .maxBank = 64.0f, .maxClimb = 28.0f, .cruiseSpeed = 330.0f, .maxSpeed = 900.0f,
        .cameraDistance = 42.0f, .cameraHeight = 8.5f, .cockpit = { 0.0f, 1.25f, -11.2f },
        .speed = 5, .agility = 1, .stability = 3,
    },
    [AIRCRAFT_A320] = {
        .key = "a320", .name = "Airbus A320", .role = "Airliner",
        .summary = "Sixty Tons of Momentum. Plan Every Turn Well Ahead.",
        .engine = ENGINE_JET,
        .mass = 60000.0f, .wingArea = 122.6f, .wingSpan = 35.8f, .length = 37.6f,
        .gearHeight = 3.7f, .bodyRadius = 2.2f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 5.4f, .clMax = 1.6f, .clFlaps = 1.1f,
        .cd0 = 0.021f, .inducedDrag = 0.041f, .machCrit = 0.8f, .waveDrag = 2.0f,
        .thrustStatic = 236000.0f, .power = 0.0f, .maxG = 2.5f,
        .rollRate = 28.0f, .pitchRate = 12.0f, .yawRate = 8.0f, .response = 2.6f,
        .maxBank = 38.0f, .maxClimb = 14.0f, .cruiseSpeed = 150.0f, .maxSpeed = 250.0f,
        .cameraDistance = 58.0f, .cameraHeight = 12.0f, .cockpit = { -0.5f, 1.35f, -16.2f },
        .speed = 3, .agility = 1, .stability = 4,
    },
    [AIRCRAFT_APACHE] = {
        .key = "ah64", .name = "AH-64 Apache", .role = "Attack Helicopter",
        .summary = "Quick on the Controls and at Home Close to the Ground.",
        .engine = ENGINE_ROTOR,
        .mass = 7500.0f, .wingArea = 0.0f, .wingSpan = 14.6f, .length = 17.7f,
        .gearHeight = 2.15f, .bodyRadius = 1.1f, .groundPitch = 2.0f,
        .cd0 = 3.4f, .thrustStatic = 132000.0f, .power = 2500000.0f, .maxG = 3.0f,
        .rollRate = 90.0f, .pitchRate = 60.0f, .yawRate = 75.0f, .response = 5.0f,
        .maxBank = 48.0f, .maxClimb = 14.0f, .cruiseSpeed = 65.0f, .maxSpeed = 80.0f,
        .cameraDistance = 21.0f, .cameraHeight = 5.0f, .cockpit = { 0.0f, 0.95f, -2.7f },
        .speed = 2, .agility = 4, .stability = 3,
    },
    [AIRCRAFT_H145] = {
        .key = "h145", .name = "H145", .role = "Rescue Helicopter",
        .summary = "Steady in the Hover. Made for Precise Work in Tight Places.",
        .engine = ENGINE_ROTOR,
        .mass = 3500.0f, .wingArea = 0.0f, .wingSpan = 11.0f, .length = 13.6f,
        .gearHeight = 1.75f, .bodyRadius = 0.95f, .groundPitch = 0.0f,
        .cd0 = 2.3f, .thrustStatic = 60000.0f, .power = 1300000.0f, .maxG = 2.5f,
        .rollRate = 65.0f, .pitchRate = 45.0f, .yawRate = 60.0f, .response = 4.5f,
        .maxBank = 40.0f, .maxClimb = 11.0f, .cruiseSpeed = 58.0f, .maxSpeed = 70.0f,
        .cameraDistance = 17.0f, .cameraHeight = 4.2f, .cockpit = { -0.42f, 0.42f, -1.75f },
        .speed = 1, .agility = 3, .stability = 5,
    },
};

const AircraftSpec *GetAircraft(AircraftId id) {
    if ((int)id < 0 || id >= AIRCRAFT_COUNT) id = AIRCRAFT_CESSNA;
    return &catalog[id];
}

bool IsHelicopter(AircraftId id) { return GetAircraft(id)->engine == ENGINE_ROTOR; }

AircraftId FindAircraft(const char *key) {
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        if (strcmp(catalog[i].key, key) == 0) return (AircraftId)i;
    }
    return AIRCRAFT_COUNT;
}

float GetStallSpeed(const AircraftSpec *spec, bool flapsDown) {
    if (spec->engine == ENGINE_ROTOR) return 0.0f;
    float cl = spec->clMax + (flapsDown ? spec->clFlaps : 0.0f);
    return sqrtf(2.0f * spec->mass * GRAVITY / (1.225f * spec->wingArea * cl));
}
