#include "flight.h"

#include <math.h>

#define SEA_LEVEL_DENSITY 1.225f
#define ZERO_LIFT_ANGLE 0.035f      // The wing already lifts a little when level.

static const Vector3 worldUp = { 0.0f, 1.0f, 0.0f };

Vector3 GetForward(const Flight *flight) { return Vector3RotateByQuaternion((Vector3){ 0.0f, 0.0f, -1.0f }, flight->attitude); }
Vector3 GetRight(const Flight *flight) { return Vector3RotateByQuaternion((Vector3){ 1.0f, 0.0f, 0.0f }, flight->attitude); }
Vector3 GetUp(const Flight *flight) { return Vector3RotateByQuaternion((Vector3){ 0.0f, 1.0f, 0.0f }, flight->attitude); }

const char *GetCrashText(CrashReason reason) {
    switch (reason) {
        case CRASH_TERRAIN: return "You Flew Into the Ground";
        case CRASH_WATER: return "You Went Into the Water";
        case CRASH_OBSTACLE: return "You Hit an Obstacle";
        case CRASH_HARD_LANDING: return "The Touchdown Was Too Hard";
        case CRASH_WING_STRIKE: return "A Wing Hit the Ground";
        case CRASH_NOSE_STRIKE: return "The Nose Hit the Ground";
        case CRASH_GEAR_UP: return "The Landing Gear Was Up";
        case CRASH_ROUGH_GROUND: return "The Ground Was Too Rough";
        case CRASH_SLIDING: return "You Touched Down Too Fast";
        case CRASH_NONE: default: return "";
    }
}

float GetGroundSpeed(const Flight *flight) {
    Vector3 relative = Vector3Subtract(flight->velocity, flight->ground.velocity);
    return sqrtf(relative.x * relative.x + relative.z * relative.z);
}

static void UpdateAttitudeReadings(Flight *flight) {
    Vector3 forward = GetForward(flight), right = GetRight(flight), up = GetUp(flight);
    flight->pitch = asinf(ClampF(forward.y, -1.0f, 1.0f));
    flight->bank = atan2f(-right.y, up.y);
    flight->heading = atan2f(forward.x, -forward.z);
}

static void UpdateGroundReadings(Flight *flight, const World *world) {
    flight->ground = GetGround(world, flight->position.x, flight->position.y, flight->position.z);
    flight->altitude = flight->position.y;
    flight->heightAboveGround = flight->position.y - flight->ground.height - flight->spec->gearHeight;
    flight->verticalSpeed = flight->velocity.y;
}

void StartFlight(Flight *flight, const World *world, AircraftId id, Vector3 position,
                 float headingDegrees, float speed, bool onGround, bool assisted) {
    const AircraftSpec *spec = GetAircraft(id);
    *flight = (Flight){ .id = id, .spec = spec, .assisted = assisted, .sinkLimit = assisted ? 7.0f : 4.5f, .gLoad = 1.0f };
    bool helicopter = IsHelicopter(id), hovers = CanHover(id);
    float yaw = headingDegrees * DEG2RAD;
    Quaternion turn = QuaternionFromAxisAngle(worldUp, yaw);
    float pitch = onGround ? spec->groundPitch * DEG2RAD : 0.0f;
    flight->attitude = QuaternionMultiply(turn, QuaternionFromAxisAngle((Vector3){ 1.0f, 0.0f, 0.0f }, pitch));
    flight->position = position;
    flight->gearDown = onGround || !spec->retractableGear;
    flight->gear = flight->gearDown ? 1.0f : 0.0f;
    if (onGround) {
        flight->ground = GetGround(world, position.x, position.y + 200.0f, position.z);
        flight->position.y = flight->ground.height + spec->gearHeight;
        flight->velocity = flight->ground.velocity;
        flight->onGround = true;
        flight->flapsDown = spec->hasFlaps;
        flight->flaps = spec->hasFlaps ? 1.0f : 0.0f;
        flight->throttle = 0.0f;
        flight->power = helicopter ? 0.35f : 0.0f;
    } else {
        flight->velocity = Vector3Scale(GetForward(flight), speed);
        flight->throttle = hovers ? Saturate(speed / spec->maxSpeed) : 0.65f;
        if (helicopter && !assisted) flight->throttle = spec->mass * GRAVITY / spec->thrustStatic;
        flight->power = helicopter ? spec->mass * GRAVITY / spec->thrustStatic : flight->throttle;
    }
    flight->airspeed = Vector3Length(flight->velocity);
    UpdateAttitudeReadings(flight);
    UpdateGroundReadings(flight, world);
}

float GetThinAir(float altitude) { return expf(fmaxf(altitude - 3000.0f, 0.0f) / 18000.0f); }

// Sound is slower in cold air, up to where the air stops getting colder.
static float SpeedOfSound(float altitude) { return 340.0f - 0.0041f * ClampF(altitude, 0.0f, 11000.0f); }

static float AirDensity(float altitude) { return SEA_LEVEL_DENSITY * expf(-fmaxf(altitude, 0.0f) / 9000.0f); }

