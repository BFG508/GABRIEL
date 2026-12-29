#include "flight.h"

#include <math.h>

#include "physics.h"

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
    *flight = (Flight){ .id = id, .spec = spec, .assisted = assisted, .sinkLimit = assisted ? 7.0f : 4.5f, .gLoad = 1.0f, .rotorSpeed = 1.0f };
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

float GetThinAir(float altitude) { return sqrtf(SEA_LEVEL_DENSITY / GetAir(altitude).density); }

// The wing at the speed of this moment.
typedef struct WingState { float slope, limit, flaps, pressure; } WingState;     // Per radian, radians, 0..1 and pascals.

static WingState GetWing(const Flight *flight, float dynamicPressure) {
    const AircraftSpec *spec = flight->spec;
    float slope = GetMachLift(spec->clSlope, spec->wingSpan * spec->wingSpan / spec->wingArea, flight->mach);
    return (WingState){ slope, spec->clMax / slope, flight->flaps, dynamicPressure };
}

// Lift coefficient with a soft break past the stall angle.
static float LiftCurve(const AircraftSpec *spec, WingState wing, float alpha, float *stall) {
    float effective = alpha + ZERO_LIFT_ANGLE;
    float magnitude = fabsf(effective);
    float sign = effective < 0.0f ? -1.0f : 1.0f;
    float cl = fminf(magnitude * wing.slope, spec->clMax);
    *stall = SmoothStep(wing.limit, wing.limit + 0.14f, magnitude);
    cl *= 1.0f - 0.45f * *stall;
    cl *= fmaxf(cosf(ClampF(alpha, -1.5f, 1.5f)), 0.0f);
    return cl * sign + spec->clFlaps * wing.flaps * (1.0f - *stall);
}

// The angle of attack that lifts this many times the weight, whether the wing can or not.
static float AlphaForLoad(const AircraftSpec *spec, WingState wing, float loadFactor) {
    float cl = loadFactor * spec->mass * GRAVITY / fmaxf(wing.pressure * spec->wingArea, 1.0f);
    return (cl - spec->clFlaps * wing.flaps) / wing.slope - ZERO_LIFT_ANGLE;
}

