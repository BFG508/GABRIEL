#include "touch.h"

#include <math.h>

#include "canvas.h"

typedef enum TouchButton { TOUCH_PAUSE, TOUCH_CAMERA, TOUCH_GEAR, TOUCH_FLAPS, TOUCH_BRAKE, TOUCH_RUDDER_LEFT, TOUCH_RUDDER_RIGHT, TOUCH_BUTTON_COUNT } TouchButton;

typedef struct TouchLayout {
    Vector2 stick;
    float stickRadius;
    Rectangle slider;
    Vector2 buttons[TOUCH_BUTTON_COUNT];
    float buttonRadius;
} TouchLayout;

static int stickFinger = -1, sliderFinger = -1, lookFinger = -1;
static Vector2 stickCenter, stickOffset, lookOrigin, lookNow;
static bool held[TOUCH_BUTTON_COUNT];

static TouchLayout GetLayout(const Settings *settings) {
    Rectangle area = GetCanvasArea();
    float s = settings->touchSize, right = area.x + area.width, bottom = area.y + area.height;
    TouchLayout layout = { .stickRadius = 82.0f * s, .buttonRadius = 29.0f * s };
    float r = layout.buttonRadius;
    layout.stick = (Vector2){ area.x + 128.0f * s, bottom - 124.0f * s };
    layout.slider = (Rectangle){ right - 82.0f * s, bottom - 262.0f * s, 62.0f * s, 236.0f * s };
    float x = layout.slider.x - 46.0f * s;
    layout.buttons[TOUCH_BRAKE] = (Vector2){ x, bottom - 52.0f * s };
    layout.buttons[TOUCH_FLAPS] = (Vector2){ x, bottom - 124.0f * s };
    layout.buttons[TOUCH_GEAR] = (Vector2){ x, bottom - 196.0f * s };
    layout.buttons[TOUCH_RUDDER_LEFT] = (Vector2){ x - 146.0f * s, bottom - 48.0f * s };
    layout.buttons[TOUCH_RUDDER_RIGHT] = (Vector2){ x - 76.0f * s, bottom - 48.0f * s };
    if (settings->swapTouchSides) {
        float mirror = area.x * 2.0f + area.width;
        layout.stick.x = mirror - layout.stick.x;
        layout.slider.x = mirror - layout.slider.x - layout.slider.width;
        for (int i = TOUCH_GEAR; i < TOUCH_BUTTON_COUNT; i++) layout.buttons[i].x = mirror - layout.buttons[i].x;
        Vector2 swap = layout.buttons[TOUCH_RUDDER_LEFT];
        layout.buttons[TOUCH_RUDDER_LEFT] = layout.buttons[TOUCH_RUDDER_RIGHT];
        layout.buttons[TOUCH_RUDDER_RIGHT] = swap;
    }
    layout.buttons[TOUCH_PAUSE] = (Vector2){ right - r - 12.0f, area.y + r + 10.0f };
    layout.buttons[TOUCH_CAMERA] = (Vector2){ right - r * 3.0f - 24.0f, area.y + r + 10.0f };
    return layout;
}

static bool IsButtonUseful(TouchButton button, const Flight *flight) {
    if (button == TOUCH_GEAR) return flight->spec->retractableGear;
    if (button == TOUCH_FLAPS) return flight->spec->hasFlaps;
    if (button == TOUCH_BRAKE) return !CanHover(flight->id) || (flight->spec->engine == ENGINE_AIRSHIP && !flight->assisted);
    return true;
}

void ResetTouch(void) {
    stickFinger = sliderFinger = lookFinger = -1;
    stickOffset = (Vector2){ 0 };
    for (int i = 0; i < TOUCH_BUTTON_COUNT; i++) held[i] = false;
}

float GetStickRadius(const Settings *settings) { return GetLayout(settings).stickRadius; }

float GetTouchMargin(const Settings *settings) { return 230.0f * settings->touchSize; }