// Lift coefficient with a soft break past the stall angle.
static float LiftCurve(const AircraftSpec *spec, float alpha, float flaps, float *stall) {
    float effective = alpha + ZERO_LIFT_ANGLE;
    float limit = spec->clMax / spec->clSlope;
    float magnitude = fabsf(effective);
    float sign = effective < 0.0f ? -1.0f : 1.0f;
    float cl = fminf(magnitude * spec->clSlope, spec->clMax);
    *stall = SmoothStep(limit, limit + 0.14f, magnitude);
    cl *= 1.0f - 0.45f * *stall;
    cl *= fmaxf(cosf(ClampF(alpha, -1.5f, 1.5f)), 0.0f);
    return cl * sign + spec->clFlaps * flaps * (1.0f - *stall);
}

static float WantedAlpha(const AircraftSpec *spec, float loadFactor, float dynamicPressure, float flaps) {
    float cl = loadFactor * spec->mass * GRAVITY / fmaxf(dynamicPressure * spec->wingArea, 1.0f);
    float alpha = (cl - spec->clFlaps * flaps) / spec->clSlope - ZERO_LIFT_ANGLE;
    float limit = spec->clMax / spec->clSlope;
    return ClampF(alpha, -0.7f * limit, 0.88f * limit - ZERO_LIFT_ANGLE);
}

static void MoveThrottle(Flight *flight, PilotInput input, float low, float rate, float dt) {
    if (input.throttleSet >= 0.0f) flight->throttle = Lerp(low, 1.0f, Saturate(input.throttleSet));
    flight->throttle = ClampF(flight->throttle + input.throttleChange * rate * dt, low, 1.0f);
}

static void RotateBody(Flight *flight, float dt) {
    Vector3 spin = { flight->rates.x, -flight->rates.y, -flight->rates.z };
    float speed = Vector3Length(spin);
    if (speed > 0.00001f) {
        Quaternion delta = QuaternionFromAxisAngle(Vector3Scale(spin, 1.0f / speed), speed * dt);
        flight->attitude = QuaternionNormalize(QuaternionMultiply(flight->attitude, delta));
    }
    UpdateAttitudeReadings(flight);
}

// --- Airplanes -------------------------------------------------------------

typedef struct RateCommand { float pitch, yaw, roll; } RateCommand;

// The assisted mode: the stick asks for a bank and a climb angle, and this
// function works out the rates that fly them safely.
static RateCommand FlyAssisted(Flight *flight, PilotInput input, float dynamicPressure, float airspeed) {
    const AircraftSpec *spec = flight->spec;
    float safeSpeed = fmaxf(airspeed, 12.0f);
    float stallSpeed = GetStallSpeed(spec, flight->flaps > 0.5f) * GetThinAir(flight->position.y);
    float path = asinf(ClampF(flight->velocity.y / fmaxf(Vector3Length(flight->velocity), 1.0f), -1.0f, 1.0f));
    float maxRoll = spec->rollRate * DEG2RAD, maxPitch = spec->pitchRate * DEG2RAD;
    RateCommand command = { 0 };

    bool pulling = flight->aerobatic && input.pitch > 0.6f && !flight->onGround;
    bool steep = fabsf(flight->pitch) > 55.0f * DEG2RAD || fabsf(flight->bank) > 100.0f * DEG2RAD;
    float loadFactor;
    if (pulling) {
        // A full pull keeps going over the top.
        loadFactor = fminf(spec->maxG * 0.75f, 5.0f) * input.pitch;
        command.roll = steep ? 0.0f : ClampF((input.roll * spec->maxBank * DEG2RAD - flight->bank) * 3.0f, -maxRoll, maxRoll);
    } else {
        float maxBank = spec->maxBank * DEG2RAD * SmoothStep(1.0f * stallSpeed, 1.5f * stallSpeed, airspeed);
        // Keep the wingtips away from the ground.
        maxBank *= 0.12f + 0.88f * SmoothStep(0.15f, 1.6f, flight->heightAboveGround / spec->wingSpan);
        command.roll = ClampF((input.roll * maxBank - flight->bank) * 3.0f, -maxRoll, maxRoll);
        float climb = input.pitch * spec->maxClimb * DEG2RAD * (input.pitch < 0.0f ? 1.5f : 1.0f);
        // Slow flight trades the climb for speed, long before the wing stalls.
        float energy = SmoothStep(1.05f, 1.35f, airspeed / stallSpeed);
        climb = Lerp(fminf(climb, -0.10f), climb, energy);
        // Close to the ground the descent softens into a flare.
        if (flight->heightAboveGround < 40.0f && (flight->gear > 0.5f || flight->ditching)) {
            float above = fmaxf(flight->heightAboveGround, 0.0f);
            // A short deck needs a firm arrival instead of a long float.
            float sink = flight->ground.surface == SURFACE_DECK ? 3.4f + above * 0.5f : 1.1f + above * 0.30f;
            float softest = -sink / safeSpeed;
            climb = fmaxf(climb, softest);
        }
        float turnUp = ClampF((climb - path) * 1.6f, -0.6f, 0.6f);
        turnUp = ClampF(turnUp, -(spec->maxG * 0.5f) * GRAVITY / safeSpeed, (spec->maxG * 0.6f) * GRAVITY / safeSpeed);
        float cosBank = fmaxf(cosf(flight->bank), 0.28f);
        loadFactor = ClampF((cosf(path) + safeSpeed * turnUp / GRAVITY) / cosBank, -1.0f, spec->maxG * 0.85f);
        if (fabsf(flight->bank) > 100.0f * DEG2RAD) loadFactor = 0.3f;
    }
    float wanted = WantedAlpha(spec, loadFactor, dynamicPressure, flight->flaps);
    float follow = (flight->lift / spec->mass - GRAVITY * cosf(path) * cosf(flight->bank)) / safeSpeed;
    command.pitch = ClampF((wanted - flight->angleOfAttack) * 4.0f + follow, -maxPitch * 1.3f, maxPitch * 1.3f);
    command.yaw = GRAVITY * sinf(flight->bank) * cosf(flight->pitch) / safeSpeed + input.yaw * spec->yawRate * DEG2RAD * 0.6f;

    // Gear and flaps look after themselves.
    float cleanStall = GetStallSpeed(spec, false);
    bool slowing = flight->throttle < 0.35f;
    if (spec->retractableGear && !flight->onGround) {
        bool climbing = flight->velocity.y > 1.0f && flight->throttle > 0.5f;
        bool fast = airspeed > 3.4f * cleanStall;
        if (flight->heightAboveGround > 30.0f && (climbing || fast)) flight->gearDown = false;
        bool arriving = flight->heightAboveGround < 320.0f && flight->velocity.y < 1.0f && (slowing || airspeed < 1.8f * cleanStall);
        if (arriving && !fast && !flight->ditching) flight->gearDown = true;
    }
    if (spec->hasFlaps) {
        if (airspeed > 2.7f * cleanStall || (airspeed > 1.6f * cleanStall && !slowing)) flight->flapsDown = false;
        if (airspeed < 1.4f * cleanStall || (airspeed < 2.4f * cleanStall && slowing)) flight->flapsDown = true;
    }
    return command;
}

