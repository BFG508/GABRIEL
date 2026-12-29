#include "aircraft.h"

#include <math.h>
#include <string.h>

// Typical sets for each kind of airplane, close to those that Roskam and NASA publish for the Cessna 172, the F-16
// and the Boeing 747. Nobody has published a complete set for every aircraft of the game.
static const Derivatives lightDerivatives = {
    .margin = 0.18f, .pitchDamping = -17.6f, .elevator = 0.50f, .dihedral = -0.089f, .rollDamping = -0.47f, .rollFromYaw = 0.096f,
    .weathercock = 0.065f, .yawFromRoll = -0.030f, .yawDamping = -0.099f, .rudder = 0.028f, .adverse = 0.20f, .sideForce = -0.31f, .slack = 1.0f };
static const Derivatives aerobaticDerivatives = {
    .margin = 0.08f, .pitchDamping = -12.0f, .elevator = 0.60f, .dihedral = -0.020f, .rollDamping = -0.42f, .rollFromYaw = 0.060f,
    .weathercock = 0.090f, .yawFromRoll = -0.020f, .yawDamping = -0.140f, .rudder = 0.060f, .adverse = 0.05f, .sideForce = -0.50f, .slack = 0.8f };
static const Derivatives triplaneDerivatives = {
    .margin = 0.04f, .pitchDamping = -9.0f, .elevator = 0.55f, .dihedral = -0.020f, .rollDamping = -0.36f, .rollFromYaw = 0.080f,
    .weathercock = 0.035f, .yawFromRoll = -0.030f, .yawDamping = -0.090f, .rudder = 0.050f, .adverse = 0.15f, .sideForce = -0.40f, .slack = 0.9f };
static const Derivatives warbirdDerivatives = {
    .margin = 0.07f, .pitchDamping = -12.0f, .elevator = 0.45f, .dihedral = -0.070f, .rollDamping = -0.45f, .rollFromYaw = 0.080f,
    .weathercock = 0.070f, .yawFromRoll = -0.030f, .yawDamping = -0.120f, .rudder = 0.040f, .adverse = 0.08f, .sideForce = -0.45f, .slack = 0.75f };
static const Derivatives fighterDerivatives = {
    .margin = 0.02f, .pitchDamping = -5.5f, .elevator = 0.35f, .dihedral = -0.100f, .rollDamping = -0.36f, .rollFromYaw = 0.100f,
    .weathercock = 0.200f, .yawFromRoll = -0.020f, .yawDamping = -0.380f, .rudder = 0.040f, .adverse = 0.03f, .sideForce = -1.10f, .slack = 0.75f };
static const Derivatives deltaDerivatives = {
    .margin = 0.04f, .pitchDamping = -1.6f, .elevator = 0.13f, .dihedral = -0.100f, .rollDamping = -0.22f, .rollFromYaw = 0.120f,
    .weathercock = 0.100f, .yawFromRoll = -0.020f, .yawDamping = -0.300f, .rudder = 0.030f, .adverse = 0.03f, .sideForce = -0.50f, .slack = 0.65f };
static const Derivatives airlinerDerivatives = {
    .margin = 0.20f, .pitchDamping = -24.0f, .elevator = 0.50f, .dihedral = -0.180f, .rollDamping = -0.45f, .rollFromYaw = 0.150f,
    .weathercock = 0.150f, .yawFromRoll = -0.080f, .yawDamping = -0.300f, .rudder = 0.045f, .adverse = 0.02f, .sideForce = -0.90f, .slack = 0.65f };
static const Derivatives wingDerivatives = {
    .margin = 0.04f, .pitchDamping = -1.8f, .elevator = 0.15f, .dihedral = -0.050f, .rollDamping = -0.42f, .rollFromYaw = 0.080f,
    .weathercock = 0.010f, .yawFromRoll = -0.020f, .yawDamping = -0.020f, .rudder = 0.012f, .adverse = 0.01f, .sideForce = -0.08f, .slack = 0.65f };