// The same, without going near the stall.
static float WantedAlpha(const AircraftSpec *spec, WingState wing, float loadFactor) {
    return ClampF(AlphaForLoad(spec, wing, loadFactor), -0.7f * wing.limit, 0.88f * wing.limit - ZERO_LIFT_ANGLE);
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

// The pitch rate that brings the wing to the angle of this load, and then follows the curve of the flight.
static float PullTo(const Flight *flight, WingState wing, float loadFactor, float speed) {
    const AircraftSpec *spec = flight->spec;
    float path = asinf(ClampF(flight->velocity.y / fmaxf(Vector3Length(flight->velocity), 1.0f), -1.0f, 1.0f));
    float follow = (flight->lift / spec->mass - GRAVITY * cosf(path) * cosf(flight->bank)) / speed, most = spec->pitchRate * DEG2RAD * 1.3f;
    return ClampF((WantedAlpha(spec, wing, loadFactor) - flight->angleOfAttack) * 4.0f + follow, -most, most);
}

// The yaw rate of a turn without sliding, and the correction that brings the nose back to the air.
static float TurnClean(const Flight *flight, float speed) {
    return GRAVITY * sinf(flight->bank) * cosf(flight->pitch) / speed + flight->sideslip * 1.5f;
}

// The assisted mode: the stick asks for a bank and a climb angle, and this
// function works out the rates that fly them safely.
static RateCommand FlyAssisted(Flight *flight, PilotInput input, WingState wing, float airspeed) {
    const AircraftSpec *spec = flight->spec;
    float safeSpeed = fmaxf(airspeed, 12.0f);
    float stallSpeed = GetStallSpeed(spec, flight->flaps > 0.5f) * GetThinAir(flight->position.y);
    float path = asinf(ClampF(flight->velocity.y / fmaxf(Vector3Length(flight->velocity), 1.0f), -1.0f, 1.0f));
    float maxRoll = spec->rollRate * DEG2RAD;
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
        // Lean no more than the wing can hold without going down.
        float holds = fminf(airspeed * airspeed / (stallSpeed * stallSpeed), spec->maxG) * 0.88f;
        maxBank = fminf(maxBank, acosf(1.0f / fmaxf(holds, 1.02f)));
        // Keep the wingtips away from the ground.
        maxBank *= 0.12f + 0.88f * SmoothStep(0.15f, 1.6f, flight->heightAboveGround / spec->wingSpan);
        command.roll = ClampF((input.roll * maxBank - flight->bank) * 3.0f, -maxRoll, maxRoll);
        float climb = input.pitch * spec->maxClimb * DEG2RAD * (input.pitch < 0.0f ? 1.5f : 1.0f);
        // Slow flight trades the climb for speed, long before the wing stalls.
        float energy = SmoothStep(1.05f, 1.35f, airspeed / stallSpeed);
        climb = Lerp(fminf(climb, -0.10f), climb, energy);
        // Whoever moves the nose slowly has to ask for it with more patience, or it would swing up and down.
        float haste = ClampF(spec->pitchRate * 0.055f, 0.7f, 1.6f);
        // With the wheels down, short touches of the stick should not make a jet nod.
        if (spec->engine == ENGINE_JET && flight->gear > 0.5f) haste = fminf(haste, 1.2f);
        // Close to the ground the descent softens into a flare.
        if (flight->heightAboveGround < 40.0f && (flight->gear > 0.5f || flight->ditching)) {
            float above = fmaxf(flight->heightAboveGround, 0.0f);
            // A short deck needs a firm arrival instead of a long float.
            float sink = flight->ground.surface == SURFACE_DECK ? 3.4f + above * 0.5f : 1.1f + above * 0.30f;
            float softest = -sink / safeSpeed;
            if (climb < softest) { climb = softest; haste = 1.6f; }
        }
        float turnUp = ClampF((climb - path) * haste, -0.6f, 0.6f);
        turnUp = ClampF(turnUp, -(spec->maxG * 0.5f) * GRAVITY / safeSpeed, (spec->maxG * 0.6f) * GRAVITY / safeSpeed);
        float cosBank = fmaxf(cosf(flight->bank), 0.28f);
        // Nobody floats in a cabin, nor on the way to a runway.
        bool gentle = spec->maxG < 4.0f || (spec->retractableGear && flight->gear > 0.5f);
        loadFactor = ClampF((cosf(path) + safeSpeed * turnUp / GRAVITY) / cosBank, gentle ? 0.2f : Lerp(-1.0f, 0.2f, SmoothStep(0.5f, 1.0f, fabsf(flight->bank))), spec->maxG * 0.85f);
        if (fabsf(flight->bank) > 100.0f * DEG2RAD) loadFactor = 0.3f;
    }
    command.pitch = PullTo(flight, wing, loadFactor, safeSpeed);
    command.yaw = TurnClean(flight, safeSpeed) + input.yaw * spec->yawRate * DEG2RAD * 0.6f;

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
        if (airspeed < 1.4f * cleanStall || (airspeed < 1.9f * cleanStall && slowing)) flight->flapsDown = true;
    }
    return command;
}

// What the pilot of an aircraft with computers has: the stick asks for g and for a
// roll rate, and the computer never goes past the angle of the stall.
static RateCommand FlyByWire(const Flight *flight, PilotInput input, WingState wing, float airspeed) {
    const AircraftSpec *spec = flight->spec;
    float speed = fmaxf(airspeed, 12.0f), level = cosf(flight->pitch) / fmaxf(cosf(flight->bank), 0.8f);
    float loadFactor = level + input.pitch * (input.pitch > 0.0f ? spec->maxG - level : level + spec->maxG * 0.33f);
    return (RateCommand){
        .pitch = PullTo(flight, wing, loadFactor, speed),
        .roll = input.roll * spec->rollRate * DEG2RAD,
        .yaw = TurnClean(flight, speed) + input.yaw * spec->yawRate * DEG2RAD,
    };
}