static RateCommand FlyRealistic(const Flight *flight, PilotInput input) {
    const AircraftSpec *spec = flight->spec;
    float overload = SmoothStep(spec->maxG * 0.85f, spec->maxG * 1.15f, fabsf(flight->gLoad));
    return (RateCommand){
        .pitch = input.pitch * spec->pitchRate * DEG2RAD * (1.0f - 0.8f * overload),
        .roll = input.roll * spec->rollRate * DEG2RAD,
        .yaw = input.yaw * spec->yawRate * DEG2RAD,
    };
}

static void StepAirplane(Flight *flight, const World *world, PilotInput input, float dt) {
    const AircraftSpec *spec = flight->spec;
    Vector3 forward = GetForward(flight), right = GetRight(flight), up = GetUp(flight);
    Vector3 air = Vector3Subtract(flight->velocity, GetWind(world, flight->position));
    float airspeed = Vector3Length(air);
    Vector3 airDirection = airspeed > 0.5f ? Vector3Scale(air, 1.0f / airspeed) : forward;
    float ahead = Vector3DotProduct(air, forward);
    float alpha = airspeed > 2.0f ? atan2f(-Vector3DotProduct(air, up), fmaxf(ahead, 0.1f)) : 0.0f;
    float beta = airspeed > 2.0f ? asinf(ClampF(Vector3DotProduct(airDirection, right), -1.0f, 1.0f)) : 0.0f;
    float density = AirDensity(flight->position.y);
    float dynamicPressure = 0.5f * density * airspeed * airspeed;
    flight->airspeed = airspeed;
    flight->angleOfAttack = alpha;
    flight->sideslip = beta;
    flight->mach = airspeed / SpeedOfSound(flight->position.y);

    // Engine.
    MoveThrottle(flight, input, 0.0f, 0.45f, dt);
    float wantedPower = flight->engineFailed ? 0.0f : flight->throttle;
    flight->power = Damp(flight->power, wantedPower, spec->engine == ENGINE_JET ? 1.3f : 3.0f, dt);
    float thrust = flight->power * spec->thrustStatic;
    if (spec->engine == ENGINE_PISTON) thrust = fminf(thrust, flight->power * spec->power * 0.82f / fmaxf(airspeed, 1.0f));
    thrust *= powf(density / SEA_LEVEL_DENSITY, 0.7f) * (1.0f + spec->ram * fmaxf(flight->mach - 0.8f, 0.0f));

    // Wing.
    float stall = 0.0f;
    float cl = LiftCurve(spec, alpha, flight->flaps, &stall);
    flight->stall = airspeed > 8.0f && !flight->onGround ? stall : 0.0f;
    float clearance = Saturate((flight->heightAboveGround + 1.0f) / spec->wingSpan);
    float groundEffect = 1.0f - SmoothStep(0.0f, 1.0f, clearance);
    float cd = spec->cd0 + spec->inducedDrag * cl * cl * (1.0f - 0.45f * groundEffect);
    cd += flight->gear * (spec->retractableGear ? 0.030f : 0.0f) + flight->flaps * 0.045f;
    cd += stall * 0.9f * fabsf(sinf(alpha)) + fabsf(beta) * 0.12f;
    float overCritical = fmaxf(flight->mach - spec->machCrit, 0.0f);
    cd += spec->waveDrag * overCritical * overCritical;
    // Airbrakes. In assisted mode they also open when the throttle is closed.
    bool coasting = flight->assisted && !flight->engineFailed && flight->throttle < 0.04f;
    if ((input.brake || coasting) && !flight->onGround) cd += input.brake ? 0.07f : 0.03f;

    float force = dynamicPressure * spec->wingArea;
    flight->lift = force * cl * (1.0f + 0.12f * groundEffect);
    Vector3 liftDirection = Vector3Normalize(Vector3CrossProduct(right, airDirection));
    Vector3 total = Vector3Scale(forward, thrust);
    total = Vector3Add(total, Vector3Scale(liftDirection, flight->lift));
    total = Vector3Add(total, Vector3Scale(airDirection, -force * cd));
    total = Vector3Add(total, Vector3Scale(right, -force * 0.75f * beta));
    Vector3 acceleration = Vector3Scale(total, 1.0f / spec->mass);
    flight->gLoad = Damp(flight->gLoad, Vector3DotProduct(acceleration, up) / GRAVITY, 8.0f, dt);
    acceleration.y -= GRAVITY;

    // Attitude.
    float authority = Saturate(airspeed / spec->cruiseSpeed * 1.7f);
    RateCommand command = flight->assisted ? FlyAssisted(flight, input, dynamicPressure, airspeed) : FlyRealistic(flight, input);
    float grip = spec->response * (0.25f + 0.75f * authority);
    float reach = flight->assisted ? 1.0f : authority;
    if (flight->onGround) {
        // On the wheels the stick steers, and the nose only rises when there is enough speed.
        float speed = GetGroundSpeed(flight);
        float steer = ClampF(input.yaw + input.roll, -1.0f, 1.0f);
        float turn = steer * ClampF(speed / 9.0f, 0.0f, 1.0f) * 0.55f / (1.0f + speed / 28.0f);
        flight->rates.y = Damp(flight->rates.y, turn, 5.0f, dt);
        flight->rates.z = Damp(flight->rates.z, ClampF(-flight->bank * 4.0f, -1.0f, 1.0f), 10.0f, dt);
        bool rotating = input.pitch > 0.1f && airspeed > GetStallSpeed(spec, flight->flaps > 0.5f) * 0.95f;
        float rest = SmoothStep(0.55f, 0.85f, airspeed / GetStallSpeed(spec, false));
        float restPitch = spec->groundPitch * DEG2RAD * (1.0f - rest);     // The tail lifts first.
        if (rotating && flight->pitch < 14.0f * DEG2RAD) flight->rates.x = Damp(flight->rates.x, 0.14f * input.pitch, 5.0f, dt);
        else flight->rates.x = Damp(flight->rates.x, ClampF((restPitch - flight->pitch) * 2.0f, -0.5f, 0.5f), 6.0f, dt);
    } else {
        flight->rates.x += ((command.pitch * reach - flight->rates.x) * grip - stall * 1.6f) * dt;
        flight->rates.z += (command.roll * reach - flight->rates.z) * grip * 1.3f * dt;
        flight->rates.y += ((command.yaw * reach - flight->rates.y) * grip * 0.8f + beta * 5.0f * authority * authority) * dt;
        if (!flight->assisted) {
            // Natural stability: the nose drifts back to where the air comes from, and a stalled wing drops.
            float neutral = WantedAlpha(spec, 1.0f, dynamicPressure, flight->flaps);
            flight->rates.x += (neutral - alpha) * 1.5f * authority * (1.0f - fabsf(input.pitch)) * dt;
            flight->rates.z += stall * Noise2(world->time * 0.8f, 0.5f, 91U) * 5.0f * dt;
            flight->rates.z -= beta * 0.8f * authority * dt;
        }
    }
    flight->elevator = Damp(flight->elevator, ClampF(input.pitch + (flight->assisted ? flight->rates.x * 0.8f : 0.0f), -1.0f, 1.0f), 12.0f, dt);
    flight->aileron = Damp(flight->aileron, ClampF((command.roll - flight->rates.z) * 0.5f + input.roll * 0.5f, -1.0f, 1.0f), 12.0f, dt);
    flight->rudder = Damp(flight->rudder, ClampF(input.yaw + (flight->onGround ? input.roll : 0.0f), -1.0f, 1.0f), 12.0f, dt);

    flight->velocity = Vector3Add(flight->velocity, Vector3Scale(acceleration, dt));
    flight->rotorAngle = fmodf(flight->rotorAngle + (6.0f + 190.0f * flight->power) * dt, 2.0f * PI);
}

