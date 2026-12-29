#include "physics.h"

#include <math.h>

#define GAS_CONSTANT 287.053f       // J/(kg K), for dry air.
#define HEAT_RATIO 1.4f
#define TROPOPAUSE 11000.0f         // Meters. Above it the air stops getting colder.
#define PROPELLER_EFFICIENCY 0.82f  // What friction and the tips leave, on top of the momentum theory.
#define ROTOR_LOSS 1.15f            // The air under a real rotor is not even, so it costs this much more.

Air GetAir(float altitude) {
    float h = ClampF(altitude, -500.0f, 32000.0f);
    Air air;
    if (h < TROPOPAUSE) {
        air.temperature = SEA_LEVEL_TEMPERATURE - 0.0065f * h;
        air.pressure = SEA_LEVEL_PRESSURE * powf(air.temperature / SEA_LEVEL_TEMPERATURE, 5.25588f);
    } else if (h < 20000.0f) {
        air.temperature = 216.65f;
        air.pressure = 22632.1f * expf((TROPOPAUSE - h) / 6341.62f);
    } else {
        air.temperature = 216.65f + 0.001f * (h - 20000.0f);
        air.pressure = 5474.89f * powf(air.temperature / 216.65f, -34.1632f);
    }
    air.density = air.pressure / (GAS_CONSTANT * air.temperature);
    air.soundSpeed = sqrtf(HEAT_RATIO * GAS_CONSTANT * air.temperature);
    return air;
}

// --- Wings -----------------------------------------------------------------

// Helmbold's equation with the correction of Prandtl and Glauert below the speed
// of sound, and Ackeret's thin wing above it. The lower of the two joins them.
float GetMachLift(float slope, float aspectRatio, float mach) {
    float squared = aspectRatio * aspectRatio, below = fmaxf(1.0f - mach * mach, 0.0f);
    float subsonic = slope * (2.0f + sqrtf(4.0f + squared)) / (2.0f + sqrtf(4.0f + squared * below));
    if (mach <= 1.0f) return subsonic;
    return fminf(subsonic, 4.0f / sqrtf(fmaxf(mach * mach - 1.0f, 0.01f)));
}

// It rises between the critical Mach number and Mach 1.1. Above Mach 1.2 it goes
// down slowly, by Raymer's fit for bodies with swept wings.
float GetWaveDrag(const AircraftSpec *spec, float mach) {
    if (mach <= spec->machCrit) return 0.0f;
    float rise = SmoothStep(spec->machCrit, 1.1f, mach);
    float fall = mach > 1.2f ? 1.0f - 0.2f * powf(mach - 1.2f, 0.57f) : 1.0f;
    return spec->waveDrag * rise * fall;
}

// Faster than sound the front edge loses its suction, and the lift simply leans back with the wing.
float GetInducedDrag(const AircraftSpec *spec, float mach, float slope) {
    return Lerp(spec->inducedDrag, fmaxf(1.0f / slope, spec->inducedDrag), SmoothStep(1.0f, 1.4f, mach));
}

// McCormick: the image of the vortices under the ground holds the downwash.
float GetGroundEffect(float height, float span) {
    float r = 16.0f * fmaxf(height, 0.0f) / span;
    return r * r / (1.0f + r * r);
}

// --- Engines ---------------------------------------------------------------

// Mattingly's fits for each kind of engine. They use the pressure and the heat of
// the air once it has stopped inside the intake, so the push of the speed is
// already there. Past the throttle ratio, the heat that the turbine stands limits
// the engine, and past `machTop` its intake no longer slows the air down.
float GetJetThrust(const AircraftSpec *spec, Air air, float mach) {
    float heat = 1.0f + 0.2f * mach * mach;
    float theta = air.temperature / SEA_LEVEL_TEMPERATURE * heat, delta = air.pressure / SEA_LEVEL_PRESSURE * powf(heat, 3.5f);
    // Low and fast, the engine burns less so that the pressure inside does not break it.
    delta = fminf(delta, 2.4f);
    float hot = fmaxf(theta - spec->throttleRatio, 0.0f), left = 1.0f;
    switch (spec->cycle) {
        case CYCLE_FAN: left = 1.0f - 0.49f * sqrtf(mach) - 3.0f * hot / (1.5f + mach); break;
        case CYCLE_LOW_BYPASS: left = 1.0f - 3.5f * hot / theta; break;
        case CYCLE_TURBOJET: left = 1.0f - 0.3f * fmaxf(theta - 1.0f, 0.0f) - 0.1f * sqrtf(mach) - 1.5f * hot / theta; break;
        case CYCLE_SHAFT: default: return 0.0f;
    }
    left *= 1.0f - SmoothStep(spec->machTop, spec->machTop + 0.15f, mach);
    return spec->thrustStatic * delta * fmaxf(left, 0.0f);
}

