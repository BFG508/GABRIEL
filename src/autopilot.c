#include "autopilot.h"

#include <math.h>

// Ways to fly the same course. How hard it turns, and how much it lines up with
// each ring before it arrives, first between hills and then in open air. On an
// arc, `haste` is how much of that turn it asks for. `pace` is the part of the
// usual speed: an aircraft too fast or too heavy for a course needs less of it.
typedef struct Style { float lowGrip, lowLead, grip, lead, haste, pace, ease; } Style;
static const Style styles[AUTOPILOT_STYLES] = {
    { 0.50f, 0.12f, 0.72f, 0.26f, 1.00f, 1.00f, 0.50f }, { 0.50f, 0.20f, 0.72f, 0.35f, 1.15f, 1.00f, 1.00f }, { 0.60f, 0.24f, 0.72f, 0.20f, 1.30f, 1.00f, 1.50f },
    { 0.45f, 0.16f, 0.62f, 0.30f, 1.00f, 1.00f, 0.70f }, { 0.40f, 0.12f, 0.50f, 0.20f, 1.20f, 1.00f, 1.00f }, { 0.55f, 0.08f, 0.40f, 0.35f, 1.10f, 1.00f, 0.50f },
    { 0.45f, 0.20f, 0.50f, 0.30f, 1.10f, 0.80f, 0.50f }, { 0.40f, 0.25f, 0.45f, 0.35f, 1.20f, 0.65f, 0.50f }, { 0.35f, 0.12f, 0.35f, 0.25f, 1.00f, 0.65f, 0.50f },
    { 0.35f, 0.25f, 0.35f, 0.40f, 1.30f, 0.50f, 0.50f }, { 0.30f, 0.15f, 0.30f, 0.20f, 1.10f, 0.50f, 0.50f }, { 0.25f, 0.20f, 0.25f, 0.30f, 1.20f, 0.35f, 0.50f },
};

static const Style *GetStyle(const Autopilot *pilot) { return &styles[pilot->style >= 0 && pilot->style < AUTOPILOT_STYLES ? pilot->style : 0]; }

static float SteerTo(const Flight *flight, float dx, float dz) {
    float track = atan2f(flight->velocity.x, -flight->velocity.z);
    if (GetGroundSpeed(flight) < 4.0f) track = flight->heading;
    return WrapAngle(atan2f(dx, -dz) - track);
}

float GetClimbStick(const Flight *flight, float path) {
    float limit = flight->spec->maxClimb * DEG2RAD;
    return ClampF(path / (path < 0.0f ? limit * 1.5f : limit), -1.0f, 1.0f);
}

// How hard to bank for each radian of error. A fast or lazy aircraft needs more to turn just as soon.
static float GetRollGain(const Flight *flight) {
    return fmaxf(2.4f, flight->airspeed * 0.18f / (GRAVITY * flight->spec->maxBank * DEG2RAD));
}

// The climb that clears a place which the aircraft reaches after flying `distance`.
static float ClearPlace(const World *world, const Flight *flight, float x, float z, float distance, float wanted, float margin) {
    // The bottom of the sea lies lower than the water, which also ends the flight.
    float ground = fmaxf(GetTerrainHeight(world, x, z) + margin, world->waterLevel + fminf(margin, 20.0f));
    float needed = ground - flight->position.y;
    return needed > 0.0f ? fmaxf(wanted, atan2f(needed, distance + 1.0f)) : wanted;
}

static float ClearTerrain(const World *world, const Flight *flight, float wanted, float margin, float step) {
    float speed = GetGroundSpeed(flight);
    // Straight on, and also along the turn: a fast and heavy aircraft would see a hill beside it too late.
    float turn = GRAVITY * tanf(ClampF(flight->bank, -1.2f, 1.2f)) / fmaxf(speed, 20.0f);
    float course = atan2f(flight->velocity.x, -flight->velocity.z), x = flight->position.x, z = flight->position.z;
    bool wide = flight->spec->mass > 50000.0f;
    if (wide && step > 1.0f) step *= 1.7f;
    for (int i = 1; i <= 6; i++) {
        float t = (float)i * step;
        wanted = ClearPlace(world, flight, flight->position.x + flight->velocity.x * t, flight->position.z + flight->velocity.z * t, speed * t, wanted, margin);
        if (!wide) continue;
        x += sinf(course + turn * (t - step * 0.5f)) * speed * step;
        z -= cosf(course + turn * (t - step * 0.5f)) * speed * step;
        wanted = ClearPlace(world, flight, x, z, speed * t, wanted, margin);
    }
    return wanted;
}