// The damping is solved for the end of the step, so that no airplane shakes, however light it is.
static float StepRate(float rate, float push, float damping, float dt) { return (rate + push * dt) / (1.0f + damping * dt); }

// Euler's equations for a rigid body, with the moments of the air. A computer or the
// assisted mode asks for rates, and gets what the surfaces can give and no more.
static void TurnInAir(Flight *flight, const World *world, PilotInput input, WingState wing, float airspeed, float slipstream, float stall, float dt) {
    const AircraftSpec *spec = flight->spec;
    const Derivatives *d = spec->derivatives;
    float speed = fmaxf(airspeed, 1.0f), chord = spec->wingArea / spec->wingSpan, alpha = flight->angleOfAttack, beta = flight->sideslip;
    float authority = Saturate(airspeed / spec->cruiseSpeed * 1.7f);
    Vector3 inertia = GetInertia(spec), rates = flight->rates;
    // The propeller blows on the tail, but not on the tips of the wings.
    float moment = wing.pressure * spec->wingArea, tail = (wing.pressure + slipstream) * spec->wingArea;
    float pitchUnit = moment * chord / inertia.x, yawUnit = moment * spec->wingSpan / inertia.y, rollUnit = moment * spec->wingSpan / inertia.z;
    float halfChord = chord / (2.0f * speed), halfSpan = spec->wingSpan / (2.0f * speed);
    Vector3 damping = { -d->pitchDamping * halfChord * pitchUnit, -d->yawDamping * halfSpan * yawUnit, -d->rollDamping * halfSpan * rollUnit * (1.0f - 0.85f * stall) };

    // A stalled wing pushes the nose down, and no two wings stall at the same time.
    Vector3 natural = {
        pitchUnit * (-wing.slope * d->margin * (alpha - flight->trim) - 0.15f * stall),
        yawUnit * (d->weathercock * beta + d->yawFromRoll * rates.z * halfSpan),
        rollUnit * (d->dihedral * beta + d->rollFromYaw * rates.y * halfSpan + 0.04f * stall * Noise2(world->time * 0.8f, 0.5f, 91U)),
    };
    // What a spinning body does by itself when it turns around two axes at once.
    natural.x += (inertia.y - inertia.z) * rates.y * rates.z / inertia.x;
    natural.y += (inertia.z - inertia.x) * rates.z * rates.x / inertia.y;
    natural.z += (inertia.x - inertia.y) * rates.x * rates.y / inertia.z;

    // The ailerons that give the full roll rate at the speed where they reach it.
    float ailerons = -d->rollDamping * spec->rollRate * DEG2RAD * spec->wingSpan / (2.0f * spec->cruiseSpeed * d->slack);
    Vector3 most = { tail * chord / inertia.x * d->elevator, tail * spec->wingSpan / inertia.y * d->rudder, rollUnit * ailerons };
    most = Vector3Add(most, (Vector3){ 0.0001f, 0.0001f, 0.0001f });
    Vector3 surfaces;
    if (flight->assisted || spec->flyByWire) {
        RateCommand command = flight->assisted ? FlyAssisted(flight, input, wing, airspeed) : FlyByWire(flight, input, wing, airspeed);
        float grip = spec->response * (0.25f + 0.75f * authority);
        surfaces.x = ((command.pitch - rates.x) * grip - natural.x + rates.x * damping.x) / most.x;
        surfaces.y = ((command.yaw - rates.y) * grip * 0.8f - natural.y + rates.y * damping.y) / most.y;
        surfaces.z = ((command.roll - rates.z) * grip * 1.3f - natural.z + rates.z * damping.z) / most.z;
        flight->trim = Damp(flight->trim, alpha, 3.0f, dt);
    } else {
        // Full stick reaches the strongest pull that the structure or the wing allows. The arms of the pilot do the rest.
        float limit = input.pitch > 0.0f ? fminf(wing.limit * 1.35f, AlphaForLoad(spec, wing, spec->maxG)) : fmaxf(-0.8f * wing.limit, AlphaForLoad(spec, wing, -0.4f * spec->maxG));
        float asked = (limit - flight->trim) * fabsf(input.pitch);
        if (input.pitch * asked < 0.0f) asked = 0.0f;
        float turn = asked * wing.slope * moment / (spec->mass * speed);        // The pitch rate of that pull, which the tail resists.
        surfaces.x = (asked * wing.slope * d->margin * pitchUnit + turn * damping.x) / most.x;
        surfaces.y = input.yaw;
        // At high speed nobody has the strength to move the ailerons all the way.
        surfaces.z = input.roll * fminf(1.0f, spec->cruiseSpeed * d->slack / speed);
        // The pilot trims a little later than the speed changes.
        flight->trim = Damp(flight->trim, WantedAlpha(spec, wing, 1.0f), 0.5f, dt);
    }
    surfaces = Vector3Clamp(surfaces, (Vector3){ -1.0f, -1.0f, -1.0f }, (Vector3){ 1.0f, 1.0f, 1.0f });
    float adverse = flight->assisted || spec->flyByWire ? 0.0f : -surfaces.z * ailerons * d->adverse * yawUnit;     // Computers cancel it with the rudder.
    flight->rates.x = StepRate(rates.x, natural.x + surfaces.x * most.x, damping.x, dt);
    flight->rates.y = StepRate(rates.y, natural.y + surfaces.y * most.y + adverse, damping.y, dt);
    flight->rates.z = StepRate(rates.z, natural.z + surfaces.z * most.z, damping.z, dt);
    flight->elevator = Damp(flight->elevator, surfaces.x, 12.0f, dt);
    flight->rudder = Damp(flight->rudder, surfaces.y, 12.0f, dt);
    flight->aileron = Damp(flight->aileron, surfaces.z, 12.0f, dt);
}