TouchState UpdateTouch(const Finger *fingers, int count, const Settings *settings, const Flight *flight, Vector2 tilt) {
    TouchState state = { .active = true, .any = count > 0 };
    state.pilot.throttleSet = -1.0f;
    TouchLayout layout = GetLayout(settings);
    bool tilting = settings->touchSteering == STEER_TILT;
    bool foundStick = false, foundSlider = false, foundLook = false, now[TOUCH_BUTTON_COUNT] = { false };
    Vector2 size = GetCanvasSize();

    for (int f = 0; f < count; f++) {
        Vector2 p = fingers[f].position;
        int id = fingers[f].id;
        if (id == stickFinger) {
            foundStick = true;
            Vector2 d = Vector2Subtract(p, stickCenter);
            float length = Vector2Length(d);
            if (length > layout.stickRadius) {      // The base follows a thumb that drifts away.
                stickCenter = Vector2Add(stickCenter, Vector2Scale(d, (length - layout.stickRadius) / length));
                d = Vector2Subtract(p, stickCenter);
            }
            stickOffset = Vector2Scale(d, 1.0f / layout.stickRadius);
            continue;
        }
        if (id == sliderFinger) {
            foundSlider = true;
            state.pilot.throttleSet = Saturate(1.0f - (p.y - layout.slider.y - 24.0f) / (layout.slider.height - 48.0f));
            continue;
        }
        if (id == lookFinger) { foundLook = true; lookNow = p; continue; }

        bool used = false;
        for (int b = 0; b < TOUCH_BUTTON_COUNT && !used; b++) {
            if (!IsButtonUseful((TouchButton)b, flight)) continue;
            if (Vector2Distance(p, layout.buttons[b]) < layout.buttonRadius * 1.2f) { now[b] = true; used = true; }
        }
        if (used) continue;
        Rectangle grab = { layout.slider.x - 8.0f, layout.slider.y - 20.0f, layout.slider.width + 60.0f, layout.slider.height + 60.0f };
        if (settings->swapTouchSides) grab.x -= 52.0f;
        bool stickSide = settings->swapTouchSides ? p.x > size.x * 0.58f : p.x < size.x * 0.42f;
        if (sliderFinger < 0 && !foundSlider && CheckCollisionPointRec(p, grab)) {
            sliderFinger = id;
            foundSlider = true;
        } else if (!tilting && stickFinger < 0 && !foundStick && stickSide && p.y > size.y * 0.30f) {
            stickFinger = id;
            foundStick = true;
            // The stick appears under the thumb.
            stickCenter = Vector2Distance(p, layout.stick) < layout.stickRadius ? layout.stick : p;
            stickOffset = Vector2Scale(Vector2Subtract(p, stickCenter), 1.0f / layout.stickRadius);
        } else if (lookFinger < 0 && !foundLook) {
            lookFinger = id;
            foundLook = true;
            lookOrigin = lookNow = p;
        }
    }
    if (!foundStick) { stickFinger = -1; stickOffset = (Vector2){ 0 }; }
    if (!foundSlider) sliderFinger = -1;
    if (!foundLook) lookFinger = -1;

    Vector2 steer = tilting ? tilt : (Vector2){ stickOffset.x * (0.5f + 0.5f * fabsf(stickOffset.x)), stickOffset.y * (0.5f + 0.5f * fabsf(stickOffset.y)) };
    state.pilot.roll = ClampF(steer.x, -1.0f, 1.0f);
    state.pilot.pitch = ClampF(steer.y, -1.0f, 1.0f);       // Pulling the thumb down climbs, like a stick.
    state.pilot.yaw = (float)(now[TOUCH_RUDDER_RIGHT] - now[TOUCH_RUDDER_LEFT]);
    state.pilot.brake = now[TOUCH_BRAKE];
    state.pilot.toggleGear = now[TOUCH_GEAR] && !held[TOUCH_GEAR];
    state.pilot.toggleFlaps = now[TOUCH_FLAPS] && !held[TOUCH_FLAPS];
    state.pause = now[TOUCH_PAUSE] && !held[TOUCH_PAUSE];
    state.camera = now[TOUCH_CAMERA] && !held[TOUCH_CAMERA];
    if (lookFinger >= 0) state.look = (Vector2){ ClampF((lookNow.x - lookOrigin.x) / 120.0f, -1.0f, 1.0f), ClampF((lookOrigin.y - lookNow.y) / 120.0f, -1.0f, 1.0f) };
    if (Vector2Length(state.look) < 0.15f) state.look = (Vector2){ 0 };
    for (int b = 0; b < TOUCH_BUTTON_COUNT; b++) held[b] = now[b];
    return state;
}