static void HoldSpeed(PilotInput *input, const Flight *flight, float speed) {
    float wanted = ClampF((speed - flight->airspeed) * 0.10f + 0.35f, 0.0f, 1.0f);
    input->throttleChange = ClampF((wanted - flight->throttle) * 6.0f, -1.0f, 1.0f);
}

static PilotInput FlyTo(const Flight *flight, const World *world, Vector3 target, float margin, float step) {
    PilotInput input = { .throttleSet = -1.0f };
    float dx = target.x - flight->position.x, dz = target.z - flight->position.z;
    float distance = sqrtf(dx * dx + dz * dz);
    input.roll = ClampF(SteerTo(flight, dx, dz) * GetRollGain(flight), -1.0f, 1.0f);
    float path = atan2f(target.y - flight->position.y, fmaxf(distance, 60.0f));
    if (margin > 0.0f) path = ClearTerrain(world, flight, path, margin, step);
    input.pitch = GetClimbStick(flight, path);
    // A steep turn loses height even with the stick back. Close to the ground, open the turn.
    if (path > 0.0f && flight->velocity.y < -3.0f && flight->heightAboveGround < 75.0f) input.roll *= 0.5f;
    return input;
}

// A stretch of open water works like a runway.
static WorldObject GetLandingPlace(const Mission *mission, const World *world, const Flight *flight) {
    const Task *task = &mission->level->tasks[mission->current];
    if (task->type != TASK_DITCH) return world->objects[mission->targetObjects[mission->current]];
    Vector3 middle = mission->targets[mission->current];
    middle.y = world->waterLevel + flight->spec->bodyRadius - flight->spec->gearHeight;
    return (WorldObject){ .type = OBJECT_RUNWAY, .position = middle, .heading = task->yaw * DEG2RAD, .length = 1600.0f };
}

