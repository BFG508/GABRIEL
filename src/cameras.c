#include "cameras.h"

#include <math.h>

const char *GetCameraName(FollowMode mode) {
    static const char *const names[FOLLOW_MODE_COUNT] = { "Chase View", "Wide View", "Cockpit View" };
    return ((int)mode >= 0 && mode < FOLLOW_MODE_COUNT) ? names[mode] : names[0];
}

void ResetFollowCamera(FollowCamera *camera, const Flight *flight) {
    FollowMode mode = camera->mode;
    *camera = (FollowCamera){ .mode = mode, .trackForward = GetForward(flight), .up = { 0.0f, 1.0f, 0.0f } };
    camera->view = (Camera3D){ .up = { 0.0f, 1.0f, 0.0f }, .fovy = 60.0f, .projection = CAMERA_PERSPECTIVE };
}

static void PlaceCockpit(FollowCamera *camera, const Flight *flight, float shake) {
    Vector3 forward = GetForward(flight), right = GetRight(flight), up = GetUp(flight);
    Vector3 eye = flight->position;
    eye = Vector3Add(eye, Vector3Scale(right, flight->spec->cockpit.x));
    eye = Vector3Add(eye, Vector3Scale(up, flight->spec->cockpit.y + shake * 0.02f));
    eye = Vector3Add(eye, Vector3Scale(forward, -flight->spec->cockpit.z));
    Vector3 direction = Vector3RotateByAxisAngle(forward, up, -camera->lookYaw);
    direction = Vector3RotateByAxisAngle(direction, Vector3RotateByAxisAngle(right, up, -camera->lookYaw), camera->lookPitch);
    camera->view.position = eye;
    camera->view.target = Vector3Add(eye, direction);
    camera->view.up = up;
    camera->view.fovy = 68.0f;
}

void UpdateFollowCamera(FollowCamera *camera, const Flight *flight, const World *world, Vector2 look, bool ended, float dt) {
    camera->time += dt;
    // The view turns with the look controls and comes back when they are released.
    float yawLimit = camera->mode == CAMERA_COCKPIT ? 2.4f : PI, pitchLimit = 1.1f;
    if (fabsf(look.x) + fabsf(look.y) > 0.05f) {
        camera->lookYaw = ClampF(camera->lookYaw + look.x * 2.2f * dt, -yawLimit, yawLimit);
        camera->lookPitch = ClampF(camera->lookPitch + look.y * 1.6f * dt, -pitchLimit, pitchLimit);
    } else {
        camera->lookYaw = Damp(camera->lookYaw, 0.0f, 2.5f, dt);
        camera->lookPitch = Damp(camera->lookPitch, 0.0f, 2.5f, dt);
    }

    float rumble = flight->stall * 0.8f + world->weather.turbulence * 0.25f * Saturate(flight->airspeed / 40.0f);
    if (flight->onGround) rumble += 0.25f * Saturate(GetGroundSpeed(flight) / 50.0f);
    if (flight->spec->engine == ENGINE_JET) rumble += 0.25f * SmoothStep(0.8f, 1.0f, flight->power);
    camera->shake = Damp(camera->shake, flight->crash != CRASH_NONE ? 0.0f : rumble, 6.0f, dt);
    float shake = Noise2(camera->time * 9.0f, 0.5f, 700U) * camera->shake;

    if (camera->mode == CAMERA_COCKPIT && !ended) {
        PlaceCockpit(camera, flight, shake);
        return;
    }

    const AircraftSpec *spec = flight->spec;
    bool far = camera->mode == CAMERA_FAR;
    float distance = spec->cameraDistance * (far ? 1.9f : 1.0f), height = spec->cameraHeight * (far ? 1.7f : 1.0f);
    // Follow the mix of where the nose points and where the aircraft goes.
    Vector3 forward = GetForward(flight);
    Vector3 heading = { sinf(flight->heading), 0.0f, -cosf(flight->heading) };
    Vector3 wanted = forward;
    bool helicopter = spec->engine == ENGINE_ROTOR;
    if (helicopter) wanted = Vector3Normalize((Vector3){ heading.x, ClampF(flight->verticalSpeed / 60.0f, -0.35f, 0.25f), heading.z });
    camera->trackForward = Vector3Normalize(DampV(camera->trackForward, wanted, helicopter ? 3.2f : 4.2f, dt));
    // During loops the camera keeps following the aircraft instead of flipping over.
    Vector3 wantedUp = { 0.0f, 1.0f, 0.0f };
    if (flight->aerobatic || !flight->assisted) wantedUp = Vector3Lerp(wantedUp, GetUp(flight), SmoothStep(0.55f, 0.95f, fabsf(camera->trackForward.y)));
    camera->up = Vector3Normalize(DampV(camera->up, wantedUp, 3.0f, dt));
    if (ended) camera->endAngle += dt * 0.25f;

    float yaw = -camera->lookYaw + camera->endAngle;
    Vector3 back = Vector3RotateByAxisAngle(Vector3Negate(camera->trackForward), camera->up, yaw);
    Vector3 side = Vector3Normalize(Vector3CrossProduct(back, camera->up));
    back = Vector3RotateByAxisAngle(back, side, camera->lookPitch);
    float speedStretch = 1.0f + 0.18f * Saturate(flight->airspeed / fmaxf(spec->maxSpeed, 1.0f));
    Vector3 position = Vector3Add(flight->position, Vector3Scale(back, distance * speedStretch));
    position = Vector3Add(position, Vector3Scale(camera->up, height));
    float floorHeight = fmaxf(GetTerrainHeight(world, position.x, position.z), world->waterLevel) + 1.5f;
    GroundInfo ground = GetGround(world, position.x, position.y, position.z);
    floorHeight = fmaxf(floorHeight, ground.height + 1.2f);
    position.y = fmaxf(position.y, floorHeight) + shake * 0.18f;

    camera->view.position = position;
    camera->view.target = Vector3Add(flight->position, Vector3Scale(camera->up, height * 0.42f));
    camera->view.up = camera->up;
    camera->view.fovy = 56.0f + 12.0f * Saturate(flight->airspeed / fmaxf(spec->maxSpeed, 1.0f));
}