// On the wheels the stick steers, and the nose only rises when there is enough speed.
static void TurnOnWheels(Flight *flight, PilotInput input, float airspeed, float dt) {
    const AircraftSpec *spec = flight->spec;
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
    flight->trim = flight->angleOfAttack;
    flight->elevator = Damp(flight->elevator, input.pitch, 12.0f, dt);
    flight->rudder = Damp(flight->rudder, steer, 12.0f, dt);
    flight->aileron = Damp(flight->aileron, input.roll, 12.0f, dt);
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
    Air sky = GetAir(flight->position.y);
    float dynamicPressure = 0.5f * sky.density * airspeed * airspeed;
    flight->airspeed = airspeed;
    flight->angleOfAttack = alpha;
    flight->sideslip = beta;
    flight->mach = airspeed / sky.soundSpeed;

    // Engine.
    MoveThrottle(flight, input, 0.0f, 0.45f, dt);
    float wantedPower = flight->engineFailed ? 0.0f : flight->throttle;
    bool piston = spec->engine == ENGINE_PISTON;
    flight->power = Damp(flight->power, wantedPower, piston ? 3.0f : 1.3f, dt);
    float thrust = piston ? GetPropellerThrust(spec, flight->power * GetPistonPower(spec, flight->position.y), sky.density, ahead) : flight->power * GetJetThrust(spec, sky, flight->mach);

    // Wing.
    float stall = 0.0f;
    WingState wing = GetWing(flight, dynamicPressure);
    float cl = LiftCurve(spec, wing, alpha, &stall);
    flight->stall = airspeed > 8.0f && !flight->onGround ? stall : 0.0f;
    // After the touchdown, a jet opens its spoilers so that the weight goes to the wheels.
    bool spoilers = flight->onGround && flight->brakesOn && !piston;
    if (spoilers) cl *= 0.3f;
    float induced = GetInducedDrag(spec, flight->mach, wing.slope) * GetGroundEffect(flight->heightAboveGround + spec->gearHeight, spec->wingSpan);
    float cd = spec->cd0 + induced * cl * cl + GetWaveDrag(spec, flight->mach);
    cd += flight->gear * (spec->retractableGear ? 0.030f : 0.0f) + flight->flaps * 0.045f;
    cd += stall * 0.9f * fabsf(sinf(alpha)) + fabsf(beta) * 0.12f;
    if (spoilers) cd += 0.05f;
    if (piston && flight->engineFailed) cd += 0.010f;       // The air has to turn the propeller.
    // Airbrakes. In assisted mode they also open when the throttle is closed.
    bool coasting = flight->assisted && !flight->engineFailed && flight->throttle < 0.04f;
    if ((input.brake || coasting) && !flight->onGround) cd += input.brake ? 0.07f : 0.03f;

    float force = dynamicPressure * spec->wingArea;
    flight->lift = force * cl;
    Vector3 liftDirection = Vector3Normalize(Vector3CrossProduct(right, airDirection));
    Vector3 total = Vector3Scale(forward, thrust);
    total = Vector3Add(total, Vector3Scale(liftDirection, flight->lift));
    total = Vector3Add(total, Vector3Scale(airDirection, -force * cd));
    total = Vector3Add(total, Vector3Scale(right, force * spec->derivatives->sideForce * beta));
    Vector3 acceleration = Vector3Scale(total, 1.0f / spec->mass);
    flight->gLoad = Damp(flight->gLoad, Vector3DotProduct(acceleration, up) / GRAVITY, 8.0f, dt);
    acceleration.y -= GRAVITY;

    if (flight->onGround) TurnOnWheels(flight, input, airspeed, dt);
    else TurnInAir(flight, world, input, wing, airspeed, GetSlipstream(spec, thrust), stall, dt);

    flight->velocity = Vector3Add(flight->velocity, Vector3Scale(acceleration, dt));
    flight->rotorAngle = fmodf(flight->rotorAngle + (6.0f + 190.0f * flight->power) * dt, 2.0f * PI);
}