static PilotInput LandAirplane(Autopilot *pilot, const Mission *mission, const World *world, const Flight *flight) {
    const WorldObject spot = GetLandingPlace(mission, world, flight), *place = &spot;
    bool ship = place->type == OBJECT_CARRIER;
    float yaw = place->heading;
    Vector3 axis = { -sinf(yaw), 0.0f, -cosf(yaw) };
    Vector3 offset = Vector3Subtract(flight->position, place->position);
    if (!ship && pilot->phase == 0) {
        // Choose the end that is closer, and remember it as phase 1 or 2.
        pilot->phase = Vector3DotProduct(offset, axis) > 0.0f ? 2 : 1;
    }
    if (ship && pilot->phase == 0) pilot->phase = 1;
    bool reversed = pilot->phase == 2 || pilot->phase == 4;
    bool final = pilot->phase >= 3;
    if (reversed) axis = Vector3Negate(axis);
    float stall = GetStallSpeed(flight->spec, true);
    float slope = 3.6f * DEG2RAD;
    // On a short strip every meter counts, so the wheels go down close to its start.
    float inset = ship ? -95.0f : -(place->length * 0.5f - fminf(place->length * 0.14f, 170.0f));
    // The careful ones aim before the strip, because the aircraft floats a little before it touches.
    if (!ship && place->length < 400.0f) inset -= 80.0f * (1.0f - GetStyle(pilot)->pace);
    Vector3 touchdown = Vector3Add(place->position, Vector3Scale(axis, inset));
    touchdown.y = place->position.y + GetDeckHeight(place->type) + flight->spec->gearHeight;
    Vector3 relative = Vector3Subtract(flight->position, touchdown);
    float before = -Vector3DotProduct(relative, axis);
    Vector3 side = { -axis.z, 0.0f, axis.x };
    float across = Vector3DotProduct(relative, side);
    PilotInput input;

    if (flight->onGround) {
        input = (PilotInput){ .throttleSet = -1.0f, .throttleChange = -1.0f, .brake = true };
        float error = WrapAngle(atan2f(axis.x, -axis.z) - flight->heading) - across * 0.01f;
        input.roll = ClampF(error * 1.5f, -0.6f, 0.6f);
        return input;
    }
    bool shortStrip = !ship && place->length < 400.0f;
    float target = stall * (ship ? 1.28f : shortStrip ? 1.20f : 1.36f);
    // As fast as the airbrakes allow: the speed that can still be lost before the runway.
    float quickest = sqrtf(target * target + 2.0f * 1.7f * fmaxf(before - target * 9.0f, 0.0f));
    quickest = fminf(quickest, flight->spec->maxSpeed * 0.94f);
    float approach = fmaxf(stall * 34.0f, 2000.0f);
    if (flight->spec->mass > 50000.0f) approach = 3500.0f;     // They need a long time to line up.
    if (flight->engineFailed) approach = 1500.0f;
    if (!final) {
        Vector3 gate = Vector3Subtract(touchdown, Vector3Scale(axis, approach));
        gate.y = touchdown.y + tanf(slope) * approach;
        bool lined = before > 700.0f && fabsf(across) < before * 0.22f;
        if (lined || Vector3Distance((Vector3){ gate.x, 0.0f, gate.z }, (Vector3){ flight->position.x, 0.0f, flight->position.z }) < 420.0f) {
            pilot->phase += 2;
        }
        input = FlyTo(flight, world, gate, 90.0f, 1.5f);
        if (flight->heightAboveGround < 45.0f) input.roll = ClampF(input.roll, -0.4f, 0.4f);        // There may be trees beside the runway.
        // Fast on the way, and slow enough to turn at the gate.
        float gateSpeed = fmaxf(stall * 1.9f, flight->spec->cruiseSpeed * 0.7f), away = Vector3Distance(gate, flight->position);
        float allowed = fminf(sqrtf(gateSpeed * gateSpeed + 2.0f * 1.7f * fmaxf(away - 700.0f, 0.0f)), fmaxf(flight->spec->maxSpeed * 0.94f * GetStyle(pilot)->pace, gateSpeed));
        if (fabsf(SteerTo(flight, gate.x - flight->position.x, gate.z - flight->position.z)) > 0.5f) allowed = gateSpeed;
        HoldSpeed(&input, flight, allowed);
        input.brake = flight->airspeed > allowed * 1.10f;
        return input;
    }
    // Final approach: follow the center line down the glide slope.
    float speed = fmaxf(flight->airspeed, 10.0f);
    float ahead = ClampF(before * 0.5f, 220.0f, speed * 9.0f);
    Vector3 lead = Vector3Scale(place->velocity, ahead / speed);
    Vector3 aim = Vector3Add(Vector3Subtract(touchdown, Vector3Scale(axis, before - ahead)), lead);
    input = (PilotInput){ .throttleSet = -1.0f };
    input.roll = ClampF(SteerTo(flight, aim.x - flight->position.x, aim.z - flight->position.z) * fmaxf(GetRollGain(flight), 3.0f), -1.0f, 1.0f);
    float wantedHeight = fmaxf(before, -200.0f) * tanf(slope);
    float closing = speed - Vector3DotProduct(place->velocity, axis);       // A ship sails away meanwhile.
    float path = -slope * closing / speed + ClampF((wantedHeight - relative.y) / (speed * 1.8f), -0.14f, 0.12f);
    if (flight->engineFailed) path = atan2f(-relative.y, fmaxf(before, 80.0f));
    // Not down among the trees while the turn toward the runway is still going on.
    else if (!ship && Vector3DotProduct(flight->velocity, axis) < 0.3f * speed) path = fmaxf(path, 0.0f);
    // A deck is too short to flatten the end of the slope: from there, straight to the wires.
    if (ship && before < 350.0f && relative.y > 0.0f) path = fminf(path, -fmaxf(atan2f(relative.y, fmaxf(before, 60.0f)), 0.06f) * closing / speed);
    input.pitch = GetClimbStick(flight, path);
    if (flight->engineFailed && before < 2500.0f && relative.y > before * 0.16f) input.brake = true;
    HoldSpeed(&input, flight, quickest);
    if (relative.y < 6.0f && before < 60.0f) input.throttleChange = -1.0f;
    if (flight->airspeed > quickest * 1.08f && (!flight->engineFailed || relative.y > before * 0.05f)) input.brake = true;
    // Missed it: go around.
    if (before < (ship ? -230.0f : -place->length * 0.75f)) pilot->phase = 0;
    return input;
}