static const AircraftSpec catalog[AIRCRAFT_COUNT] = {
    [AIRCRAFT_CESSNA] = {
        .key = "cessna172", .name = "Cessna 172", .role = "Trainer",
        .summary = "Slow, gentle and forgiving. The best place to start.",
        .family = FAMILY_LIGHT, .engine = ENGINE_PISTON,
        .mass = 1000.0f, .wingArea = 16.2f, .wingSpan = 11.0f, .length = 8.3f,
        .gearHeight = 1.35f, .bodyRadius = 0.75f, .groundPitch = 1.0f, .hasFlaps = true,
        .clSlope = 4.9f, .clMax = 1.55f, .clFlaps = 0.65f,
        .cd0 = 0.033f, .inducedDrag = 0.056f, .machCrit = 0.7f, .waveDrag = 0.05f,
        .thrustStatic = 2900.0f, .power = 134000.0f, .maxG = 3.8f,
        .derivatives = &lightDerivatives, .gyration = { 0.326f, 0.339f, 0.206f },
        .rollRate = 85.0f, .pitchRate = 42.0f, .yawRate = 26.0f, .response = 4.5f,
        .maxBank = 50.0f, .maxClimb = 12.0f, .cruiseSpeed = 56.0f, .maxSpeed = 65.0f,
        .cameraDistance = 15.0f, .cameraHeight = 3.6f, .cockpit = { -0.28f, 0.52f, -0.35f },
        .speed = 1, .agility = 2, .stability = 5,
    },
    [AIRCRAFT_EXTRA] = {
        .key = "extra300", .name = "Extra 300", .role = "Aerobatics",
        .summary = "Rolls in under a second. Built for rings and loops.",
        .family = FAMILY_LIGHT, .engine = ENGINE_PISTON,
        .mass = 870.0f, .wingArea = 10.7f, .wingSpan = 8.0f, .length = 7.1f,
        .gearHeight = 1.25f, .bodyRadius = 0.6f, .groundPitch = 10.0f,
        .clSlope = 5.1f, .clMax = 1.6f, .clFlaps = 0.0f,
        .cd0 = 0.029f, .inducedDrag = 0.062f, .machCrit = 0.7f, .waveDrag = 0.05f,
        .thrustStatic = 5600.0f, .power = 224000.0f, .maxG = 9.0f,
        .derivatives = &aerobaticDerivatives, .gyration = { 0.38f, 0.39f, 0.25f },
        .rollRate = 330.0f, .pitchRate = 95.0f, .yawRate = 45.0f, .response = 8.5f,
        .maxBank = 72.0f, .maxClimb = 28.0f, .cruiseSpeed = 82.0f, .maxSpeed = 96.0f,
        .cameraDistance = 13.0f, .cameraHeight = 3.0f, .cockpit = { 0.0f, 0.72f, 0.55f },
        .speed = 2, .agility = 5, .stability = 3,
    },
    [AIRCRAFT_FOKKER] = {
        .key = "fokkerdr1", .name = "Fokker Dr.I", .role = "Triplane of 1917",
        .summary = "The mount of the Red Baron. Slow, light and able to turn on the spot.",
        .family = FAMILY_CLASSIC, .engine = ENGINE_PISTON,
        .mass = 586.0f, .wingArea = 18.7f, .wingSpan = 7.2f, .length = 5.77f,
        .gearHeight = 1.42f, .bodyRadius = 0.62f, .groundPitch = 12.0f,
        .clSlope = 4.1f, .clMax = 1.40f, .clFlaps = 0.0f,
        .cd0 = 0.036f, .inducedDrag = 0.105f, .machCrit = 0.6f, .waveDrag = 0.05f,
        .thrustStatic = 2300.0f, .power = 82000.0f, .maxG = 6.0f,
        .derivatives = &triplaneDerivatives, .gyration = { 0.38f, 0.39f, 0.25f },
        .rollRate = 130.0f, .pitchRate = 85.0f, .yawRate = 60.0f, .response = 7.0f,
        .maxBank = 66.0f, .maxClimb = 16.0f, .cruiseSpeed = 38.0f, .maxSpeed = 51.0f,
        .cameraDistance = 12.0f, .cameraHeight = 3.0f, .cockpit = { 0.0f, 0.86f, 0.62f },
        .speed = 1, .agility = 5, .stability = 2,
    },
    [AIRCRAFT_SPITFIRE] = {
        .key = "spitfire", .name = "Spitfire", .role = "Classic Fighter",
        .summary = "A balanced classic: quick, graceful and honest.",
        .family = FAMILY_CLASSIC, .engine = ENGINE_PISTON,
        .mass = 3000.0f, .wingArea = 22.48f, .wingSpan = 11.2f, .length = 9.1f,
        .gearHeight = 1.75f, .bodyRadius = 0.8f, .groundPitch = 11.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 4.8f, .clMax = 1.5f, .clFlaps = 0.45f,
        .cd0 = 0.021f, .inducedDrag = 0.062f, .machCrit = 0.74f, .waveDrag = 0.05f,
        .thrustStatic = 15500.0f, .power = 1167000.0f, .maxG = 7.0f,
        .criticalAltitude = 6000.0f, .derivatives = &warbirdDerivatives, .gyration = { 0.38f, 0.39f, 0.25f },
        .rollRate = 140.0f, .pitchRate = 62.0f, .yawRate = 30.0f, .response = 5.5f,
        .maxBank = 66.0f, .maxClimb = 25.0f, .cruiseSpeed = 125.0f, .maxSpeed = 175.0f,
        .cameraDistance = 17.0f, .cameraHeight = 3.8f, .cockpit = { 0.0f, 0.98f, 0.62f },
        .speed = 3, .agility = 4, .stability = 3,
    },
    [AIRCRAFT_F16] = {
        .key = "f16", .name = "F-16", .role = "Jet Fighter",
        .summary = "More thrust than weight. Climbs straight up and turns hard.",
        .family = FAMILY_FIGHTER, .engine = ENGINE_JET,
        .mass = 11500.0f, .wingArea = 27.87f, .wingSpan = 9.8f, .length = 15.0f,
        .gearHeight = 1.95f, .bodyRadius = 1.0f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 4.1f, .clMax = 1.7f, .clFlaps = 0.35f,
        .cd0 = 0.02f, .inducedDrag = 0.117f, .machCrit = 0.88f, .waveDrag = 0.026f,
        .thrustStatic = 129000.0f, .power = 0.0f, .maxG = 9.0f,
        .cycle = CYCLE_LOW_BYPASS, .throttleRatio = 1.07f, .machTop = 2.05f, .derivatives = &fighterDerivatives, .gyration = { 0.38f, 0.49f, 0.24f }, .flyByWire = true,
        .rollRate = 260.0f, .pitchRate = 58.0f, .yawRate = 24.0f, .response = 7.0f,
        .maxBank = 76.0f, .maxClimb = 45.0f, .cruiseSpeed = 210.0f, .maxSpeed = 420.0f, .topSpeed = 565.0f,
        .cameraDistance = 23.0f, .cameraHeight = 4.8f, .cockpit = { 0.0f, 1.08f, -3.55f },
        .speed = 4, .agility = 5, .stability = 3,
    },
    [AIRCRAFT_TYPHOON] = {
        .key = "typhoon", .name = "Eurofighter Typhoon", .role = "Agile Fighter",
        .summary = "Two engines and a delta wing. It climbs like a rocket and never stops turning.",
        .family = FAMILY_FIGHTER, .engine = ENGINE_JET,
        .mass = 14500.0f, .wingArea = 51.2f, .wingSpan = 10.95f, .length = 15.96f,
        .gearHeight = 2.05f, .bodyRadius = 1.25f, .groundPitch = 0.0f, .retractableGear = true,
        .clSlope = 3.6f, .clMax = 1.65f, .clFlaps = 0.0f,
        .cd0 = 0.019f, .inducedDrag = 0.15f, .machCrit = 0.9f, .waveDrag = 0.02f,
        .thrustStatic = 180000.0f, .power = 0.0f, .maxG = 9.0f,
        .cycle = CYCLE_LOW_BYPASS, .throttleRatio = 1.07f, .machTop = 2.05f, .derivatives = &fighterDerivatives, .gyration = { 0.36f, 0.46f, 0.24f }, .flyByWire = true,
        .rollRate = 270.0f, .pitchRate = 68.0f, .yawRate = 26.0f, .response = 8.0f,
        .maxBank = 78.0f, .maxClimb = 55.0f, .cruiseSpeed = 210.0f, .maxSpeed = 500.0f, .topSpeed = 558.0f,
        .cameraDistance = 25.0f, .cameraHeight = 5.0f, .cockpit = { 0.0f, 1.20f, -4.35f },
        .speed = 4, .agility = 5, .stability = 3,
    },
    [AIRCRAFT_TOMCAT] = {
        .key = "f14", .name = "F-14 Tomcat", .role = "Carrier Fighter",
        .summary = "Wings that open for the deck and fold back for the speed of sound.",
        .family = FAMILY_FIGHTER, .engine = ENGINE_JET,
        .mass = 25000.0f, .wingArea = 52.5f, .wingSpan = 19.5f, .length = 19.1f,
        .gearHeight = 2.35f, .bodyRadius = 1.35f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 4.6f, .clMax = 1.70f, .clFlaps = 0.95f,
        .cd0 = 0.021f, .inducedDrag = 0.06f, .machCrit = 0.9f, .waveDrag = 0.024f,
        .thrustStatic = 240000.0f, .power = 0.0f, .maxG = 7.5f,
        .cycle = CYCLE_LOW_BYPASS, .throttleRatio = 1.07f, .machTop = 2.35f, .derivatives = &fighterDerivatives, .gyration = { 0.38f, 0.426f, 0.23f },
        .rollRate = 170.0f, .pitchRate = 50.0f, .yawRate = 22.0f, .response = 6.0f,
        .maxBank = 74.0f, .maxClimb = 42.0f, .cruiseSpeed = 200.0f, .maxSpeed = 480.0f, .topSpeed = 565.0f,
        .cameraDistance = 30.0f, .cameraHeight = 6.0f, .cockpit = { 0.0f, 1.42f, -6.05f },
        .speed = 4, .agility = 4, .stability = 3,
    },
    [AIRCRAFT_BERKUT] = {
        .key = "su47", .name = "Su-47 Berkut", .role = "Experimental Fighter",
        .summary = "Its wings point forward. There is only one, and it turns when others stall.",
        .family = FAMILY_FIGHTER, .engine = ENGINE_JET,
        .mass = 25700.0f, .wingArea = 61.87f, .wingSpan = 16.7f, .length = 22.6f,
        .gearHeight = 2.55f, .bodyRadius = 1.45f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 4.5f, .clMax = 1.90f, .clFlaps = 0.75f,
        .cd0 = 0.021f, .inducedDrag = 0.085f, .machCrit = 0.9f, .waveDrag = 0.026f,
        .thrustStatic = 300000.0f, .power = 0.0f, .maxG = 9.0f,
        .cycle = CYCLE_LOW_BYPASS, .throttleRatio = 1.07f, .machTop = 1.70f, .derivatives = &fighterDerivatives, .gyration = { 0.38f, 0.462f, 0.23f }, .flyByWire = true,
        .rollRate = 230.0f, .pitchRate = 72.0f, .yawRate = 28.0f, .response = 7.5f,
        .maxBank = 78.0f, .maxClimb = 50.0f, .cruiseSpeed = 205.0f, .maxSpeed = 480.0f, .topSpeed = 518.0f,
        .cameraDistance = 31.0f, .cameraHeight = 6.2f, .cockpit = { 0.0f, 1.42f, -8.80f },
        .speed = 4, .agility = 5, .stability = 2,
    },
    [AIRCRAFT_SR71] = {
        .key = "sr71", .name = "SR-71 Blackbird", .role = "Extreme Speed",
        .summary = "Nothing is faster, and nothing needs more room to turn.",
        .family = FAMILY_STRATEGIC, .engine = ENGINE_JET,
        .mass = 42000.0f, .wingArea = 167.2f, .wingSpan = 16.9f, .length = 32.7f,
        .gearHeight = 2.6f, .bodyRadius = 1.3f, .groundPitch = 0.0f, .retractableGear = true,
        .clSlope = 2.7f, .clMax = 0.95f, .clFlaps = 0.0f,
        .cd0 = 0.0095f, .inducedDrag = 0.22f, .machCrit = 0.92f, .waveDrag = 0.0075f,
        .thrustStatic = 302000.0f, .power = 0.0f, .maxG = 3.5f,
        .cycle = CYCLE_TURBOJET, .throttleRatio = 1.90f, .machTop = 3.35f, .derivatives = &deltaDerivatives, .gyration = { 0.35f, 0.477f, 0.24f },
        .rollRate = 80.0f, .pitchRate = 24.0f, .yawRate = 12.0f, .response = 3.6f,
        .maxBank = 64.0f, .maxClimb = 28.0f, .cruiseSpeed = 330.0f, .maxSpeed = 900.0f,
        .cameraDistance = 42.0f, .cameraHeight = 8.5f, .cockpit = { 0.0f, 1.25f, -11.2f },
        .speed = 5, .agility = 1, .stability = 3,
    },
    [AIRCRAFT_B2] = {
        .key = "b2", .name = "B-2 Spirit", .role = "Stealth Bomber",
        .summary = "One single wing without a tail. Quiet, smooth and hard to see.",
        .family = FAMILY_STRATEGIC, .engine = ENGINE_JET,
        .mass = 100000.0f, .wingArea = 478.0f, .wingSpan = 52.4f, .length = 21.0f,
        .gearHeight = 3.3f, .bodyRadius = 1.7f, .groundPitch = 0.0f, .retractableGear = true,
        .clSlope = 4.6f, .clMax = 1.25f, .clFlaps = 0.0f,
        .cd0 = 0.0105f, .inducedDrag = 0.062f, .machCrit = 0.8f, .waveDrag = 0.04f,
        .thrustStatic = 308000.0f, .power = 0.0f, .maxG = 2.6f,
        .cycle = CYCLE_LOW_BYPASS, .throttleRatio = 1.07f, .machTop = 0.95f, .derivatives = &wingDerivatives, .gyration = { 0.32f, 0.46f, 0.32f }, .flyByWire = true,
        .rollRate = 42.0f, .pitchRate = 12.0f, .yawRate = 9.0f, .response = 3.0f,
        .maxBank = 48.0f, .maxClimb = 16.0f, .cruiseSpeed = 150.0f, .maxSpeed = 280.0f,
        .cameraDistance = 62.0f, .cameraHeight = 15.0f, .cockpit = { -0.55f, 1.62f, -5.2f },
        .speed = 3, .agility = 2, .stability = 4,
    },
    [AIRCRAFT_FALCON] = {
        .key = "falcon900", .name = "Dassault Falcon 900", .role = "Business Jet",
        .summary = "Three engines and the manners of a fighter. The smallest way to cross an ocean.",
        .family = FAMILY_CIVIL, .engine = ENGINE_JET,
        .mass = 18000.0f, .wingArea = 49.0f, .wingSpan = 19.3f, .length = 20.2f,
        .gearHeight = 2.12f, .bodyRadius = 1.45f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 5.2f, .clMax = 1.55f, .clFlaps = 1.05f,
        .cd0 = 0.0175f, .inducedDrag = 0.05f, .machCrit = 0.82f, .waveDrag = 0.06f,
        .thrustStatic = 63000.0f, .power = 0.0f, .maxG = 3.0f,
        .cycle = CYCLE_FAN, .throttleRatio = 1.07f, .machTop = 0.92f, .derivatives = &airlinerDerivatives, .gyration = { 0.34f, 0.405f, 0.24f },
        .rollRate = 62.0f, .pitchRate = 18.0f, .yawRate = 12.0f, .response = 3.4f,
        .maxBank = 48.0f, .maxClimb = 18.0f, .cruiseSpeed = 150.0f, .maxSpeed = 257.0f,
        .cameraDistance = 34.0f, .cameraHeight = 7.4f, .cockpit = { -0.42f, 0.62f, -7.15f },
        .speed = 3, .agility = 2, .stability = 4,
    },
    [AIRCRAFT_A320] = {
        .key = "a320", .name = "Airbus A320", .role = "Airliner",
        .summary = "Sixty tons of momentum. Plan every turn well ahead.",
        .family = FAMILY_CIVIL, .engine = ENGINE_JET,
        .mass = 60000.0f, .wingArea = 122.6f, .wingSpan = 35.8f, .length = 37.6f,
        .gearHeight = 3.7f, .bodyRadius = 2.2f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 5.4f, .clMax = 1.6f, .clFlaps = 1.1f,
        .cd0 = 0.021f, .inducedDrag = 0.041f, .machCrit = 0.76f, .waveDrag = 0.06f,
        .thrustStatic = 236000.0f, .power = 0.0f, .maxG = 2.5f,
        .cycle = CYCLE_FAN, .throttleRatio = 1.07f, .machTop = 0.90f, .derivatives = &airlinerDerivatives, .gyration = { 0.33f, 0.391f, 0.23f }, .flyByWire = true,
        .rollRate = 28.0f, .pitchRate = 8.0f, .yawRate = 8.0f, .response = 2.6f,
        .maxBank = 38.0f, .maxClimb = 14.0f, .cruiseSpeed = 150.0f, .maxSpeed = 250.0f,
        .cameraDistance = 58.0f, .cameraHeight = 12.0f, .cockpit = { -0.5f, 1.35f, -16.2f },
        .speed = 3, .agility = 1, .stability = 4,
    },
    [AIRCRAFT_CONCORDE] = {
        .key = "concorde", .name = "Concorde", .role = "Supersonic Airliner",
        .summary = "Mach 2 with a hundred seats. The nose droops so that you see the runway.",
        .family = FAMILY_CIVIL, .engine = ENGINE_JET,
        .mass = 111000.0f, .wingArea = 358.0f, .wingSpan = 25.6f, .length = 61.7f,
        .gearHeight = 5.3f, .bodyRadius = 1.9f, .groundPitch = 0.0f, .retractableGear = true,
        .clSlope = 3.0f, .clMax = 1.25f, .clFlaps = 0.0f,
        .cd0 = 0.0094f, .inducedDrag = 0.190f, .machCrit = 0.93f, .waveDrag = 0.0028f,
        .thrustStatic = 676000.0f, .power = 0.0f, .maxG = 2.6f,
        .cycle = CYCLE_TURBOJET, .throttleRatio = 1.07f, .machTop = 2.10f, .derivatives = &deltaDerivatives, .gyration = { 0.3f, 0.432f, 0.22f },
        .rollRate = 48.0f, .pitchRate = 10.0f, .yawRate = 8.0f, .response = 2.8f,
        .maxBank = 46.0f, .maxClimb = 20.0f, .cruiseSpeed = 230.0f, .maxSpeed = 600.0f,
        .cameraDistance = 80.0f, .cameraHeight = 15.0f, .cockpit = { -0.42f, 1.18f, -24.6f },
        .speed = 5, .agility = 1, .stability = 3,
    },
    [AIRCRAFT_TU144] = {
        .key = "tu144", .name = "Tupolev Tu-144", .role = "Supersonic Airliner",
        .summary = "The first airliner past the speed of sound. Its mustache helps it land.",
        .family = FAMILY_CIVIL, .engine = ENGINE_JET,
        .mass = 125000.0f, .wingArea = 506.0f, .wingSpan = 28.8f, .length = 65.7f,
        .gearHeight = 5.3f, .bodyRadius = 2.0f, .groundPitch = 0.0f, .retractableGear = true,
        .clSlope = 3.0f, .clMax = 1.25f, .clFlaps = 0.0f,
        .cd0 = 0.0094f, .inducedDrag = 0.21f, .machCrit = 0.93f, .waveDrag = 0.0030f,
        .thrustStatic = 785000.0f, .power = 0.0f, .maxG = 2.6f,
        .cycle = CYCLE_TURBOJET, .throttleRatio = 1.07f, .machTop = 2.15f, .derivatives = &deltaDerivatives, .gyration = { 0.3f, 0.427f, 0.22f },
        .rollRate = 45.0f, .pitchRate = 10.0f, .yawRate = 8.0f, .response = 2.7f,
        .maxBank = 46.0f, .maxClimb = 20.0f, .cruiseSpeed = 230.0f, .maxSpeed = 610.0f,
        .cameraDistance = 88.0f, .cameraHeight = 18.0f, .cockpit = { -0.5f, 1.02f, -28.4f },
        .speed = 5, .agility = 1, .stability = 3,
    },
    [AIRCRAFT_BELUGA] = {
        .key = "belugaxl", .name = "BelugaXL", .role = "Flying Whale",
        .summary = "It carries two wings of an A350 in its head, and it smiles.",
        .family = FAMILY_CIVIL, .engine = ENGINE_JET,
        .mass = 160000.0f, .wingArea = 361.6f, .wingSpan = 60.3f, .length = 63.1f,
        .gearHeight = 6.2f, .bodyRadius = 3.6f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 5.4f, .clMax = 1.60f, .clFlaps = 1.15f,
        .cd0 = 0.030f, .inducedDrag = 0.040f, .machCrit = 0.72f, .waveDrag = 0.06f,
        .thrustStatic = 632000.0f, .power = 0.0f, .maxG = 2.4f,
        .cycle = CYCLE_FAN, .throttleRatio = 1.07f, .machTop = 0.85f, .derivatives = &airlinerDerivatives, .gyration = { 0.33f, 0.391f, 0.23f },
        .rollRate = 22.0f, .pitchRate = 6.0f, .yawRate = 7.0f, .response = 2.2f,
        .maxBank = 36.0f, .maxClimb = 13.0f, .cruiseSpeed = 140.0f, .maxSpeed = 235.0f,
        .cameraDistance = 95.0f, .cameraHeight = 22.0f, .cockpit = { -0.55f, -1.55f, -28.0f },
        .speed = 2, .agility = 1, .stability = 4,
    },
    [AIRCRAFT_JUMBO] = {
        .key = "b747", .name = "Boeing 747", .role = "Queen of the Skies",
        .summary = "Four engines, two decks and the patience of a ship.",
        .family = FAMILY_CIVIL, .engine = ENGINE_JET,
        .mass = 270000.0f, .wingArea = 511.0f, .wingSpan = 59.6f, .length = 70.6f,
        .gearHeight = 5.7f, .bodyRadius = 3.4f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 5.2f, .clMax = 1.60f, .clFlaps = 1.20f,
        .cd0 = 0.018f, .inducedDrag = 0.054f, .machCrit = 0.82f, .waveDrag = 0.06f,
        .thrustStatic = 1080000.0f, .power = 0.0f, .maxG = 2.5f,
        .cycle = CYCLE_FAN, .throttleRatio = 1.07f, .machTop = 0.95f, .derivatives = &airlinerDerivatives, .gyration = { 0.353f, 0.469f, 0.31f },
        .rollRate = 22.0f, .pitchRate = 6.0f, .yawRate = 6.0f, .response = 2.2f,
        .maxBank = 38.0f, .maxClimb = 13.0f, .cruiseSpeed = 150.0f, .maxSpeed = 265.0f,
        .cameraDistance = 100.0f, .cameraHeight = 21.0f, .cockpit = { -0.55f, 3.45f, -27.4f },
        .speed = 3, .agility = 1, .stability = 5,
    },
    [AIRCRAFT_MRIYA] = {
        .key = "an225", .name = "Antonov An-225", .role = "The Largest of All",
        .summary = "Six engines, thirty-two wheels and room for a space shuttle.",
        .family = FAMILY_CIVIL, .engine = ENGINE_JET,
        .mass = 400000.0f, .wingArea = 905.0f, .wingSpan = 88.4f, .length = 84.0f,
        .gearHeight = 5.7f, .bodyRadius = 3.9f, .groundPitch = 0.0f, .retractableGear = true, .hasFlaps = true,
        .clSlope = 5.2f, .clMax = 1.60f, .clFlaps = 1.15f,
        .cd0 = 0.022f, .inducedDrag = 0.044f, .machCrit = 0.74f, .waveDrag = 0.06f,
        .thrustStatic = 1377000.0f, .power = 0.0f, .maxG = 2.3f,
        .cycle = CYCLE_FAN, .throttleRatio = 1.07f, .machTop = 0.85f, .derivatives = &airlinerDerivatives, .gyration = { 0.34f, 0.447f, 0.31f },
        .rollRate = 16.0f, .pitchRate = 5.0f, .yawRate = 5.0f, .response = 2.0f,
        .maxBank = 34.0f, .maxClimb = 11.0f, .cruiseSpeed = 140.0f, .maxSpeed = 235.0f,
        .cameraDistance = 128.0f, .cameraHeight = 27.0f, .cockpit = { -0.75f, 2.35f, -36.2f },
        .speed = 2, .agility = 1, .stability = 5,
    },
    [AIRCRAFT_H145] = {
        .key = "h145", .name = "H145", .role = "Rescue Helicopter",
        .summary = "Steady in the hover. Made for precise work in tight places.",
        .family = FAMILY_HELICOPTER, .engine = ENGINE_ROTOR,
        .mass = 3500.0f, .wingArea = 0.0f, .wingSpan = 11.0f, .length = 13.6f,
        .gearHeight = 1.75f, .bodyRadius = 0.95f, .groundPitch = 0.0f,
        .cd0 = 2.3f, .thrustStatic = 60000.0f, .power = 1300000.0f, .maxG = 2.5f,
        .rollRate = 65.0f, .pitchRate = 45.0f, .yawRate = 60.0f, .response = 4.5f,
        .maxBank = 40.0f, .maxClimb = 11.0f, .cruiseSpeed = 58.0f, .maxSpeed = 70.0f,
        .cameraDistance = 17.0f, .cameraHeight = 4.2f, .cockpit = { -0.42f, 0.42f, -1.75f },
        .speed = 1, .agility = 3, .stability = 5,
    },
    [AIRCRAFT_APACHE] = {
        .key = "ah64", .name = "AH-64 Apache", .role = "Attack Helicopter",
        .summary = "Quick on the controls and at home close to the ground.",
        .family = FAMILY_HELICOPTER, .engine = ENGINE_ROTOR,
        .mass = 7500.0f, .wingArea = 0.0f, .wingSpan = 14.6f, .length = 17.7f,
        .gearHeight = 2.15f, .bodyRadius = 1.1f, .groundPitch = 2.0f,
        .cd0 = 3.4f, .thrustStatic = 132000.0f, .power = 2500000.0f, .maxG = 3.0f,
        .rollRate = 90.0f, .pitchRate = 60.0f, .yawRate = 75.0f, .response = 5.0f,
        .maxBank = 48.0f, .maxClimb = 14.0f, .cruiseSpeed = 65.0f, .maxSpeed = 80.0f,
        .cameraDistance = 21.0f, .cameraHeight = 5.0f, .cockpit = { 0.0f, 0.95f, -2.7f },
        .speed = 2, .agility = 4, .stability = 3,
    },
    [AIRCRAFT_MI26] = {
        .key = "mi26", .name = "Mil Mi-26", .role = "Heavy Helicopter",
        .summary = "Eight blades that lift twenty tons. Give it time to stop.",
        .family = FAMILY_HELICOPTER, .engine = ENGINE_ROTOR,
        .mass = 38000.0f, .wingArea = 0.0f, .wingSpan = 32.0f, .length = 40.0f,
        .gearHeight = 3.7f, .bodyRadius = 2.3f, .groundPitch = 0.0f,
        .cd0 = 12.0f, .thrustStatic = 610000.0f, .power = 17000000.0f, .maxG = 2.0f,
        .rollRate = 38.0f, .pitchRate = 28.0f, .yawRate = 38.0f, .response = 3.0f,
        .maxBank = 32.0f, .maxClimb = 10.0f, .cruiseSpeed = 62.0f, .maxSpeed = 80.0f,
        .cameraDistance = 47.0f, .cameraHeight = 10.5f, .cockpit = { -0.65f, 1.05f, -11.4f },
        .speed = 2, .agility = 2, .stability = 5,
    },
    [AIRCRAFT_HINDENBURG] = {
        .key = "lz129", .name = "LZ 129 Hindenburg", .role = "Airship of 1936",
        .summary = "Longer than three jumbos, and it floats. It turns when it feels like it.",
        .family = FAMILY_AIRSHIP, .engine = ENGINE_AIRSHIP,
        .mass = 215000.0f, .wingArea = 6500.0f, .wingSpan = 41.2f, .length = 245.0f,
        .gearHeight = 24.6f, .bodyRadius = 22.0f, .groundPitch = 0.0f,
        .cd0 = 0.062f, .gasVolume = 200000.0f,
        .thrustStatic = 131000.0f, .power = 3560000.0f, .maxG = 1.3f,
        .rollRate = 3.0f, .pitchRate = 1.5f, .yawRate = 2.0f, .response = 0.5f,
        .maxBank = 6.0f, .maxClimb = 7.0f, .cruiseSpeed = 30.0f, .maxSpeed = 38.0f,
        .cameraDistance = 265.0f, .cameraHeight = 48.0f, .cockpit = { 0.0f, -21.6f, -72.0f },
        .speed = 1, .agility = 1, .stability = 5,
    },
};