// --- Helicopters -----------------------------------------------------------

static void StepHelicopter(Flight *flight, const World *world, PilotInput input, float dt) {
    const AircraftSpec *spec = flight->spec;
    Vector3 up = GetUp(flight), forward = GetForward(flight), right = GetRight(flight);
    Vector3 air = Vector3Subtract(flight->velocity, GetWind(world, flight->position));
    float density = AirDensity(flight->position.y);
    flight->airspeed = Vector3Length(air);
    flight->mach = flight->airspeed / 340.0f;
    flight->angleOfAttack = 0.0f;
    float weight = spec->mass * GRAVITY;

    // The fuselage is slippery ahead and draggy sideways. The rotor disc resists vertical motion.
    float dragScale = 0.5f * density * flight->airspeed * spec->cd0;
    Vector3 drag = Vector3Scale(forward, -Vector3DotProduct(air, forward) * dragScale);
    drag = Vector3Add(drag, Vector3Scale(right, -Vector3DotProduct(air, right) * dragScale * 3.0f));
    drag = Vector3Add(drag, Vector3Scale(up, -Vector3DotProduct(air, up) * dragScale * 5.0f));

    float height = fmaxf(flight->heightAboveGround + spec->gearHeight, 0.5f);
    float cushion = 1.0f + 0.16f * expf(-height / (spec->wingSpan * 0.5f));
    float maxLift = flight->engineFailed ? weight * 0.72f : spec->thrustStatic * density / SEA_LEVEL_DENSITY * cushion;
    float maxRoll = spec->rollRate * DEG2RAD, maxPitch = spec->pitchRate * DEG2RAD;
    float wantedLift;
    RateCommand command = { 0 };

    if (flight->assisted) {
        MoveThrottle(flight, input, -0.25f, 0.55f, dt);
        if (input.brake) flight->throttle = Approach(flight->throttle, 0.0f, 1.6f * dt);
        if (input.throttleChange == 0.0f && fabsf(flight->throttle) < 0.03f) flight->throttle = 0.0f;

        // Near a moving deck the hover is held relative to the deck.
        Vector3 reference = Vector3Scale(flight->ground.velocity, 1.0f - SmoothStep(25.0f, 60.0f, flight->heightAboveGround));
        Vector3 ground = Vector3Subtract(flight->velocity, reference);
        Vector3 level = Vector3Normalize((Vector3){ forward.x, 0.0f, forward.z });
        Vector3 side = { -level.z, 0.0f, level.x };
        float speedAhead = Vector3DotProduct(ground, level), speedSide = Vector3DotProduct(ground, side);
        float trackSpeed = fabsf(speedAhead);
        float wantedSpeed = flight->throttle * spec->maxSpeed;

        float maxTurn = fminf(spec->yawRate * DEG2RAD * 0.7f, GRAVITY * tanf(spec->maxBank * DEG2RAD) / fmaxf(trackSpeed, 1.0f));
        float turn = input.roll * maxTurn;
        float accelerateAhead = ClampF((wantedSpeed - speedAhead) * 0.55f - Vector3DotProduct(drag, level) / spec->mass, -4.2f, 4.8f);
        float accelerateSide = speedAhead * turn - speedSide * 0.8f - Vector3DotProduct(drag, side) / spec->mass;
        float wantedPitch = -atanf(accelerateAhead / GRAVITY);
        float wantedBank = ClampF(atanf(accelerateSide / GRAVITY), -spec->maxBank * DEG2RAD, spec->maxBank * DEG2RAD);

        float wantedClimb = input.pitch * spec->maxClimb;
        float softest = -(0.7f + fmaxf(flight->heightAboveGround, 0.0f) * 0.38f);
        wantedClimb = fmaxf(wantedClimb, softest);
        float lift = spec->mass * (GRAVITY + ClampF((wantedClimb - flight->velocity.y) * 2.2f, -6.0f, 6.0f)) - drag.y;
        wantedLift = lift / fmaxf(up.y, 0.5f);
        if (flight->onGround && input.pitch <= 0.05f) {
            wantedLift = weight * 0.3f;
            wantedPitch = spec->groundPitch * DEG2RAD;
            wantedBank = 0.0f;
        }
        command.pitch = ClampF((wantedPitch - flight->pitch) * 4.0f, -maxPitch, maxPitch);
        command.roll = ClampF((wantedBank - flight->bank) * 4.0f, -maxRoll, maxRoll);
        command.yaw = turn + input.yaw * spec->yawRate * DEG2RAD * 0.7f;
        if (flight->onGround) command.yaw *= 0.3f;
    } else {
        MoveThrottle(flight, input, 0.0f, 0.40f, dt);
        float translational = 1.0f + 0.12f * SmoothStep(6.0f, 24.0f, flight->airspeed);
        // Sinking straight down into its own downwash robs the rotor of lift.
        float wash = SmoothStep(7.0f, 14.0f, -flight->velocity.y) * (1.0f - SmoothStep(6.0f, 14.0f, GetGroundSpeed(flight)));
        wantedLift = flight->throttle * maxLift * translational * (1.0f - 0.35f * wash);
        command.pitch = input.pitch * maxPitch - flight->pitch * 0.35f;
        command.roll = input.roll * maxRoll - flight->bank * 0.35f;
        // More collective means more torque, which the pedals must hold.
        float torque = (flight->power - weight / spec->thrustStatic) * -0.7f;
        command.yaw = input.yaw * spec->yawRate * DEG2RAD + torque * (1.0f - SmoothStep(10.0f, 35.0f, flight->airspeed));
        Vector3 local = { Vector3DotProduct(air, right), 0.0f, 0.0f };
        command.yaw += ClampF(local.x * 0.02f, -0.4f, 0.4f) * SmoothStep(8.0f, 25.0f, flight->airspeed);
        if (flight->onGround) { command.pitch *= 0.2f; command.roll *= 0.2f; command.yaw *= 0.3f; }
    }

    wantedLift = ClampF(wantedLift, 0.0f, maxLift);
    flight->power = Damp(flight->power, wantedLift / spec->thrustStatic, 7.0f, dt);
    flight->lift = fminf(flight->power * spec->thrustStatic, maxLift);
    float grip = spec->response;
    flight->rates.x = Damp(flight->rates.x, command.pitch, grip, dt);
    flight->rates.y = Damp(flight->rates.y, command.yaw, grip, dt);
    flight->rates.z = Damp(flight->rates.z, command.roll, grip, dt);

    Vector3 total = Vector3Add(Vector3Scale(up, flight->lift), drag);
    Vector3 acceleration = Vector3Scale(total, 1.0f / spec->mass);
    flight->gLoad = Damp(flight->gLoad, Vector3DotProduct(acceleration, up) / GRAVITY, 8.0f, dt);
    acceleration.y -= GRAVITY;
    flight->velocity = Vector3Add(flight->velocity, Vector3Scale(acceleration, dt));
    flight->elevator = Damp(flight->elevator, input.pitch, 10.0f, dt);
    flight->aileron = Damp(flight->aileron, input.roll, 10.0f, dt);
    flight->rudder = Damp(flight->rudder, input.yaw, 10.0f, dt);
    flight->rotorAngle = fmodf(flight->rotorAngle + (flight->engineFailed ? 16.0f : 30.0f) * dt, 2.0f * PI);
}