// Behind another airplane: point ahead of the place to keep, and trade the
// distance that is left for speed.
static PilotInput FlyBehind(const Mission *mission, const World *world, const Flight *flight) {
    const WorldObject *leader = &world->objects[mission->targetObjects[mission->current]];
    Vector3 place = mission->targets[mission->current], offset = Vector3Subtract(place, flight->position);
    float pace = Vector3Length(leader->velocity), distance = Vector3Length(offset);
    // From far away, fly to where it will be.
    float later = distance > 900.0f ? fminf(distance / fmaxf(flight->airspeed, 30.0f), 40.0f) * 0.8f : 0.0f;
    float turn = leader->motion == MOTION_CIRCLE ? leader->speed / leader->circleRadius : 0.0f;
    float heading = leader->heading + turn * later * 0.5f;
    Vector3 course = { -sinf(heading), 0.0f, -cosf(heading) };
    Vector3 aim = Vector3Add(place, Vector3Scale(course, pace * later));
    float ahead = Vector3DotProduct((Vector3){ offset.x, 0.0f, offset.z }, (Vector3){ -sinf(leader->heading), 0.0f, -cosf(leader->heading) });
    if (later <= 0.0f) {
        float lead = pace * 3.0f;
        heading = leader->heading + turn * 1.5f;
        aim = Vector3Add(place, (Vector3){ -sinf(heading) * lead, 0.0f, -cosf(heading) * lead });
    }
    PilotInput input = { .throttleSet = -1.0f };
    input.roll = ClampF(SteerTo(flight, aim.x - flight->position.x, aim.z - flight->position.z) * 2.4f, -1.0f, 1.0f);
    input.pitch = GetClimbStick(flight, ClampF(atan2f(offset.y, fmaxf(flight->airspeed * 4.0f, distance)), -0.3f, 0.3f));
    float speed = later > 0.0f ? flight->spec->maxSpeed * 0.8f : pace + ClampF(ahead * 0.09f, -20.0f, 45.0f);
    speed = fminf(speed, pace + 90.0f);
    HoldSpeed(&input, flight, speed);
    input.brake = flight->airspeed > speed + 12.0f;
    return input;
}

// So long and so heavy that it must know where to stop a minute before.
static PilotInput FlyAirship(Autopilot *pilot, const Mission *mission, const World *world, const Flight *flight) {
    const Task *task = &mission->level->tasks[mission->current];
    const AircraftSpec *spec = flight->spec;
    Vector3 target = mission->targets[mission->current];
    PilotInput input = { .throttleSet = -1.0f };
    bool mooring = task->type == TASK_MOOR, landing = task->type == TASK_LAND, precise = mooring || landing;
    float dx = target.x - flight->position.x, dz = target.z - flight->position.z, distance = sqrtf(dx * dx + dz * dz);
    float left = mooring ? distance - spec->length * 0.5f : distance;       // For the nose, or for the middle.
    if (landing && flight->onGround) return (PilotInput){ .throttleSet = -1.0f, .brake = true, .pitch = -0.2f };
    if (task->type == TASK_RING && pilot->style > 0) {
        Vector3 normal = GetRingNormal(task);
        if (normal.x * dx + normal.z * dz < 0.0f) normal = Vector3Negate(normal);
        dx -= normal.x * distance * GetStyle(pilot)->lead;
        dz -= normal.z * distance * GetStyle(pilot)->lead;
    }
    // With the wind from the side it flies a little across, so what counts is where it goes and not where it looks.
    float error = GetGroundSpeed(flight) > 8.0f ? SteerTo(flight, dx, dz) : WrapAngle(atan2f(dx, -dz) - flight->heading);
    bool there = precise && left < 6.0f;
    if (!there) input.roll = ClampF((error - flight->rates.y * 6.0f) * 4.0f, -1.0f, 1.0f);
    // It draws the same circle at any speed. What lies inside has to wait until there is room to come back.
    float circle = spec->maxSpeed / (spec->yawRate * DEG2RAD), aside = fabsf(error);
    if (pilot->phase == 0 && aside > 0.5f && distance < 2.05f * circle * sinf(fminf(aside, PI * 0.5f)) && distance > spec->length * 0.5f) pilot->phase = 1;
    if (pilot->phase == 1 && distance > 2.6f * circle) pilot->phase = 0;
    if (pilot->phase == 1) input.roll = 0.0f;
    float speed = spec->maxSpeed * 0.97f * GetStyle(pilot)->pace;
    if (!precise && mission->current + 1 < mission->taskCount && mission->level->tasks[mission->current + 1].type == TASK_MOOR) {
        // From full speed it needs more than three kilometers to stop, so it slows down before the last gate.
        Vector3 here = mission->targets[mission->current], mast = mission->targets[mission->current + 1];
        speed = fminf(speed, sqrtf(2.0f * 0.20f * (distance + fmaxf(hypotf(mast.x - here.x, mast.z - here.z) - spec->length * 0.5f, 0.0f))));
    }
    if (precise) {
        speed = fminf(speed, sqrtf(2.0f * 0.16f * fmaxf(left - 4.0f, 0.0f)));
        // Too high or too low, it waits before the mast instead of sliding over it.
        float off = fabsf(target.y - flight->position.y);
        if (mooring && off > 6.0f) speed = fminf(speed, fmaxf(left - 12.0f, 0.0f) / off);
    }
    if (there) speed = ClampF((left - 2.0f) * 0.12f, -1.5f, 1.0f);
    input.throttleChange = ClampF((speed / spec->maxSpeed - flight->throttle) * 10.0f, -1.0f, 1.0f);
    float height = target.y;
    if (landing) height = left > 60.0f ? target.y + 70.0f : target.y;
    // Rise early for the hills on the way.
    float climb = (height - flight->position.y) * 0.16f;
    for (int i = 0; i <= 6 && !(precise && left < 200.0f); i++) {
        float t = (float)i * 6.0f, x = flight->position.x + flight->velocity.x * t, z = flight->position.z + flight->velocity.z * t;
        float needed = fmaxf(GetTerrainHeight(world, x, z), world->waterLevel) + spec->gearHeight + (mooring ? ClampF(15.0f + (left - 200.0f) * 0.04f, 15.0f, 45.0f) : 45.0f) - flight->position.y;
        climb = fmaxf(climb, needed / fmaxf(t, 4.0f));
    }
    input.pitch = ClampF(climb / spec->maxClimb, -1.0f, 1.0f);
    if (flight->onGround) input.pitch = fmaxf(input.pitch, 0.6f);
    return input;
}