const AircraftSpec *GetAircraft(AircraftId id) {
    if ((int)id < 0 || id >= AIRCRAFT_COUNT) id = AIRCRAFT_CESSNA;
    return &catalog[id];
}

const char *GetFamilyName(AircraftFamily family) {
    static const char *const names[FAMILY_COUNT] = { "Light Airplanes", "Classic Fighters", "Jet Fighters", "Strategic Jets", "Civil Jets", "Helicopters", "Airships" };
    return (int)family >= 0 && family < FAMILY_COUNT ? names[family] : "";
}

bool IsHelicopter(AircraftId id) { return GetAircraft(id)->engine == ENGINE_ROTOR; }

bool CanHover(AircraftId id) { return GetAircraft(id)->engine == ENGINE_ROTOR || GetAircraft(id)->engine == ENGINE_AIRSHIP; }

AircraftId FindAircraft(const char *key) {
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        if (strcmp(catalog[i].key, key) == 0) return (AircraftId)i;
    }
    return AIRCRAFT_COUNT;
}

float GetStallSpeed(const AircraftSpec *spec, bool flapsDown) {
    if (spec->engine == ENGINE_ROTOR || spec->engine == ENGINE_AIRSHIP) return 0.0f;
    float cl = spec->clMax + (flapsDown ? spec->clFlaps : 0.0f);
    return sqrtf(2.0f * spec->mass * GRAVITY / (1.225f * spec->wingArea * cl));
}

float GetTopSpeed(const AircraftSpec *spec) { return fmaxf(spec->topSpeed, spec->maxSpeed); }