// --- Airships --------------------------------------------------------------

// Gas holds the weight, so the engines only push. Everything takes its time.
static void StepAirship(Flight *flight, const World *world, PilotInput input, float dt) {
    const AircraftSpec *spec = flight->spec;
    Vector3 up = GetUp(flight), forward = GetForward(flight), right = GetRight(flight);
    Vector3 air = Vector3Subtract(flight->velocity, GetWind(world, flight->position));
    float density = AirDensity(flight->position.y), weight = spec->mass * GRAVITY;
    float ahead = Vector3DotProduct(air, forward);
    flight->airspeed = Vector3Length(air);
    flight->mach = flight->airspeed / 340.0f;
    flight->angleOfAttack = flight->airspeed > 2.0f ? atan2f(-Vector3DotProduct(air, up), fmaxf(ahead, 0.1f)) : 0.0f;

    // Slim from the front, and a wall of cloth from any side.
    float front = PI * spec->wingSpan * spec->wingSpan * 0.25f, flank = spec->wingArea;
    Vector3 drag = Vector3Scale(forward, -0.5f * density * ahead * fabsf(ahead) * front * spec->cd0);
    drag = Vector3Add(drag, Vector3Scale(right, -0.6f * density * flank * flight->airspeed * Vector3DotProduct(air, right)));
    drag = Vector3Add(drag, Vector3Scale(up, -0.6f * density * flank * flight->airspeed * Vector3DotProduct(air, up)));

    float maxTurn = spec->yawRate * DEG2RAD, maxPitch = spec->pitchRate * DEG2RAD, maxRoll = spec->rollRate * DEG2RAD;
    float grip = Saturate(fabsf(ahead) / 15.0f), steer = ClampF(input.roll + input.yaw, -1.0f, 1.0f);
    Vector3 push;
    RateCommand command = { 0 };
    if (flight->assisted) {
        MoveThrottle(flight, input, -0.25f, 0.55f, dt);
        if (input.brake) flight->throttle = Approach(flight->throttle, 0.0f, 1.6f * dt);
        if (input.throttleChange == 0.0f && fabsf(flight->throttle) < 0.03f) flight->throttle = 0.0f;
        Vector3 level = Vector3Normalize((Vector3){ forward.x, 0.0f, forward.z }), side = { -level.z, 0.0f, level.x };
        float speedAhead = Vector3DotProduct(flight->velocity, level), speedSide = Vector3DotProduct(flight->velocity, side);
        command.yaw = steer * maxTurn * (0.40f + 0.60f * grip);
        float accelerateAhead = ClampF((flight->throttle * spec->maxSpeed - speedAhead) * 0.6f, -1.3f, 1.1f);
        float accelerateSide = ClampF(speedAhead * command.yaw - speedSide * 0.7f, -4.0f, 4.0f);
        float climb = fmaxf(input.pitch * spec->maxClimb, -(0.5f + fmaxf(flight->heightAboveGround, 0.0f) * 0.12f));
        if (flight->onGround && input.pitch <= 0.05f) climb = 0.0f;
        push = Vector3Add(Vector3Scale(level, accelerateAhead * spec->mass), Vector3Scale(side, accelerateSide * spec->mass));
        push.y = ClampF((climb - flight->velocity.y) * 1.2f, -1.6f, 1.6f) * spec->mass;
        drag = (Vector3){ 0 };      // The crew trims the ship against the wind.
        flight->power = Damp(flight->power, Saturate(fabsf(flight->throttle) * 0.9f + 0.1f), 2.0f, dt);
        float wantedPitch = flight->onGround ? 0.0f : ClampF(flight->velocity.y / fmaxf(speedAhead, 16.0f), -0.22f, 0.22f);
        command.pitch = ClampF((wantedPitch - flight->pitch) * 0.9f, -maxPitch, maxPitch);
        command.roll = ClampF(steer * grip * spec->maxBank * DEG2RAD - flight->bank, -maxRoll, maxRoll);
    } else {
        MoveThrottle(flight, input, 0.0f, 0.40f, dt);
        // The brake runs the propellers backward.
        float wanted = input.brake ? -0.6f : flight->engineFailed ? 0.0f : flight->throttle;
        flight->power = Damp(flight->power, wanted, 0.9f, dt);
        push = Vector3Scale(forward, ClampF(spec->power * 0.82f / fmaxf(fabsf(ahead), 1.0f), 0.0f, spec->thrustStatic) * flight->power);
        // Rudders and elevators need air. Without it, the same stick drops water or lets gas out.
        push.y += weight * 0.015f * input.pitch * (1.0f - grip);
        // Above this height the gas needs more room than its cells have, and some escapes.
        push.y -= weight * ClampF((flight->position.y - 2000.0f) / 9000.0f, 0.0f, 0.3f);
        command.pitch = input.pitch * maxPitch * grip - flight->pitch * 0.12f;
        command.yaw = steer * maxTurn * (0.08f + 0.92f * grip);
        command.roll = ClampF(-flight->bank * 0.8f, -maxRoll, maxRoll);
    }
    if (flight->onGround) { command.yaw *= 0.3f; command.pitch = ClampF(-flight->pitch, -maxPitch, maxPitch); }
    flight->rates.x = Damp(flight->rates.x, command.pitch, spec->response, dt);
    flight->rates.y = Damp(flight->rates.y, command.yaw, spec->response, dt);
    flight->rates.z = Damp(flight->rates.z, command.roll, spec->response, dt);

    flight->lift = weight + push.y + drag.y;
    flight->gLoad = Damp(flight->gLoad, flight->lift / weight, 8.0f, dt);
    flight->velocity = Vector3Add(flight->velocity, Vector3Scale(Vector3Add(push, drag), dt / spec->mass));
    flight->elevator = Damp(flight->elevator, input.pitch, 4.0f, dt);
    flight->rudder = Damp(flight->rudder, steer, 4.0f, dt);
    flight->rotorAngle = fmodf(flight->rotorAngle + (5.0f + 60.0f * fabsf(flight->power)) * dt, 2.0f * PI);
}