// --- Helicopters -----------------------------------------------------------

// The most that the rotor lifts now: until its blades stall, or until the engine cannot turn them.
static float GetMostLift(const Flight *flight, float blades, float density, float climb, float across) {
    if (flight->engineFailed) return blades;
    float available = flight->spec->power * 0.88f * fminf(density / SEA_LEVEL_DENSITY, 1.0f), lift = blades;       // The tail rotor and the gears take the rest.
    for (int i = 0; i < 6; i++) {
        float power = GetRotorPower(flight->spec, lift, density, climb, across);
        if (power <= available) break;
        lift *= powf(available / power, 0.7f);
    }
    return lift;
}

// Without an engine, the rotor lives on what it has stored and on the air that comes up through it.
static void SpinRotor(Flight *flight, float density, float climb, float across, float dt) {
    if (!flight->engineFailed) { flight->rotorSpeed = Approach(flight->rotorSpeed, 1.0f, 0.3f * dt); return; }
    float stored = 0.9f * flight->spec->power;          // Joules at the usual speed: about a second of the engine.
    float power = GetRotorPower(flight->spec, flight->lift, density, climb, across);
    flight->rotorSpeed = ClampF(flight->rotorSpeed - power * dt / (2.0f * stored * fmaxf(flight->rotorSpeed, 0.2f)), 0.2f, 1.1f);
}