static PilotInput FlyHelicopter(const Autopilot *pilot, const Mission *mission, const World *world, const Flight *flight) {
    const Task *task = &mission->level->tasks[mission->current];
    Vector3 target = mission->targets[mission->current];
    PilotInput input = { .throttleSet = -1.0f };
    bool precise = task->type == TASK_LAND || task->type == TASK_HOVER;
    Vector3 carrier = { 0 };
    if (mission->targetObjects[mission->current] >= 0) carrier = world->objects[mission->targetObjects[mission->current]].velocity;
    float dx = target.x - flight->position.x, dz = target.z - flight->position.z;
    float distance = sqrtf(dx * dx + dz * dz);
    if (task->type == TASK_LAND && flight->onGround && distance < 12.0f) {
        input.brake = true;
        input.pitch = -0.2f;
        return input;
    }
    float reach = precise ? sqrtf(2.0f * 3.0f * distance) * 0.85f : flight->spec->maxSpeed * 0.95f * GetStyle(pilot)->pace;
    if (task->type == TASK_RING && pilot->style > 0) {
        // Come in square to the ring, like an airplane.
        Vector3 normal = GetRingNormal(task);
        if (normal.x * dx + normal.z * dz < 0.0f) normal = Vector3Negate(normal);
        dx -= normal.x * distance * GetStyle(pilot)->lead;
        dz -= normal.z * distance * GetStyle(pilot)->lead;
    }
    float rise = target.y - flight->position.y;
    if (rise > 5.0f) reach = fminf(reach, distance * flight->spec->maxClimb * 0.8f / rise);
    float gain = distance > 0.1f ? fminf(reach, distance * 0.25f) / distance : 0.0f;
    if (!precise) gain = reach / fmaxf(distance, 1.0f);
    Vector3 wanted = { dx * gain + carrier.x, 0.0f, dz * gain + carrier.z };
    Vector3 deck = Vector3Scale(flight->ground.velocity, 1.0f - SmoothStep(25.0f, 60.0f, flight->heightAboveGround));
    wanted = Vector3Subtract(wanted, deck);
    float speed = Vector3Length(wanted);
    float error = WrapAngle(atan2f(wanted.x, -wanted.z) - flight->heading);
    float limited = speed * fmaxf(cosf(error), -0.2f);
    // High above the pad, going down as fast as possible matters more than facing it.
    bool dropping = rise < -30.0f && distance < 15.0f;
    if (speed > 0.8f && !dropping) input.roll = ClampF(error * 1.4f, -1.0f, 1.0f);
    float height = task->type == TASK_DROP ? target.y - task->height * 0.45f : target.y;
    if (task->type == TASK_LAND) height = target.y + flight->spec->gearHeight + (distance > 8.0f ? fminf(8.0f + distance * 0.12f, 60.0f) : -4.0f);
    float climb = (height - flight->position.y) * 0.45f;
    if (distance > 90.0f || task->type != TASK_LAND) {
        for (int i = 0; i <= 6; i++) {
            float t = (float)i * 1.2f;
            if (precise) t = fminf(t, distance / fmaxf(GetGroundSpeed(flight), 1.0f));      // The mountain behind the climber does not matter.
            float ground = fmaxf(GetTerrainHeight(world, flight->position.x + flight->velocity.x * t, flight->position.z + flight->velocity.z * t), world->waterLevel);
            float needed = ground + (task->type == TASK_DROP ? 24.0f : precise ? ClampF(9.0f + (distance - 40.0f) * 0.15f, 9.0f, 30.0f) : 34.0f) - flight->position.y;
            climb = fmaxf(climb, needed / fmaxf(t, 1.0f));
        }
    }
    input.pitch = ClampF(climb / flight->spec->maxClimb, -1.0f, 1.0f);
    // At full speed the engine has no power left to climb with, so a hill ahead costs some of the speed.
    float throttle = ClampF(limited / flight->spec->maxSpeed, -0.25f, 1.0f) * (1.0f - 0.5f * SmoothStep(0.5f, 1.0f, input.pitch));
    input.throttleChange = ClampF((throttle - flight->throttle) * 12.0f, -1.0f, 1.0f);
    // Over the pad, just hold the stick down. The assisted mode softens the last meters.
    if (task->type == TASK_LAND && distance < 8.0f && flight->heightAboveGround < 3.0f) input.pitch = -1.0f;
    if (flight->onGround && input.pitch < 0.3f) input.pitch = 0.6f;
    return input;
}

