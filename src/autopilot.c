#include "autopilot.h"

#include <math.h>

// Ways to fly the same course. How hard it turns, and how much it lines up with
// each ring before it arrives, first between hills and then in open air.
typedef struct Style { float lowGrip, lowLead, grip, lead; } Style;
static const Style styles[AUTOPILOT_STYLES] = {
    { 0.50f, 0.12f, 0.72f, 0.26f }, { 0.50f, 0.20f, 0.72f, 0.35f }, { 0.60f, 0.24f, 0.72f, 0.20f },
    { 0.45f, 0.16f, 0.62f, 0.30f }, { 0.40f, 0.12f, 0.62f, 0.20f }, { 0.55f, 0.08f, 0.55f, 0.35f },
};

static float SteerTo(const Flight *flight, float dx, float dz) {
    float track = atan2f(flight->velocity.x, -flight->velocity.z);
    if (GetGroundSpeed(flight) < 4.0f) track = flight->heading;
    return WrapAngle(atan2f(dx, -dz) - track);
}

float GetClimbStick(const Flight *flight, float path) {
    float limit = flight->spec->maxClimb * DEG2RAD;
    return ClampF(path / (path < 0.0f ? limit * 1.5f : limit), -1.0f, 1.0f);
}

static float ClearTerrain(const World *world, const Flight *flight, float wanted, float margin, float step) {
    for (int i = 1; i <= 6; i++) {
        float t = (float)i * step;
        float x = flight->position.x + flight->velocity.x * t, z = flight->position.z + flight->velocity.z * t;
        // The bottom of the sea lies lower than the water, which also ends the flight.
        float ground = fmaxf(GetTerrainHeight(world, x, z) + margin, world->waterLevel + fminf(margin, 20.0f));
        float needed = ground - flight->position.y;
        float path = atan2f(needed, GetGroundSpeed(flight) * t + 1.0f);
        if (needed > 0.0f && path > wanted) wanted = path;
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
    input.roll = ClampF(SteerTo(flight, dx, dz) * 2.4f, -1.0f, 1.0f);
    float path = atan2f(target.y - flight->position.y, fmaxf(distance, 60.0f));
    if (margin > 0.0f) path = ClearTerrain(world, flight, path, margin, step);
    input.pitch = GetClimbStick(flight, path);
    // A steep turn loses height even with the stick back. Close to the ground, open the turn.
    if (path > 0.0f && flight->velocity.y < -3.0f && flight->heightAboveGround < 75.0f) input.roll *= 0.5f;
    return input;
}

static PilotInput LandAirplane(Autopilot *pilot, const Mission *mission, const World *world, const Flight *flight) {
    const WorldObject *place = &world->objects[mission->targetObjects[mission->current]];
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
    float inset = ship ? -95.0f : -(place->length * 0.5f - 170.0f);
    Vector3 touchdown = Vector3Add(place->position, Vector3Scale(axis, inset));
    touchdown.y = place->position.y + GetDeckHeight(place->type) + flight->spec->gearHeight;
    Vector3 relative = Vector3Subtract(flight->position, touchdown);
    float before = -Vector3DotProduct(relative, axis);
    Vector3 side = { -axis.z, 0.0f, axis.x };
    float across = Vector3DotProduct(relative, side);
    PilotInput input;

    if (flight->onGround) {
        input = (PilotInput){ .throttleSet = 0.0f, .throttleChange = -1.0f, .brake = true };
        float error = WrapAngle(atan2f(axis.x, -axis.z) - flight->heading) - across * 0.01f;
        input.roll = ClampF(error * 1.5f, -0.6f, 0.6f);
        return input;
    }
    float target = stall * (ship ? 1.28f : 1.36f);
    // As fast as the airbrakes allow: the speed that can still be lost before the runway.
    float quickest = sqrtf(target * target + 2.0f * 1.7f * fmaxf(before - target * 9.0f, 0.0f));
    quickest = fminf(quickest, flight->spec->maxSpeed * 0.94f);
    float approach = fmaxf(stall * 34.0f, 2000.0f);
    if (flight->engineFailed) approach = 1500.0f;
    if (!final) {
        Vector3 gate = Vector3Subtract(touchdown, Vector3Scale(axis, approach));
        gate.y = touchdown.y + tanf(slope) * approach;
        bool lined = before > 700.0f && fabsf(across) < before * 0.22f;
        if (lined || Vector3Distance((Vector3){ gate.x, 0.0f, gate.z }, (Vector3){ flight->position.x, 0.0f, flight->position.z }) < 420.0f) {
            pilot->phase += 2;
        }
        input = FlyTo(flight, world, gate, 90.0f, 1.5f);
        // Fast on the way, and slow enough to turn at the gate.
        float gateSpeed = fmaxf(stall * 1.9f, flight->spec->cruiseSpeed * 0.7f), away = Vector3Distance(gate, flight->position);
        float allowed = fminf(sqrtf(gateSpeed * gateSpeed + 2.0f * 1.7f * fmaxf(away - 700.0f, 0.0f)), flight->spec->maxSpeed * 0.94f);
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
    input.roll = ClampF(SteerTo(flight, aim.x - flight->position.x, aim.z - flight->position.z) * 3.0f, -1.0f, 1.0f);
    float wantedHeight = fmaxf(before, -200.0f) * tanf(slope);
    float closing = speed - Vector3DotProduct(place->velocity, axis);       // A ship sails away meanwhile.
    float path = -slope * closing / speed + ClampF((wantedHeight - relative.y) / (speed * 1.8f), -0.14f, 0.12f);
    if (flight->engineFailed) path = atan2f(-relative.y, fmaxf(before, 80.0f));
    input.pitch = GetClimbStick(flight, path);
    if (flight->engineFailed && before < 2500.0f && relative.y > before * 0.16f) input.brake = true;
    HoldSpeed(&input, flight, quickest);
    if (relative.y < 6.0f && before < 60.0f) input.throttleChange = -1.0f;
    if (!flight->engineFailed && flight->airspeed > quickest * 1.08f) input.brake = true;
    // Missed it: go around.
    if (before < (ship ? -230.0f : -place->length * 0.75f)) pilot->phase = 0;
    return input;
}

static PilotInput FlyHelicopter(const Mission *mission, const World *world, const Flight *flight) {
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
    float reach = precise ? sqrtf(2.0f * 3.0f * distance) * 0.85f : flight->spec->maxSpeed * 0.95f;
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
    float throttle = ClampF(limited / flight->spec->maxSpeed, -0.25f, 1.0f);
    input.throttleChange = ClampF((throttle - flight->throttle) * 12.0f, -1.0f, 1.0f);

    float height = target.y;
    if (task->type == TASK_LAND) height = target.y + flight->spec->gearHeight + (distance > 8.0f ? fminf(8.0f + distance * 0.12f, 60.0f) : -4.0f);
    float climb = (height - flight->position.y) * 0.45f;
    if (distance > 90.0f || task->type != TASK_LAND) {
        for (int i = 0; i <= 6; i++) {
            float t = (float)i * 1.2f;
            if (precise) t = fminf(t, distance / fmaxf(GetGroundSpeed(flight), 1.0f));      // The mountain behind the climber does not matter.
            float ground = fmaxf(GetTerrainHeight(world, flight->position.x + flight->velocity.x * t, flight->position.z + flight->velocity.z * t), world->waterLevel);
            float needed = ground + (precise ? ClampF(9.0f + (distance - 40.0f) * 0.15f, 9.0f, 30.0f) : 34.0f) - flight->position.y;
            climb = fmaxf(climb, needed / fmaxf(t, 1.0f));
        }
    }
    input.pitch = ClampF(climb / flight->spec->maxClimb, -1.0f, 1.0f);
    // Over the pad, just hold the stick down. The assisted mode softens the last meters.
    if (task->type == TASK_LAND && distance < 8.0f && flight->heightAboveGround < 3.0f) input.pitch = -1.0f;
    if (flight->onGround && input.pitch < 0.3f) input.pitch = 0.6f;
    return input;
}

PilotInput FlyAutopilot(Autopilot *pilot, const Mission *mission, const World *world, const Flight *flight) {
    if (mission->current >= mission->taskCount) return (PilotInput){ .throttleSet = -1.0f, .pitch = 0.01f };
    if (pilot->task != mission->current) *pilot = (Autopilot){ .task = mission->current, .style = pilot->style };
    if (IsHelicopter(flight->id)) return FlyHelicopter(mission, world, flight);
    const Task *task = &mission->level->tasks[mission->current];
    const AircraftSpec *spec = flight->spec;

    if (flight->onGround && task->type != TASK_LAND) {
        bool fast = flight->airspeed > GetStallSpeed(spec, spec->hasFlaps) * 1.12f;
        return (PilotInput){ .throttleSet = -1.0f, .throttleChange = 1.0f, .pitch = fast ? 0.7f : 0.0f };
    }
    if (task->type == TASK_LAND) {
        // Leave the last airstrip before looking for the next one.
        int place = mission->targetObjects[mission->current];
        if (flight->onGround && flight->ground.object != place) {
            bool fast = flight->airspeed > GetStallSpeed(spec, spec->hasFlaps) * 1.12f;
            return (PilotInput){ .throttleSet = -1.0f, .throttleChange = 1.0f, .pitch = fast ? 0.7f : 0.0f };
        }
        return LandAirplane(pilot, mission, world, flight);
    }
    if (mission->level->aerobatic && mission->current >= 1 && mission->current <= 3) {
        if (mission->current < 3 || flight->pitch < -0.15f || GetUp(flight).y < 0.0f) {
            return (PilotInput){ .throttleSet = -1.0f, .throttleChange = 1.0f, .pitch = 1.0f };
        }
    }
    const Style *style = &styles[pilot->style >= 0 && pilot->style < AUTOPILOT_STYLES ? pilot->style : 0];
    bool low = mission->level->ceiling > 0.0f || mission->level->map == MAP_CANYON;
    Vector3 target = mission->targets[mission->current];
    if (task->type == TASK_RING) {
        // Come in square to the ring instead of cutting across it.
        Vector3 normal = GetRingNormal(task);
        Vector3 offset = Vector3Subtract(target, flight->position);
        float distance = Vector3Length(offset);
        if (Vector3DotProduct(normal, offset) < 0.0f) normal = Vector3Negate(normal);
        target = Vector3Subtract(target, Vector3Scale((Vector3){ normal.x, 0.0f, normal.z }, distance * (low ? style->lowLead : style->lead)));
    }
    PilotInput input = FlyTo(flight, world, target, mission->level->ceiling > 0.0f ? 35.0f : 28.0f, low ? 0.6f : 1.5f);
    // Slow down until the turning circle reaches the target. If it is still
    // out of reach, fly straight on to gain room first.
    float dx = mission->targets[mission->current].x - flight->position.x, dz = mission->targets[mission->current].z - flight->position.z;
    float distance = sqrtf(dx * dx + dz * dz);
    float error = fabsf(SteerTo(flight, dx, dz));
    float grip = GRAVITY * tanf(spec->maxBank * DEG2RAD) * (low ? style->lowGrip : style->grip);
    float slowest = GetStallSpeed(spec, false) * 1.65f;
    float cruise = fminf(spec->maxSpeed * 0.96f, 210.0f);
    if (mission->current + 1 < mission->taskCount) {
        // Arrive slow enough for the turn that comes after this target.
        Vector3 here = mission->targets[mission->current], next = mission->targets[mission->current + 1];
        float turn = fabsf(WrapAngle(atan2f(next.x - here.x, here.z - next.z) - atan2f(dx, -dz)));
        float leg = sqrtf((next.x - here.x) * (next.x - here.x) + (next.z - here.z) * (next.z - here.z));
        float after = sqrtf(grip * leg / (2.0f * sinf(ClampF(turn, 0.05f, PI * 0.5f))));
        cruise = fminf(cruise, sqrtf(fmaxf(after, slowest) * fmaxf(after, slowest) + 2.0f * 2.0f * distance));
    }
    if (error > 0.12f) cruise = ClampF(sqrtf(grip * distance / (2.0f * sinf(fminf(error, PI * 0.5f)))), slowest, cruise);
    float radius = flight->airspeed * flight->airspeed / grip;
    if (pilot->phase == 0 && error > 1.0f && distance < radius * 1.9f) pilot->phase = 1;
    if (pilot->phase == 1 && distance > radius * 3.2f) pilot->phase = 0;
    if (pilot->phase == 1) {
        input.roll = 0.0f;
        cruise = slowest * 1.1f;
    }
    HoldSpeed(&input, flight, cruise);
    input.brake = flight->airspeed > cruise * 1.12f;
    if (flight->airspeed < cruise * 0.93f) input.throttleChange = 1.0f;
    return input;
}