static void StepHelicopter(Flight *flight, const World *world, PilotInput input, float dt) {
    const AircraftSpec *spec = flight->spec;
    Vector3 up = GetUp(flight), forward = GetForward(flight), right = GetRight(flight);
    Vector3 air = Vector3Subtract(flight->velocity, GetWind(world, flight->position));
    Air sky = GetAir(flight->position.y);
    float density = sky.density;
    flight->airspeed = Vector3Length(air);
    flight->mach = flight->airspeed / sky.soundSpeed;
    flight->angleOfAttack = 0.0f;
    float weight = spec->mass * GRAVITY;

    // The fuselage is slippery ahead and draggy sideways.
    float dragScale = 0.5f * density * flight->airspeed * spec->cd0;
    Vector3 drag = Vector3Scale(forward, -Vector3DotProduct(air, forward) * dragScale);
    drag = Vector3Add(drag, Vector3Scale(right, -Vector3DotProduct(air, right) * dragScale * 3.0f));
    drag = Vector3Add(drag, Vector3Scale(up, -Vector3DotProduct(air, up) * dragScale * 3.0f));

    float climb = Vector3DotProduct(air, up), across = sqrtf(fmaxf(flight->airspeed * flight->airspeed - climb * climb, 0.0f)), radius = spec->wingSpan * 0.5f;
    float cushion = across < 25.0f ? Lerp(GetRotorCushion(flight->heightAboveGround + spec->gearHeight + radius * 0.35f, radius), 1.0f, across / 25.0f) : 1.0f;
    float blades = spec->thrustStatic * density / SEA_LEVEL_DENSITY * flight->rotorSpeed * flight->rotorSpeed;
    float maxLift = GetMostLift(flight, blades, density, climb, across) * cushion;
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
        // First the height, and then the speed: it leans only as far as the lift that is left allows.
        float rise = ClampF((input.pitch * spec->maxClimb - flight->velocity.y) * 0.5f, 0.0f, 2.5f);
        float carried = weight * (1.04f + rise / GRAVITY) + fmaxf(-Vector3DotProduct(drag, up), 0.0f);
        float lean = acosf(ClampF(carried / fmaxf(maxLift * cosf(flight->bank), 1.0f), 0.0f, 0.998f));
        float wantedPitch = ClampF(-atanf(accelerateAhead / GRAVITY), -lean, lean);
        // Close to the ground it slides a little instead of leaning, because the blades reach far.
        float most = Lerp(14.0f, spec->maxBank, SmoothStep(4.0f, 25.0f, flight->heightAboveGround)) * DEG2RAD;
        float wantedBank = ClampF(atanf(accelerateSide / GRAVITY), -most, most);

        float wantedClimb = input.pitch * spec->maxClimb;
        float softest = -(0.7f + fmaxf(flight->heightAboveGround, 0.0f) * 0.38f);
        wantedClimb = fmaxf(wantedClimb, softest);
        float lift = spec->mass * (GRAVITY + ClampF((wantedClimb - flight->velocity.y) * 2.2f, -6.0f, 6.0f)) - drag.y;
        wantedLift = lift / fmaxf(up.y, 0.5f);
        // Without the engine, the lever goes down before the rotor slows too much. It never goes all the way, because the
        // air that comes up only turns blades that lift. The last meters spend what the rotor has stored.
        float kept = 0.3f + 0.7f * SmoothStep(0.80f, 0.95f, flight->rotorSpeed);
        if (flight->engineFailed && flight->heightAboveGround > 12.0f) wantedLift = fminf(wantedLift, 1.25f * weight * kept);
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
        // The lever sets the angle of the blades. The lift then depends on the air that comes down through them, so it
        // grows as the helicopter leaves its own wake behind, and fades as it climbs.
        float disc = PI * radius * radius, set = flight->throttle * blades;
        float extra = climb + GetRotorInflow(set, density, disc, climb, across) - GetRotorInflow(set, density, disc, 0.0f, 0.0f);
        // Sinking straight down at the speed of its own wake, the rotor stirs the same air again and again.
        float hover = sqrtf(fmaxf(set, 1.0f) / (2.0f * density * disc)), sink = -climb / hover;
        float wash = SmoothStep(0.5f, 0.9f, sink) * (1.0f - SmoothStep(1.4f, 1.8f, sink)) * (1.0f - SmoothStep(0.5f, 1.0f, across / hover));
        wantedLift = (set - 10.2f * blades / ROTOR_TIP_SPEED * extra) * cushion * (1.0f - 0.25f * wash);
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
    SpinRotor(flight, density, climb, across, dt);
    // The disc leans and the blades flap until the body turns as fast as they ask, so the air answers with a rate and a delay.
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
    flight->rotorAngle = fmodf(flight->rotorAngle + 30.0f * flight->rotorSpeed * dt, 2.0f * PI);
}

// --- Airships --------------------------------------------------------------

