// The cameras that follow the aircraft.
#ifndef CAMERAS_H
#define CAMERAS_H

#include "flight.h"

typedef enum FollowMode { CAMERA_CHASE, CAMERA_FAR, CAMERA_COCKPIT, FOLLOW_MODE_COUNT } FollowMode;

typedef struct FollowCamera {
    FollowMode mode;
    Camera3D view;
    Vector3 trackForward;       // Smoothed direction of flight.
    Vector3 up;
    float lookYaw, lookPitch;   // Radians, added by the player.
    float shake, time;
    float endAngle;             // The camera circles the aircraft after the mission.
} FollowCamera;

void ResetFollowCamera(FollowCamera *camera, const Flight *flight);
// `look` moves the view: x to the right, y up, from -1 to 1.
void UpdateFollowCamera(FollowCamera *camera, const Flight *flight, const World *world, Vector2 look, bool ended, float dt);
const char *GetCameraName(FollowMode mode);

#endif