// --- Contact with the ground -----------------------------------------------

static CrashReason JudgeTouchdown(const Flight *flight, float sink, float slide) {
    const AircraftSpec *spec = flight->spec;
    bool helicopter = CanHover(flight->id);
    if (flight->ground.surface == SURFACE_WATER) {
        // Level, gently and with the wheels up, the belly slides like a boat.
        bool floats = flight->ditching && flight->gear < 0.1f && sink < flight->sinkLimit && fabsf(flight->bank) < 10.0f * DEG2RAD && flight->pitch > -5.0f * DEG2RAD;
        return floats ? CRASH_NONE : CRASH_WATER;
    }
    if (flight->ground.surface == SURFACE_TERRAIN && flight->ground.normal.y < 0.94f) return CRASH_TERRAIN;
    if (sink > flight->sinkLimit * 2.2f) return CRASH_TERRAIN;
    if (fabsf(flight->bank) > (helicopter ? 18.0f : 24.0f) * DEG2RAD) return CRASH_WING_STRIKE;
    if (flight->pitch < -11.0f * DEG2RAD) return CRASH_NOSE_STRIKE;
    if (flight->gear < 0.9f) return CRASH_GEAR_UP;
    if (sink > flight->sinkLimit) return CRASH_HARD_LANDING;
    if (helicopter && slide > 9.0f) return CRASH_SLIDING;
    if (!helicopter && flight->ground.surface == SURFACE_TERRAIN) {
        float tolerated = spec->mass > 5000.0f ? 45.0f : 75.0f;     // Light aircraft can use grass.
        if (slide > tolerated || flight->ground.normal.y < 0.975f) return CRASH_ROUGH_GROUND;
    }
    return CRASH_NONE;
}