// The air that a hull has to push away when it speeds up, as a part of the air
// that it takes the place of: along it and across it. Lamb's numbers for an
// ellipsoid six times as long as wide.
#define ADDED_ALONG 0.045f
#define ADDED_ACROSS 0.918f
#define HYDROGEN 0.0695f            // Its density, over that of the air at the same heat and pressure.

// The gas holds the weight, so the engines only push. Everything takes its time.
static void StepAirship(Flight *flight, const World *world, PilotInput input, float dt) {
    const AircraftSpec *spec = flight->spec;
    Vector3 up = GetUp(flight), forward = GetForward(flight), right = GetRight(flight);
    Vector3 air = Vector3Subtract(flight->velocity, GetWind(world, flight->position));
    Air sky = GetAir(flight->position.y);
    float density = sky.density, weight = spec->mass * GRAVITY;
    Vector3 body = { Vector3DotProduct(air, right), Vector3DotProduct(air, up), Vector3DotProduct(air, forward) };     // Right, up and ahead.
    float ahead = body.z;
    flight->airspeed = Vector3Length(air);
    flight->mach = flight->airspeed / sky.soundSpeed;
    flight->angleOfAttack = flight->airspeed > 2.0f ? atan2f(-body.y, fmaxf(ahead, 0.1f)) : 0.0f;

    // Slim from the front. Across, the hull with its fins lifts like a poor wing, and a slow
    // drift meets a wall of cloth. Airships measure their surface as the volume to the 2/3.
    float front = PI * spec->wingSpan * spec->wingSpan * 0.25f, surface = powf(spec->gasVolume, 2.0f / 3.0f);
    float along = -0.5f * density * ahead * fabsf(ahead) * front * spec->cd0;
    float side = -0.5f * density * body.x * (surface * fabsf(ahead) + 0.6f * spec->wingArea * fabsf(body.x));
    float lift = -0.5f * density * body.y * (surface * fabsf(ahead) + 0.6f * spec->wingArea * fabsf(body.y));

    float maxTurn = spec->yawRate * DEG2RAD, maxPitch = spec->pitchRate * DEG2RAD, maxRoll = spec->rollRate * DEG2RAD;
    float grip = Saturate(fabsf(ahead) / 15.0f), steer = ClampF(input.roll + input.yaw, -1.0f, 1.0f);
    float most = GetPropellerThrust(spec, spec->power, density, fabsf(ahead)), thrust, ballast;
    RateCommand command = { 0 };
    // The radius of the turn does not depend on the speed, as NACA measured on the Los Angeles in its
    // report 333. Without speed, only the engines of one side against those of the other turn it.
    command.yaw = steer * maxTurn * fmaxf(fabsf(ahead) / spec->maxSpeed, 0.15f);
    command.roll = ClampF(atanf(ahead * flight->rates.y / GRAVITY) * 0.5f - flight->bank, -maxRoll, maxRoll);     // The weight hangs below.
    if (flight->assisted) {
        MoveThrottle(flight, input, -0.25f, 0.55f, dt);
        if (input.brake) flight->throttle = Approach(flight->throttle, 0.0f, 1.6f * dt);
        if (input.throttleChange == 0.0f && fabsf(flight->throttle) < 0.03f) flight->throttle = 0.0f;
        // The crew works the engines, the elevators, the water and the gas to give what the stick asks.
        float speedAhead = Vector3DotProduct(flight->velocity, Vector3Normalize((Vector3){ forward.x, 0.0f, forward.z }));
        thrust = ClampF((flight->throttle * spec->maxSpeed - speedAhead) * 0.6f * spec->mass - along, -0.6f * most, most);
        float climb = fmaxf(input.pitch * spec->maxClimb, -(0.5f + fmaxf(flight->heightAboveGround, 0.0f) * 0.12f));
        if (flight->onGround && input.pitch <= 0.05f) climb = 0.0f;
        ballast = ClampF((climb - flight->velocity.y) * 0.6f, -1.0f, 1.0f);
        float wantedPitch = flight->onGround ? 0.0f : ClampF((climb + (climb - flight->velocity.y) * 0.8f) / fmaxf(ahead, 12.0f), -0.24f, 0.24f) * grip;
        command.pitch = ClampF((wantedPitch - flight->pitch) * 0.9f, -maxPitch, maxPitch);
        flight->power = Damp(flight->power, fabsf(thrust) / most, 2.0f, dt);
        if (flight->engineFailed) thrust = 0.0f;
    } else {
        MoveThrottle(flight, input, 0.0f, 0.40f, dt);
        // The brake runs the propellers backward.
        float wanted = input.brake ? -0.6f : flight->engineFailed ? 0.0f : flight->throttle;
        flight->power = Damp(flight->power, wanted, 0.9f, dt);
        thrust = most * flight->power;
        // Rudders and elevators need air. Without it, the same stick drops water or lets gas out.
        ballast = input.pitch * (1.0f - grip);
        command.pitch = input.pitch * maxPitch * grip - flight->pitch * 0.12f;
    }
    if (flight->onGround) { command.yaw *= 0.3f; command.pitch = ClampF(-flight->pitch, -maxPitch, maxPitch); }
    // It answers after it has moved about two thirds of its own length.
    float answer = fmaxf(1.5f * fabsf(ahead) / spec->length, 0.12f);
    flight->rates.x = Damp(flight->rates.x, command.pitch, fmaxf(answer, spec->response), dt);
    flight->rates.y = Damp(flight->rates.y, command.yaw, answer, dt);
    flight->rates.z = Damp(flight->rates.z, command.roll, spec->response, dt);

    // Archimedes. Below the height where its cells are full, the gas grows as the air thins and lifts the
    // same: just the weight, because the crew trims it. Above it, some gas has to escape.
    float full = density * (1.0f - HYDROGEN) * spec->gasVolume * GRAVITY, buoyancy = fminf(full, weight) + ballast * 0.015f * weight;
    // Kirchhoff's equations: the hull is heavier across than along, because of the air that it moves.
    float displaced = density * spec->gasVolume;
    Vector3 inertia = { spec->mass + ADDED_ACROSS * displaced, spec->mass + ADDED_ACROSS * displaced, spec->mass + ADDED_ALONG * displaced };
    Vector3 force = { side + right.y * (buoyancy - weight), lift + up.y * (buoyancy - weight), thrust + along + forward.y * (buoyancy - weight) };
    Vector3 momentum = Vector3Multiply(inertia, body), spin = { flight->rates.x, -flight->rates.y, -flight->rates.z };
    // The same axes as the attitude, which looks along -Z.
    Vector3 turned = Vector3CrossProduct(spin, (Vector3){ momentum.x, momentum.y, -momentum.z }), carried = Vector3CrossProduct(spin, (Vector3){ body.x, body.y, -body.z });
    Vector3 change = { (force.x - turned.x) / inertia.x + carried.x, (force.y - turned.y) / inertia.y + carried.y, (force.z + turned.z) / inertia.z - carried.z };
    Vector3 acceleration = Vector3Add(Vector3Add(Vector3Scale(right, change.x), Vector3Scale(up, change.y)), Vector3Scale(forward, change.z));

    flight->lift = buoyancy + lift;
    flight->gLoad = Damp(flight->gLoad, 1.0f + acceleration.y / GRAVITY, 8.0f, dt);
    flight->velocity = Vector3Add(flight->velocity, Vector3Scale(acceleration, dt));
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

    // Wheels roll freely ahead and hold sideways. Skids hold in every direction. Friction goes with the weight on them.
    float load = Saturate(1.0f - flight->lift / (spec->mass * GRAVITY));
    Vector3 forward = GetForward(flight), right = GetRight(flight);
    float ahead = Vector3DotProduct(relative, forward), across = Vector3DotProduct(relative, right);
    bool helicopter = CanHover(flight->id);     // An airship rests on one small wheel.
    float rolling = helicopter ? 5.0f : 0.025f * GRAVITY * load;
    flight->brakesOn = input.brake || (flight->assisted && flight->throttle < 0.05f);
    if (!helicopter && flight->brakesOn) rolling = 0.45f * GRAVITY * load;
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