PilotInput FlyAutopilot(Autopilot *pilot, const Mission *mission, const World *world, const Flight *flight) {
    if (mission->current >= mission->taskCount) return (PilotInput){ .throttleSet = -1.0f, .pitch = 0.01f };
    if (pilot->task != mission->current) *pilot = (Autopilot){ .task = mission->current, .style = pilot->style };
    if (flight->spec->engine == ENGINE_AIRSHIP) return FlyAirship(pilot, mission, world, flight);
    if (CanHover(flight->id)) return FlyHelicopter(pilot, mission, world, flight);
    const Task *task = &mission->level->tasks[mission->current];
    const AircraftSpec *spec = flight->spec;

    bool landing = task->type == TASK_LAND || task->type == TASK_TOUCH || task->type == TASK_DITCH;
    if (flight->onGround && !landing) {
        bool fast = flight->airspeed > GetStallSpeed(spec, spec->hasFlaps) * 1.12f;
        return (PilotInput){ .throttleSet = -1.0f, .throttleChange = 1.0f, .pitch = fast ? 0.7f : 0.0f };
    }
    if (landing) {
        // Leave the last airstrip before looking for the next one.
        int place = mission->targetObjects[mission->current];
        if (flight->onGround && task->type != TASK_DITCH && flight->ground.object != place) {
            bool fast = flight->airspeed > GetStallSpeed(spec, spec->hasFlaps) * 1.12f;
            return (PilotInput){ .throttleSet = -1.0f, .throttleChange = 1.0f, .pitch = fast ? 0.7f : 0.0f };
        }
        return LandAirplane(pilot, mission, world, flight);
    }
    // A loop goes from the ring that lies flat to the second one after it, which is back at the bottom.
    int sinceFlat = 3;
    for (int i = 0; i < 3 && i <= mission->current; i++) if (mission->level->tasks[mission->current - i].pitch > 85.0f) { sinceFlat = i; break; }
    if (mission->level->aerobatic && sinceFlat < 3) {
        if (sinceFlat < 2 || flight->pitch < -0.15f || GetUp(flight).y < 0.0f) {
            return (PilotInput){ .throttleSet = -1.0f, .throttleChange = 1.0f, .pitch = 1.0f };
        }
    }
    if (task->type == TASK_FOLLOW) return FlyBehind(mission, world, flight);
    const Style *style = GetStyle(pilot);
    bool low = mission->level->ceiling > 0.0f || mission->level->map == MAP_CANYON;
    bool fast = mission->level->kind == KIND_SPEED || mission->level->kind == KIND_ALTITUDE, open = fast && !low;
    Vector3 target = mission->targets[mission->current];
    float thin = GetThinAir(flight->position.y);
    if (!HasTarget(task)) {
        // Straight on, unless the course leaves the map behind.
        float away = sqrtf(flight->position.x * flight->position.x + flight->position.z * flight->position.z);
        float ceiling = mission->level->ceiling;
        float path = ceiling > 0.0f ? ClampF((ceiling * 0.6f - flight->heightAboveGround) / (flight->airspeed * 3.0f), -0.05f, 0.05f) : flight->position.y > 10000.0f ? 0.0f : 0.02f;
        if (task->type == TASK_CLIMB) {
            // Climb as steeply as the speed allows.
            float best = GetStallSpeed(spec, false) * thin * 2.6f;
            // Slower than sound, the thin air above 10 km does not carry the ones that were made to go faster. They
            // gain speed first, and climb with the pressure of 400 knots at sea level.
            if (spec->machTop > 2.0f && task->height > 10000.0f) best = fminf(fmaxf(best, 205.0f * thin), spec->machTop * 270.0f);
            path = spec->maxClimb * DEG2RAD * ClampF((flight->airspeed - best * 0.8f) / (best * 0.4f), spec->machTop > 2.0f ? 0.0f : 0.05f, 1.0f);
            // Up there a steep climb spends the speed that the wing and the engines need to go on.
            if (spec->machTop > 2.0f && flight->position.y > 10000.0f) path = fminf(path, 0.12f);
        }
        path = ClearTerrain(world, flight, path, low ? 35.0f : 60.0f, 1.5f);
        PilotInput input = { .throttleSet = -1.0f, .throttleChange = 1.0f, .pitch = GetClimbStick(flight, path) };
        if (task->x != 0.0f || task->z != 0.0f || away > 9000.0f) {
            float lean = flight->position.y > 10000.0f ? 0.25f : 0.6f;      // Up there a steep turn costs all the speed.
            input.roll = ClampF(SteerTo(flight, target.x - flight->position.x, target.z - flight->position.z) * 1.5f, -lean, lean);
            if (flight->position.y > 10000.0f && fabsf(input.roll) >= lean) input.roll = 0.0f;     // Nor is there anything to come back for.
            if (Vector2Distance((Vector2){ target.x, target.z }, (Vector2){ flight->position.x, flight->position.z }) < 2500.0f) input.roll = 0.0f;
        }
        return input;
    }
    if (task->type == TASK_DROP) target.y -= task->height * 0.45f;
    if (task->type == TASK_RING) {
        // Come in square to the ring instead of cutting across it.
        Vector3 normal = GetRingNormal(task);
        Vector3 offset = Vector3Subtract(target, flight->position);
        float distance = Vector3Length(offset);
        if (Vector3DotProduct(normal, offset) < 0.0f) normal = Vector3Negate(normal);
        target = Vector3Subtract(target, Vector3Scale((Vector3){ normal.x, 0.0f, normal.z }, distance * (low ? style->lowLead : style->lead)));
    }
    if (task->type == TASK_GATE && pilot->style >= QUICK_STYLES && mission->current + 1 < mission->taskCount) {
        // Cut the corner of the route inside the gate, for those that turn wide.
        Vector3 next = mission->targets[mission->current + 1], before = mission->current > 0 ? mission->targets[mission->current - 1] : mission->start;
        Vector3 arriving = Vector3Normalize((Vector3){ target.x - before.x, 0.0f, target.z - before.z }), leaving = Vector3Normalize((Vector3){ next.x - target.x, 0.0f, next.z - target.z });
        target = Vector3Add(target, Vector3Scale(Vector3Normalize(Vector3Subtract(leaving, arriving)), task->radius * 0.65f));
    }
    PilotInput input = FlyTo(flight, world, target, mission->level->ceiling > 0.0f ? 35.0f : 28.0f, low ? 0.6f : 1.5f);
    float bent = 0.0f;       // How tight that arc is.
    if (task->type == TASK_RING) {
        // The arc that ends at the ring and square to it, whatever the speed. It starts where the aircraft will be once it leans.
        Vector3 center = mission->targets[mission->current], normal = GetRingNormal(task);
        float rolls = spec->rollRate * ClampF(flight->airspeed / (spec->cruiseSpeed * spec->derivatives->slack), 0.3f, 1.0f);
        float lag = 0.33f + 0.5f * spec->maxBank / rolls;
        float turned = GRAVITY * tanf(ClampF(flight->bank, -1.2f, 1.2f)) / fmaxf(flight->airspeed, 20.0f) * lag * 0.6f;      // The lean of now goes on turning it meanwhile.
        float course = atan2f(flight->velocity.x, -flight->velocity.z) + turned * 0.5f, far = GetGroundSpeed(flight) * lag;
        float cx = center.x - flight->position.x - sinf(course) * far, cz = center.z - flight->position.z + cosf(course) * far, reach = sqrtf(cx * cx + cz * cz);
        if (normal.x * cx + normal.z * cz < 0.0f) normal = Vector3Negate(normal);
        float off = WrapAngle(SteerTo(flight, cx, cz) - turned), last = WrapAngle(SteerTo(flight, normal.x, normal.z) - turned - off);
        bent = fmaxf(fabsf(4.0f * off - 2.0f * last), fabsf(4.0f * last - 2.0f * off)) / fmaxf(reach, 200.0f);
        float pull = flight->airspeed * flight->airspeed / fmaxf(reach, 200.0f) * (4.0f * off - 2.0f * last) * style->haste;
        if (fabsf(off) < 0.9f && fabsf(last) < 0.9f) input.roll = ClampF(atanf(pull / GRAVITY) / (spec->maxBank * DEG2RAD), -1.0f, 1.0f);
    }
    // Slow down until the turning circle reaches the target. If it is still
    // out of reach, fly straight on to gain room first.
    float dx = mission->targets[mission->current].x - flight->position.x, dz = mission->targets[mission->current].z - flight->position.z;
    float distance = sqrtf(dx * dx + dz * dz);
    float error = fabsf(SteerTo(flight, dx, dz));
    float grip = GRAVITY * tanf(spec->maxBank * DEG2RAD) * (low ? style->lowGrip : style->grip), fullGrip = grip;
    // The same turn would miss it again, so each new attempt is slower.
    grip /= 1.0f + 0.6f * (float)pilot->missed;
    float slowest = GetStallSpeed(spec, false) * thin * 1.65f;
    // High in the sky there is room for all the speed.
    if (open) grip *= 0.6f;
    float cruise = fmaxf(fminf(spec->maxSpeed * 0.96f, open ? 300.0f : 210.0f) * style->pace, slowest);
    if (mission->current + 1 < mission->taskCount) {
        // Arrive slow enough for the turn that comes after this target.
        Vector3 here = mission->targets[mission->current], next = mission->targets[mission->current + 1];
        float turn = fabsf(WrapAngle(atan2f(next.x - here.x, here.z - next.z) - atan2f(dx, -dz)));
        float leg = sqrtf((next.x - here.x) * (next.x - here.x) + (next.z - here.z) * (next.z - here.z));
        float after = sqrtf(grip * leg / (2.0f * sinf(ClampF(turn, 0.05f, PI * 0.5f))));
        if (!open && !low && task->type == TASK_RING && mission->level->tasks[mission->current + 1].type == TASK_RING) {
            // From one ring to the next there is an arc, square to both. It bends the most at one of its
            // ends, and leaning to the other side takes half of the way.
            Vector3 out = GetRingNormal(task), in = GetRingNormal(task + 1);
            float course = atan2f(next.x - here.x, here.z - next.z);
            if (out.x * dx + out.z * dz < 0.0f) out = Vector3Negate(out);
            if (in.x * (next.x - here.x) + in.z * (next.z - here.z) < 0.0f) in = Vector3Negate(in);
            float off = WrapAngle(course - atan2f(out.x, -out.z)), last = WrapAngle(atan2f(in.x, -in.z) - course);
            float bend = fmaxf(fabsf(4.0f * off - 2.0f * last), fabsf(4.0f * last - 2.0f * off));
            after = fminf(after, sqrtf(style->ease * grip * leg / fmaxf(bend, 0.05f)));
        }
        if (open) {
            // The same for the next climb or dive.
            // Over the top of a hill, only the weight and one g more pull it down.
            float bend = atan2f(next.y - here.y, leg) - atan2f(here.y - flight->position.y, distance);
            float pull = bend < 0.0f ? 1.3f : spec->maxG * 0.30f;
            after = fminf(after, sqrtf(pull * GRAVITY * leg / (2.0f * sinf(ClampF(fabsf(bend), 0.05f, PI * 0.5f)))));
        }
        cruise = fminf(cruise, sqrtf(fmaxf(after, slowest) * fmaxf(after, slowest) + 2.0f * 2.0f * distance));
    }
    if (error > 0.12f) cruise = ClampF(sqrtf(grip * distance / (2.0f * sinf(fminf(error, PI * 0.5f)))), slowest, cruise);
    if (!open && !low && bent > 0.0f && error < 0.9f) cruise = ClampF(sqrtf(style->ease * grip / bent), slowest, cruise);
    if (open) {
        // The nose comes down slowly, so a dive that has just begun needs time more than speed.
        float bend = atan2f(mission->targets[mission->current].y - flight->position.y, distance) - atan2f(flight->velocity.y, GetGroundSpeed(flight));
        if (bend < -0.12f) cruise = ClampF(sqrtf(1.3f * GRAVITY * distance / (2.0f * sinf(fminf(-bend, PI * 0.5f)))), fminf(slowest * 1.2f, cruise), cruise);
    }
    float radius = flight->airspeed * flight->airspeed / fullGrip;
    if (pilot->phase == 0 && error > 1.0f && distance < radius * 1.9f) {
        pilot->phase = 1;
        pilot->missed++;
    }
    if (pilot->phase == 1 && distance > radius * 3.2f) pilot->phase = 0;
    if (pilot->phase == 1) {
        input.roll = 0.0f;
        cruise = slowest * 1.1f;
    }
    HoldSpeed(&input, flight, cruise);
    input.brake = flight->airspeed > cruise * 1.12f;
    if (flight->airspeed < cruise * 0.93f) input.throttleChange = 1.0f;
    // A bump can lift it before it flies. Nobody turns there, with the trees beside the runway.
    if (flight->heightAboveGround < 6.0f && flight->airspeed < slowest) input.roll = 0.0f;
    return input;
}