static void TouchGround(Flight *flight, PilotInput input, float dt) {
    const AircraftSpec *spec = flight->spec;
    float reach = Lerp(spec->bodyRadius, spec->gearHeight, flight->gear);
    float lowest = flight->ground.height + reach;
    // Ships ride up and down with their decks; a small margin keeps the wheels planted.
    if (flight->position.y > lowest + (flight->onGround ? 0.06f : 0.0f)) {
        flight->onGround = false;
        return;
    }
    Vector3 relative = Vector3Subtract(flight->velocity, flight->ground.velocity);
    float sink = -Vector3DotProduct(relative, flight->ground.normal);
    float slide = sqrtf(relative.x * relative.x + relative.z * relative.z);
    if (!flight->onGround || flight->ground.surface != SURFACE_DECK) {
        CrashReason reason = JudgeTouchdown(flight, sink, slide);
        if (reason != CRASH_NONE) {
            flight->crash = reason;
            return;
        }
    }
    if (!flight->onGround) flight->touchdownSink = fmaxf(sink, 0.0f);
    if (sink < -0.4f && flight->lift > spec->mass * GRAVITY * 0.9f) {
        flight->onGround = false;       // Lifting off.
        return;
    }
    flight->onGround = true;
    flight->position.y = fmaxf(flight->position.y, lowest);
    if (sink > 0.0f) relative = Vector3Add(relative, Vector3Scale(flight->ground.normal, sink));

    // Wheels roll freely ahead and hold sideways. Skids hold in every direction.
    float load = Saturate(1.0f - flight->lift / (spec->mass * GRAVITY));
    Vector3 forward = GetForward(flight), right = GetRight(flight);
    float ahead = Vector3DotProduct(relative, forward), across = Vector3DotProduct(relative, right);
    bool helicopter = CanHover(flight->id);     // An airship rests on one small wheel.
    float rolling = helicopter ? 5.0f : 0.25f;
    flight->brakesOn = input.brake || (flight->assisted && flight->throttle < 0.05f);
    if (!helicopter && flight->brakesOn) rolling = 4.5f * (0.35f + 0.65f * load);
    // Ships catch airplanes with arresting wires.
    if (!helicopter && flight->ground.surface == SURFACE_DECK && flight->throttle < 0.5f) rolling = 34.0f;
    if (flight->ground.surface == SURFACE_WATER) rolling = 3.0f + slide * 0.06f;
    float newAhead = Approach(ahead, 0.0f, rolling * dt);
    float newAcross = Approach(across, 0.0f, (helicopter ? 6.0f : 9.0f) * (0.3f + load) * dt);
    relative = Vector3Add(relative, Vector3Scale(forward, newAhead - ahead));
    relative = Vector3Add(relative, Vector3Scale(right, newAcross - across));
    flight->velocity = Vector3Add(relative, flight->ground.velocity);
}

