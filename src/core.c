#include "core.h"

#include <math.h>

float ClampF(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

float Saturate(float value) { return ClampF(value, 0.0f, 1.0f); }

float SmoothStep(float edge0, float edge1, float value) {
    float t = Saturate((value - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}

float EaseOut(float value) {
    float left = 1.0f - Saturate(value);
    return 1.0f - left * left * left;
}

float Approach(float value, float target, float maxStep) {
    if (value < target) return fminf(value + maxStep, target);
    return fmaxf(value - maxStep, target);
}

float Damp(float value, float target, float rate, float dt) {
    return target + (value - target) * expf(-rate * dt);
}

Vector3 DampV(Vector3 value, Vector3 target, float rate, float dt) {
    return Vector3Lerp(target, value, expf(-rate * dt));
}

float WrapAngle(float angle) {
    angle = fmodf(angle, 2.0f * PI);
    if (angle > PI) angle -= 2.0f * PI;
    if (angle <= -PI) angle += 2.0f * PI;
    return angle;
}

static unsigned char ToByte(float value) { return (unsigned char)ClampF(value + 0.5f, 0.0f, 255.0f); }

Color MixColor(Color a, Color b, float t) {
    t = Saturate(t);
    return (Color){
        ToByte(Lerp((float)a.r, (float)b.r, t)), ToByte(Lerp((float)a.g, (float)b.g, t)),
        ToByte(Lerp((float)a.b, (float)b.b, t)), ToByte(Lerp((float)a.a, (float)b.a, t)),
    };
}

Color ShadeColor(Color color, float factor) {
    return (Color){ ToByte((float)color.r * factor), ToByte((float)color.g * factor),
                    ToByte((float)color.b * factor), color.a };
}

Color WithAlpha(Color color, float alpha) {
    color.a = ToByte((float)color.a * Saturate(alpha));
    return color;
}

uint32_t HashInt(uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

float Hash01(int x, int y, uint32_t seed) {
    uint32_t h = HashInt((uint32_t)x * 0x9e3779b1U ^ HashInt((uint32_t)y * 0x85ebca77U ^ seed));
    return (float)(h & 0xffffffU) / 16777216.0f;
}

// Gradient noise with eight directions and a quintic fade.
static float Gradient(int x, int y, float dx, float dy, uint32_t seed) {
    static const float directions[8][2] = {
        { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f },
        { 0.7071f, 0.7071f }, { -0.7071f, 0.7071f }, { 0.7071f, -0.7071f }, { -0.7071f, -0.7071f },
    };
    uint32_t h = HashInt((uint32_t)x * 0x9e3779b1U ^ HashInt((uint32_t)y * 0x85ebca77U ^ seed)) & 7U;
    return directions[h][0] * dx + directions[h][1] * dy;
}

float Noise2(float x, float y, uint32_t seed) {
    float fx = floorf(x), fy = floorf(y);
    int ix = (int)fx, iy = (int)fy;
    float dx = x - fx, dy = y - fy;
    float u = dx * dx * dx * (dx * (dx * 6.0f - 15.0f) + 10.0f);
    float v = dy * dy * dy * (dy * (dy * 6.0f - 15.0f) + 10.0f);
    float top = Lerp(Gradient(ix, iy, dx, dy, seed), Gradient(ix + 1, iy, dx - 1.0f, dy, seed), u);
    float bottom = Lerp(Gradient(ix, iy + 1, dx, dy - 1.0f, seed), Gradient(ix + 1, iy + 1, dx - 1.0f, dy - 1.0f, seed), u);
    return Lerp(top, bottom, v) * 1.5f;
}

float Fbm2(float x, float y, int octaves, uint32_t seed) {
    float sum = 0.0f, amplitude = 0.5f;
    for (int i = 0; i < octaves; i++) {
        sum += Noise2(x, y, seed + (uint32_t)i * 101U) * amplitude;
        x *= 2.03f;
        y *= 2.03f;
        amplitude *= 0.5f;
    }
    return sum;
}

float Ridge2(float x, float y, int octaves, uint32_t seed) {
    float sum = 0.0f, amplitude = 0.5f, weight = 1.0f;
    for (int i = 0; i < octaves; i++) {
        float n = 1.0f - fabsf(Noise2(x, y, seed + (uint32_t)i * 101U));
        n *= n * weight;
        weight = Saturate(n * 1.6f);
        sum += n * amplitude;
        x *= 2.07f;
        y *= 2.07f;
        amplitude *= 0.5f;
    }
    return sum;
}

float RngFloat(Rng *rng) {
    rng->state = rng->state * 1664525U + 1013904223U;
    return (float)(HashInt(rng->state) & 0xffffffU) / 16777216.0f;
}

float RngRange(Rng *rng, float low, float high) { return low + (high - low) * RngFloat(rng); }