static float UncurveThumb(float value) { return copysignf(sqrtf(0.25f + 2.0f * Saturate(fabsf(value))) - 0.5f, value); }

int PlaceFingers(Finger *fingers, const PilotInput *wanted, const Settings *settings, const Flight *flight) {
    TouchLayout layout = GetLayout(settings);
    Vector2 stick = Vector2ClampValue((Vector2){ UncurveThumb(wanted->roll), UncurveThumb(wanted->pitch) }, 0.0f, 0.999f);
    float low = flight->assisted && CanHover(flight->id) ? -0.25f : 0.0f;
    float throttle = wanted->throttleSet >= 0.0f ? wanted->throttleSet : (flight->throttle + wanted->throttleChange * 0.6f * FLIGHT_STEP - low) / (1.0f - low);
    // A helicopter falls back to its hover near the middle, so the thumb goes past it at once.
    if (low < 0.0f && wanted->throttleChange != 0.0f) {
        float now = Lerp(low, 1.0f, throttle);
        if (fabsf(now) < 0.032f) throttle = (copysignf(0.032f, wanted->throttleChange) - low) / (1.0f - low);
    }
    // The thumb always lands on the middle of the stick, and leans from there.
    bool resting = stickFinger != 101;
    fingers[0] = (Finger){ 101, resting ? layout.stick : Vector2Add(stickCenter, Vector2Scale(stick, layout.stickRadius)) };
    fingers[1] = (Finger){ 102, { layout.slider.x + layout.slider.width * 0.5f, layout.slider.y + 24.0f + (1.0f - Saturate(throttle)) * (layout.slider.height - 48.0f) } };
    fingers[2] = (Finger){ 103, layout.buttons[TOUCH_BRAKE] };
    return wanted->brake && IsButtonUseful(TOUCH_BRAKE, flight) ? 3 : 2;
}

TouchState ReadTouch(const Settings *settings, const Flight *flight, Vector2 tilt) {
    Finger fingers[MAX_FINGERS];
    int count = GetTouchPointCount();
    if (count > MAX_FINGERS) count = MAX_FINGERS;
    for (int i = 0; i < count; i++) fingers[i] = (Finger){ GetTouchPointId(i), ScreenToCanvas(GetTouchPosition(i)) };
    return UpdateTouch(fingers, count, settings, flight, tilt);
}

TouchState WatchTouch(const Settings *settings) {
    static bool before[TOUCH_CAMERA + 1];
    TouchLayout layout = GetLayout(settings);
    bool now[TOUCH_CAMERA + 1] = { false };
    int count = GetTouchPointCount();
    for (int i = 0; i < count; i++) {
        Vector2 p = ScreenToCanvas(GetTouchPosition(i));
        for (int b = TOUCH_PAUSE; b <= TOUCH_CAMERA; b++) if (Vector2Distance(p, layout.buttons[b]) < layout.buttonRadius * 1.2f) now[b] = true;
    }
    TouchState state = { .active = true, .any = count > 0, .pilot.throttleSet = -1.0f };
    state.pause = now[TOUCH_PAUSE] && !before[TOUCH_PAUSE];
    state.camera = now[TOUCH_CAMERA] && !before[TOUCH_CAMERA];
    for (int b = TOUCH_PAUSE; b <= TOUCH_CAMERA; b++) before[b] = now[b];
    return state;
}

// --- Drawing ---------------------------------------------------------------