// Gagg and Ferrar: thin air feeds the cylinders less, and friction takes the same
// as always. A supercharger keeps the power of sea level up to its critical altitude.
float GetPistonPower(const AircraftSpec *spec, float altitude) {
    float ratio = GetAir(altitude).density / GetAir(fmaxf(spec->criticalAltitude, 0.0f)).density;
    return spec->power * ClampF(1.132f * ratio - 0.132f, 0.0f, 1.0f);
}

// The disc that would give the real static thrust with this power. It is smaller
// than the real propeller, because its blades work badly when standing still.
static float GetDiscArea(const AircraftSpec *spec) {
    float useful = spec->power * PROPELLER_EFFICIENCY;
    return spec->thrustStatic * spec->thrustStatic * spec->thrustStatic / (2.0f * SEA_LEVEL_DENSITY * useful * useful);
}

float GetPropellerThrust(const AircraftSpec *spec, float power, float density, float speed) {
    float useful = power * PROPELLER_EFFICIENCY, area = GetDiscArea(spec);
    if (useful <= 0.0f || area <= 0.0f) return 0.0f;
    // The power gives thrust times the speed through the disc, w. Rankine and Froude:
    // P = 2 rho A w^2 (w - V). It has one solution above V, and Newton's method comes down to it.
    float v = fmaxf(speed, 0.0f), c = useful / (2.0f * density * area);
    float w = v + cbrtf(c);
    for (int i = 0; i < 6; i++) {
        float f = w * w * (w - v) - c, slope = w * (3.0f * w - 2.0f * v);
        w -= f / fmaxf(slope, 0.001f);
    }
    return useful / w;
}

float GetSlipstream(const AircraftSpec *spec, float thrust) {
    float area = spec->engine == ENGINE_PISTON ? GetDiscArea(spec) : 0.0f;
    return area > 0.0f ? fmaxf(thrust, 0.0f) / area : 0.0f;
}

// --- Rotors ----------------------------------------------------------------

// Glauert's momentum theory. It does not work while the rotor sinks into its own
// wake, so there it follows the fit of Leishman to the measures in wind tunnels.
float GetRotorInflow(float lift, float density, float area, float climb, float across) {
    if (lift < 1.0f) return 0.0f;
    float hover = sqrtf(lift / (2.0f * density * area)), x = climb / hover, y = across / hover;
    float straight;
    if (x >= 0.0f) straight = -x * 0.5f + sqrtf(x * x * 0.25f + 1.0f);
    else if (x > -2.0f) straight = 1.0f + x * (-1.125f + x * (-1.372f + x * (-1.718f - 0.655f * x)));
    else straight = 1.0f / (-x * 0.5f + sqrtf(x * x * 0.25f - 1.0f));      // The same as -x/2 - sqrt(...), without losing digits.
    // With speed the wake stays behind, and the theory is right again.
    float swept = straight;
    if (y > 0.3f) {
        swept = 1.0f / sqrtf(1.0f + y * y);
        for (int i = 0; i < 8; i++) swept = 0.5f * (swept + 1.0f / sqrtf(y * y + (x + swept) * (x + swept)));
    }
    return hover * Lerp(straight, swept, SmoothStep(0.5f, 1.5f, y));
}

float GetRotorPower(const AircraftSpec *spec, float lift, float density, float climb, float across) {
    float radius = spec->wingSpan * 0.5f, advance = across / ROTOR_TIP_SPEED;
    // The blades rub against the air: about a tenth of the engine, and more as the helicopter moves.
    float friction = 0.10f * spec->power * density / SEA_LEVEL_DENSITY * (1.0f + 4.65f * advance * advance);
    return lift * (climb + ROTOR_LOSS * GetRotorInflow(lift, density, PI * radius * radius, climb, across)) + friction;
}

// Cheeseman and Bennett. Below half a radius their equation stops working, and no rotor gets there.
float GetRotorCushion(float height, float radius) {
    float r = radius / (4.0f * fmaxf(height, radius * 0.5f));
    return 1.0f / (1.0f - r * r);
}

// --- Inertia ---------------------------------------------------------------

// The way in which the books give it: a part of half the length, of half the span, or of their mean.
Vector3 GetInertia(const AircraftSpec *spec) {
    Vector3 arm = { spec->length * 0.5f, (spec->length + spec->wingSpan) * 0.25f, spec->wingSpan * 0.5f };
    arm = Vector3Multiply(arm, spec->gyration);
    return Vector3Scale(Vector3Multiply(arm, arm), spec->mass);
}
