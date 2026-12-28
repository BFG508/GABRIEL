// Shared math, noise and small helpers used by every module.
#ifndef CORE_H
#define CORE_H

#include <stdbool.h>
#include <stdint.h>

#include "raylib.h"
#include "raymath.h"

#define COUNT_OF(array) ((int)(sizeof(array) / sizeof((array)[0])))
#define GRAVITY 9.81f

// --- Scalars ---
float ClampF(float value, float low, float high);
float Saturate(float value);
float SmoothStep(float edge0, float edge1, float value);
float EaseOut(float value);                  // From 0 to 1: starts fast and lands softly.
// Moves `value` toward `target` without overshooting.
float Approach(float value, float target, float maxStep);
// Frame-rate independent exponential smoothing. `rate` is in 1/seconds.
float Damp(float value, float target, float rate, float dt);
Vector3 DampV(Vector3 value, Vector3 target, float rate, float dt);
// Wraps an angle in radians to (-PI, PI].
float WrapAngle(float angle);

// --- Colors ---
Color MixColor(Color a, Color b, float t);
Color ShadeColor(Color color, float factor);
Color WithAlpha(Color color, float alpha);

// --- Deterministic noise ---
// The world must look the same on every device, so nothing here uses rand().
uint32_t HashInt(uint32_t value);
float Hash01(int x, int y, uint32_t seed);
float Noise2(float x, float y, uint32_t seed);                                 // -1..1
float Fbm2(float x, float y, int octaves, uint32_t seed);                      // about -1..1
float Ridge2(float x, float y, int octaves, uint32_t seed);                    // 0..1

// --- Small random generator with its own state ---
typedef struct Rng { uint32_t state; } Rng;
float RngFloat(Rng *rng);                   // 0..1
float RngRange(Rng *rng, float low, float high);

#endif