static void DrawButtonIcon(TouchButton button, Vector2 c, float r, Color color) {
    float u = r * 0.42f;
    switch (button) {
        case TOUCH_PAUSE:
            FillRound((Rectangle){ c.x - u * 0.8f, c.y - u, u * 0.55f, u * 2.0f }, 2.0f, color);
            FillRound((Rectangle){ c.x + u * 0.25f, c.y - u, u * 0.55f, u * 2.0f }, 2.0f, color);
            break;
        case TOUCH_CAMERA:
            DrawOutline((Rectangle){ c.x - u * 1.2f, c.y - u * 0.75f, u * 2.4f, u * 1.6f }, 3.0f, 2.0f, color);
            DrawArc(c, u * 0.45f, 0.0f, 360.0f, 2.0f, color);
            break;
        case TOUCH_GEAR: DrawLabel("GEAR", c.x, c.y - 6.5f, 13.0f, color, WEIGHT_BOLD, ALIGN_CENTER); break;
        case TOUCH_FLAPS: DrawLabel("FLAPS", c.x, c.y - 6.5f, 13.0f, color, WEIGHT_BOLD, ALIGN_CENTER); break;
        case TOUCH_BRAKE: DrawLabel("BRAKE", c.x, c.y - 6.5f, 13.0f, color, WEIGHT_BOLD, ALIGN_CENTER); break;
        case TOUCH_RUDDER_LEFT: case TOUCH_RUDDER_RIGHT: {
            float s = button == TOUCH_RUDDER_LEFT ? -1.0f : 1.0f;
            FillTriangle2((Vector2){ c.x + s * u, c.y }, (Vector2){ c.x - s * u * 0.7f, c.y - u }, (Vector2){ c.x - s * u * 0.7f, c.y + u }, color);
        } break;
        case TOUCH_BUTTON_COUNT: default: break;
    }
}

void DrawTouchControls(const Settings *settings, const Flight *flight) {
    TouchLayout layout = GetLayout(settings);
    float alpha = settings->touchOpacity;
    if (settings->touchSteering == STEER_STICK) {
        Vector2 center = stickFinger >= 0 ? stickCenter : layout.stick;
        FillDot(center, layout.stickRadius, WithAlpha(COLOR_INK, 0.38f * alpha));
        DrawArc(center, layout.stickRadius, 0.0f, 360.0f, 2.0f, WithAlpha(COLOR_IVORY, 0.55f * alpha));
        Vector2 knob = Vector2Add(center, Vector2Scale(Vector2ClampValue(stickOffset, 0.0f, 1.0f), layout.stickRadius * 0.62f));
        FillDot(knob, layout.stickRadius * 0.38f, WithAlpha(stickFinger >= 0 ? COLOR_ACCENT : COLOR_IVORY, 0.85f * alpha));
    }
    // Throttle.
    float low = flight->assisted && CanHover(flight->id) ? -0.25f : 0.0f;
    float value = Saturate((flight->throttle - low) / (1.0f - low));
    Rectangle s = layout.slider;
    FillRound(s, 16.0f, WithAlpha(COLOR_INK, 0.42f * alpha));
    float travel = s.height - 48.0f, y = s.y + 24.0f + travel * (1.0f - value);
    FillRound((Rectangle){ s.x + s.width * 0.5f - 4.0f, y, 8.0f, s.y + s.height - 24.0f - y }, 4.0f, WithAlpha(COLOR_ACCENT, 0.85f * alpha));
    if (low < 0.0f) {       // Neutral: the helicopter hovers.
        float neutral = s.y + 24.0f + travel * 0.8f;
        DrawStroke((Vector2){ s.x + 10.0f, neutral }, (Vector2){ s.x + s.width - 10.0f, neutral }, 2.0f, WithAlpha(COLOR_IVORY, 0.7f * alpha));
    }
    FillRound((Rectangle){ s.x + 7.0f, y - 14.0f, s.width - 14.0f, 28.0f }, 9.0f, WithAlpha(COLOR_IVORY, 0.92f * alpha));
    DrawLabel(TextFormat("%d", (int)roundf(flight->throttle * 100.0f)), s.x + s.width * 0.5f, y - 7.5f, 15.0f, COLOR_INK, WEIGHT_BOLD, ALIGN_CENTER);

    for (int b = 0; b < TOUCH_BUTTON_COUNT; b++) {
        if (!IsButtonUseful((TouchButton)b, flight)) continue;
        bool lit = held[b] || (b == TOUCH_GEAR && flight->gearDown) || (b == TOUCH_FLAPS && flight->flapsDown);
        FillDot(layout.buttons[b], layout.buttonRadius, WithAlpha(lit ? COLOR_ACCENT : COLOR_INK, (lit ? 0.80f : 0.42f) * alpha));
        DrawButtonIcon((TouchButton)b, layout.buttons[b], layout.buttonRadius, WithAlpha(lit ? COLOR_INK : COLOR_IVORY, fminf(alpha * 1.25f, 1.0f)));
    }
}