static CrashReason CheckObstacles(const Flight *flight, const World *world) {
    const AircraftSpec *spec = flight->spec;
    bool airship = spec->engine == ENGINE_AIRSHIP;
    if (flight->heightAboveGround > (airship ? 160.0f : 60.0f) && !world->traffic) return CRASH_NONE;
    Vector3 right = Vector3Scale(GetRight(flight), spec->wingSpan * 0.44f);
    Vector3 nose = Vector3Scale(GetForward(flight), spec->length * 0.42f);
    enum { POINTS = 5 };
    Vector3 points[POINTS] = {
        flight->position, Vector3Add(flight->position, nose),
        Vector3Add(flight->position, right), Vector3Subtract(flight->position, right),
        Vector3Subtract(flight->position, nose),
    };
    // Between the nose and the tail, an airship is as thick as a house is tall.
    float belly = airship ? spec->bodyRadius * 0.45f : 0.0f;
    for (int i = 0; i < (airship ? POINTS : POINTS - 1); i++) {
        float radius = i == 0 ? spec->bodyRadius : 0.4f + belly;
        if (HitsObstacle(world, points[i], radius)) return CRASH_OBSTACLE;
        // Only slopes need this test: level ground is handled by the wheels.
        if (i > 0 && !flight->onGround && GetTerrainHeight(world, points[i].x, points[i].z) > points[i].y - belly + 0.6f) {
            return i == 1 || airship ? CRASH_TERRAIN : CRASH_WING_STRIKE;
        }
    }
    return CRASH_NONE;
}

void StepFlight(Flight *flight, const World *world, PilotInput input, float dt) {
    if (flight->crash != CRASH_NONE) return;
    const AircraftSpec *spec = flight->spec;
    if (input.toggleGear && spec->retractableGear && !flight->onGround) flight->gearDown = !flight->gearDown;
    if (input.toggleFlaps && spec->hasFlaps) flight->flapsDown = !flight->flapsDown;
    flight->gear = Approach(flight->gear, flight->gearDown ? 1.0f : 0.0f, dt / 1.8f);
    flight->flaps = Approach(flight->flaps, flight->flapsDown ? 1.0f : 0.0f, dt / 2.2f);

    if (spec->engine == ENGINE_ROTOR) StepHelicopter(flight, world, input, dt);
    else if (spec->engine == ENGINE_AIRSHIP) StepAirship(flight, world, input, dt);
    else StepAirplane(flight, world, input, dt);

    RotateBody(flight, dt);
    flight->position = Vector3Add(flight->position, Vector3Scale(flight->velocity, dt));
    UpdateGroundReadings(flight, world);
    TouchGround(flight, input, dt);
    if (flight->crash == CRASH_NONE) flight->crash = CheckObstacles(flight, world);
}
