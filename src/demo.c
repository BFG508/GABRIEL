#include "demo.h"

#include <math.h>

#include "canvas.h"
#include "worker.h"

#define LONGEST_FLIGHT 600.0f       // Seconds.

// How much a key waits before it is pressed again, for each way to fly. The
// calm hands tap less, and the quick ones follow the course more closely.
static const float patience[AUTOPILOT_STYLES] = { 0.036f, 0.024f, 0.030f, 0.024f, 0.036f, 0.020f, 0.030f, 0.024f, 0.036f, 0.020f, 0.030f, 0.024f };
// How much more than needed they ask for on the way to a runway.
static const float insistence[AUTOPILOT_STYLES] = { 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 3.0f, 1.5f, 2.5f, 5.0f, 1.0f, 2.0f };

Settings GetDemoSettings(const Settings *settings) {
    Settings s = *settings;
    s.touchSteering = STEER_STICK;
    s.sensitivity = fmaxf(s.sensitivity, 1.0f);     // Below this no stick could ask for a full turn.
    return s;
}

// A key is all or nothing, so half a turn is a series of taps. Their sum over
// time is what the autopilot asks for.
static int LeanKeys(float wanted, float lean, float sensitivity, int held, float wait, float *debt) {
    float turn = ClampF(lean * sensitivity, -1.0f, 1.0f);
    wanted *= sensitivity;
    *debt = ClampF(*debt + (wanted - turn) * FLIGHT_STEP, -0.12f, 0.12f);
    if (fabsf(wanted) > 0.92f) return wanted > 0.0f ? 1 : -1;
    float left = turn * fabsf(lean) / (2.0f * 12.6f);       // What the stick still does while it returns.
    if (held != 0) return (float)held * (*debt - left) > 0.0f ? held : 0;
    return *debt > wait ? 1 : *debt < -wait ? -1 : 0;
}

// A finger that has just moved cannot move again at once.
static bool Tap(Demo *demo, int finger, bool held, bool wanted) {
    demo->rest[finger] -= FLIGHT_STEP;
    if (wanted == held || demo->rest[finger] > 0.0f) return held;
    demo->rest[finger] = KEY_TIME;
    return wanted;
}

static PilotInput HoldKeys(Demo *demo, PilotInput wanted, float sensitivity, bool hover) {
    HeldKeys *keys = &demo->keys;
    float wait = patience[demo->pilot.style] * (hover ? 0.5f : 1.0f);
    int roll = LeanKeys(wanted.roll, demo->axes.lean.x, sensitivity, (int)keys->right - (int)keys->left, wait, &demo->debt.x);
    int pitch = LeanKeys(wanted.pitch, demo->axes.lean.y, sensitivity, (int)keys->climb - (int)keys->dive, wait, &demo->debt.y);
    float change = wanted.throttleChange;
    keys->left = Tap(demo, TAP_LEFT, keys->left, roll < 0);
    keys->right = Tap(demo, TAP_RIGHT, keys->right, roll > 0);
    keys->climb = Tap(demo, TAP_CLIMB, keys->climb, pitch > 0);
    keys->dive = Tap(demo, TAP_DIVE, keys->dive, pitch < 0);
    keys->faster = Tap(demo, TAP_FASTER, keys->faster, change > (keys->faster ? 0.08f : 0.40f));
    keys->slower = Tap(demo, TAP_SLOWER, keys->slower, change < (keys->slower ? -0.08f : -0.40f));
    keys->brake = Tap(demo, TAP_BRAKE, keys->brake, wanted.brake);
    return PressKeys(&demo->axes, keys, FLIGHT_STEP);
}

static PilotInput HoldPad(Demo *demo, PilotInput wanted) {
    HeldPad before = demo->pad;
    Vector2 stick = Vector2ClampValue((Vector2){ UncurveStick(wanted.roll), UncurveStick(wanted.pitch) }, 0.0f, 1.0f);
    float trigger = Approach(before.faster - before.slower, wanted.throttleChange, STICK_SPEED * FLIGHT_STEP);
    demo->pad = (HeldPad){ .stick = Vector2MoveTowards(before.stick, stick, STICK_SPEED * FLIGHT_STEP), .faster = Saturate(trigger), .slower = Saturate(-trigger),
                           .brake = Tap(demo, TAP_BRAKE, before.brake, wanted.brake) };
    return PressPad(&demo->pad, &before);
}

// The left thumb stays on the stick. The right one has the slider and the brake.
static void MoveThumbs(Demo *demo, const PilotInput *wanted, const Settings *settings, const Flight *flight) {
    Finger places[3];
    bool brake = PlaceFingers(places, wanted, settings, flight) == 3;
    // First the throttle, and then the brake.
    bool closed = flight->throttle < 0.02f && wanted->throttleChange <= 0.0f;
    brake = brake && (closed || fabsf(wanted->throttleChange) < (demo->braking ? 0.6f : 0.3f));
    float reach = STICK_SPEED * GetStickRadius(settings) * FLIGHT_STEP;
    bool landed = demo->fingerCount == 0, slid = demo->fingerCount == 2 && !demo->braking;
    if (Tap(demo, TAP_BRAKE, demo->braking, brake) != demo->braking) {
        demo->braking = !demo->braking;
        demo->travel = THUMB_TRAVEL;
    }
    demo->travel -= FLIGHT_STEP;
    demo->fingers[0] = (Finger){ places[0].id, landed ? places[0].position : Vector2MoveTowards(demo->fingers[0].position, places[0].position, reach) };
    demo->fingerCount = demo->travel > 0.0f ? 1 : 2;
    if (demo->fingerCount == 1) return;
    if (demo->braking) demo->fingers[1] = places[2];
    else demo->fingers[1] = (Finger){ places[1].id, slid ? Vector2MoveTowards(demo->fingers[1].position, places[1].position, reach) : places[1].position };
}

// What the pilot sees now, carried forward to the moment when the hands move.
static Flight LookAhead(const Demo *demo, const Flight *flight) {
    Flight ahead = *flight;
    ahead.position = Vector3Add(flight->position, Vector3Scale(flight->velocity, (float)REACTION_STEPS * FLIGHT_STEP));
    float rate = CanHover(flight->id) ? 0.55f : 0.45f;
    for (int i = 0; i < REACTION_STEPS; i++) ahead.throttle += demo->plans[i].throttleChange * rate * FLIGHT_STEP;
    ahead.throttle = ClampF(ahead.throttle, flight->assisted && CanHover(flight->id) ? -0.25f : 0.0f, 1.0f);
    return ahead;
}

PilotInput StepDemo(Demo *demo, const Settings *settings, const Mission *mission, const World *world, const Flight *flight) {
    InputDevice device = demo->device;
    PilotInput pilot;
    Flight ahead = LookAhead(demo, flight);
    PilotInput *plan = &demo->plans[demo->step % REACTION_STEPS], wanted = demo->step < REACTION_STEPS ? (PilotInput){ .throttleSet = -1.0f } : *plan;
    *plan = FlyAutopilot(&demo->pilot, mission, world, &ahead);
    demo->step++;
    if (device == DEVICE_KEYBOARD && !CanHover(flight->id) && !flight->onGround) {
        // Taps bring the nose down less than a steady stick, so a pilot with keys
        // looks at the aircraft and insists, above all on the way to a runway. The
        // heaviest ones would come down too hard, unless they glide.
        TaskType task = mission->current < mission->taskCount ? mission->level->tasks[mission->current].type : TASK_GATE;
        bool landing = task == TASK_LAND || task == TASK_TOUCH, arriving = landing && (flight->spec->mass < 100000.0f || flight->engineFailed);
        float insist = arriving || (landing && demo->pilot.style >= QUICK_STYLES) ? insistence[demo->pilot.style] : 2.0f;
        // A deck has no room to level off, so there the pilot also looks at how fast the nose moves.
        // Without this, each tap comes late and the nose swings up and down until the wheels touch.
        bool deck = arriving && mission->targetObjects[mission->current] >= 0 && world->objects[mission->targetObjects[mission->current]].type == OBJECT_CARRIER;
        float swing = deck ? flight->rates.x * 0.5f : 0.0f;
        float now = GetClimbStick(flight, atan2f(flight->velocity.y, hypotf(flight->velocity.x, flight->velocity.z)) + swing);
        wanted.pitch = ClampF(wanted.pitch * insist - now * (insist - 1.0f), -1.0f, 1.0f);
    }
    // What the hands must do so that the settings of the player turn it into this.
    wanted.roll = ClampF(wanted.roll / settings->sensitivity, -1.0f, 1.0f);
    wanted.pitch = ClampF(wanted.pitch / settings->sensitivity, -1.0f, 1.0f) * (settings->invertPitch ? -1.0f : 1.0f);
    if (device == DEVICE_TOUCH) {
        MoveThumbs(demo, &wanted, settings, flight);
        pilot = UpdateTouch(demo->fingers, demo->fingerCount, settings, flight, (Vector2){ 0 }).pilot;
    } else {
        pilot = device == DEVICE_GAMEPAD ? HoldPad(demo, wanted) : HoldKeys(demo, wanted, settings->sensitivity, flight->spec->engine == ENGINE_ROTOR);
    }
    TunePilot(&pilot, settings);
    return pilot;
}

void ResetDemo(Demo *demo) {
    *demo = (Demo){ .device = demo->device, .pilot.style = demo->pilot.style };
    ResetTouch();
}

// Each second of penalty weighs more than any time.
static float GetCost(const Mission *mission) { return GetMissionTime(mission) + mission->penalty * LONGEST_FLIGHT; }

bool RehearseDemo(Demo *demo, InputDevice device, const Settings *settings, Mission *mission, World *world, Flight *flight, AircraftId aircraft) {
    int best = 0;
    float bestCost = INFINITY;
    bool perfect = false, clean = false;
    // Without a penalty first, and then as fast as possible. The careful styles are slower, so they are only for the rest.
    for (int style = 0; style < AUTOPILOT_STYLES && !perfect && !(clean && style >= QUICK_STYLES); style++) {
        RestartMission(mission, world, flight, aircraft, true);
        mission->state = MISSION_RUNNING;
        *demo = (Demo){ .device = device, .pilot.style = style };
        ResetTouch();
        // Without waiting for the end of a flight that is already worse than the best one.
        for (int step = 0; mission->state == MISSION_RUNNING && mission->time < LONGEST_FLIGHT && GetCost(mission) < bestCost; step++) {
            StepMission(mission, world, flight, StepDemo(demo, settings, mission, world, flight));
            if (step % 32 == 0) ShareTurn();
        }
        if (mission->state != MISSION_WON) continue;
        bool tidy = mission->penalty <= 0.0f;
        perfect = tidy && GetMedal(mission->level, GetMissionTime(mission)) == 0;
        float cost = GetCost(mission);
        if (cost < bestCost) { bestCost = cost; best = style; }
        clean = clean || tidy;
    }
    RestartMission(mission, world, flight, aircraft, true);
    demo->pilot.style = best;
    ResetDemo(demo);
    return perfect;
}

// --- Drawing ---------------------------------------------------------------

static void DrawKey(float x, float y, float width, const char *key, const char *action, bool down) {
    const float height = 40.0f;
    if (down) y += 2.0f;            // A pressed key goes in.
    FillRound((Rectangle){ x, y, width, height }, 8.0f, down ? COLOR_ACCENT : WithAlpha(COLOR_RAISED, 0.92f));
    DrawLabel(key, x + width * 0.5f, y + 4.0f, 17.0f, down ? COLOR_INK : COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
    DrawLabel(action, x + width * 0.5f, y + 24.0f, 12.0f, down ? COLOR_INK : COLOR_MUTED, WEIGHT_REGULAR, ALIGN_CENTER);
}

// Only the keys that this flight needs, in the places that they have on a keyboard.
static void DrawKeyboard(float x, float bottom, const HeldKeys *keys, bool inverted) {
    const float key = 58.0f, gap = 5.0f, step = key + gap, rise = 45.0f;
    float y = bottom - rise * 3.0f;
    FillRound((Rectangle){ x - 10.0f, y - 10.0f, step * 4.0f + 15.0f, rise * 3.0f + 15.0f }, 14.0f, WithAlpha(COLOR_INK, 0.62f));
    DrawKey(x + step, y, key, "W", "Faster", keys->faster);
    DrawKey(x, y + rise, key, "A", "Left", keys->left);
    DrawKey(x + step, y + rise, key, "S", "Slower", keys->slower);
    DrawKey(x + step * 2.0f, y + rise, key, "D", "Right", keys->right);
    DrawKey(x + step * 3.0f, y + rise, key, "B", "Brake", keys->brake);
    DrawKey(x, y + rise * 2.0f, step + key - 20.0f, "Shift", inverted ? "Climb" : "Dive", keys->dive);
    DrawKey(x + step * 2.0f - 20.0f, y + rise * 2.0f, step + key + 20.0f, "Space", inverted ? "Dive" : "Climb", keys->climb);
}

static void DrawTrigger(Vector2 middle, const char *name, const char *action, float value) {
    const float width = 78.0f, height = 24.0f;
    Rectangle area = { middle.x - width * 0.5f, middle.y - height * 0.5f, width, height };
    FillRound(area, 9.0f, COLOR_RAISED);
    if (value > 0.05f) FillRound((Rectangle){ area.x, area.y, fmaxf(width * value, 18.0f), height }, 9.0f, COLOR_ACCENT);
    DrawLabel(name, area.x + 8.0f, area.y + 5.0f, 12.0f, value > 0.2f ? COLOR_INK : COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(action, area.x + width - 8.0f, area.y + 5.0f, 12.0f, value > 0.7f ? COLOR_INK : COLOR_IVORY, WEIGHT_REGULAR, ALIGN_RIGHT);
}

// A smooth curve through the points of a table, from the first to the last.
static Vector2 FollowCurve(const Vector2 *points, int count, float t) {
    int i = (int)ClampF(t * (float)(count - 1), 0.0f, (float)(count - 2));
    Vector2 before = points[i > 0 ? i - 1 : 0], after = points[i + 2 < count ? i + 2 : count - 1];
    return GetSplinePointCatmullRom(before, points[i], points[i + 1], after, t * (float)(count - 1) - (float)i);
}

// The right half of the shell, from the middle to the tip of the grip, above and below. The left half mirrors it.
// It has the proportions of a real gamepad for Xbox, 153 x 102 mm, at 1.4 units for each millimeter.
static const Vector2 shellAbove[] = { { 0, 1 }, { 32, 1 }, { 60, 4 }, { 79, 15 }, { 91, 39 }, { 100, 68 }, { 106, 97 }, { 105, 120 }, { 99, 136 }, { 88, 142 } };
static const Vector2 shellBelow[] = { { 0, 97 }, { 26, 97 }, { 44, 99 }, { 56, 108 }, { 66, 124 }, { 76, 138 }, { 88, 142 } };

static void DrawShell(Vector2 origin) {
    enum { STEPS = 40 };
    for (int pass = 0; pass < 2; pass++) {
        for (int side = -1; side <= 1; side += 2) {
            Vector2 top = { 0 }, bottom = { 0 };
            for (int i = 0; i <= STEPS; i++) {
                float t = (float)i / (float)STEPS;
                Vector2 a = FollowCurve(shellAbove, COUNT_OF(shellAbove), t), b = FollowCurve(shellBelow, COUNT_OF(shellBelow), t);
                a = (Vector2){ origin.x + a.x * (float)side, origin.y + a.y };
                b = (Vector2){ origin.x + b.x * (float)side, origin.y + b.y };
                if (i > 0 && pass == 0) {
                    FillTriangle2(top, a, b, COLOR_PANEL);
                    FillTriangle2(top, b, bottom, COLOR_PANEL);
                } else if (i > 0) {
                    DrawStroke(top, a, 2.0f, COLOR_LINE);
                    DrawStroke(bottom, b, 2.0f, COLOR_LINE);
                }
                top = a;
                bottom = b;
            }
        }
    }
    // Over the joint of the two halves.
    DrawStroke((Vector2){ origin.x - 3.0f, origin.y + 1.0f }, (Vector2){ origin.x + 3.0f, origin.y + 1.0f }, 2.0f, COLOR_LINE);
    DrawStroke((Vector2){ origin.x - 3.0f, origin.y + 97.0f }, (Vector2){ origin.x + 3.0f, origin.y + 97.0f }, 2.0f, COLOR_LINE);
}

// The bumpers lie on the edge of the shell, from the middle to the shoulders.
static void DrawBumpers(Vector2 origin) {
    enum { STEPS = 10 };
    for (int side = -1; side <= 1; side += 2) {
        Vector2 last = { 0 };
        for (int i = 0; i <= STEPS; i++) {
            Vector2 at = FollowCurve(shellAbove, COUNT_OF(shellAbove), 0.09f + 0.30f * (float)i / (float)STEPS);
            at = (Vector2){ origin.x + at.x * (float)side, origin.y + at.y };
            if (i > 0) DrawStroke(last, at, 11.0f, COLOR_LINE);
            FillDot(at, 5.5f, COLOR_LINE);
            last = at;
        }
    }
}

static void DrawStick(Vector2 center, Vector2 lean) {
    bool moved = Vector2Length(lean) > 0.05f;
    FillDot(center, 19.0f, COLOR_INK);
    DrawArc(center, 19.0f, 0.0f, 360.0f, 1.5f, COLOR_LINE);
    Vector2 cap = Vector2Add(center, Vector2Scale(lean, 11.0f));
    FillDot(cap, 13.0f, moved ? COLOR_ACCENT : COLOR_RAISED);
    DrawArc(cap, 9.0f, 0.0f, 360.0f, 1.5f, moved ? COLOR_INK : COLOR_LINE);
}

// The sticks, the cross and the letters sit where players know them from the gamepads for Xbox.
static void DrawGamepad(float x, float bottom, const HeldPad *pad) {
    Vector2 o = { x + 107.0f, bottom - 143.0f };       // The middle of the top.
    DrawTrigger((Vector2){ o.x - 58.0f, o.y - 13.0f }, "LT", "Slower", pad->slower);
    DrawTrigger((Vector2){ o.x + 58.0f, o.y - 13.0f }, "RT", "Faster", pad->faster);
    DrawBumpers(o);
    DrawShell(o);
    // The stick on the left flies. The other one only looks around.
    DrawStick((Vector2){ o.x - 54.0f, o.y + 42.0f }, pad->stick);
    DrawStick((Vector2){ o.x + 27.0f, o.y + 74.0f }, (Vector2){ 0 });
    Vector2 cross = { o.x - 27.0f, o.y + 74.0f };
    FillDot(cross, 18.0f, COLOR_INK);
    FillRound((Rectangle){ cross.x - 5.0f, cross.y - 14.5f, 10.0f, 29.0f }, 2.5f, COLOR_RAISED);
    FillRound((Rectangle){ cross.x - 14.5f, cross.y - 5.0f, 29.0f, 10.0f }, 2.5f, COLOR_RAISED);
    // The big button near the top, the two small ones with their marks, and the one that shares a picture.
    FillDot((Vector2){ o.x, o.y + 20.0f }, 9.0f, COLOR_IVORY);
    FillDot((Vector2){ o.x - 16.0f, o.y + 42.0f }, 6.0f, COLOR_INK);
    DrawOutline((Rectangle){ o.x - 19.0f, o.y + 39.5f, 6.0f, 5.0f }, 1.0f, 1.0f, COLOR_MUTED);
    FillDot((Vector2){ o.x + 16.0f, o.y + 42.0f }, 6.0f, COLOR_INK);
    for (int i = -1; i <= 1; i++) DrawStroke((Vector2){ o.x + 13.0f, o.y + 42.0f + (float)i * 2.2f }, (Vector2){ o.x + 19.0f, o.y + 42.0f + (float)i * 2.2f }, 1.0f, COLOR_MUTED);
    FillRound((Rectangle){ o.x - 5.0f, o.y + 49.0f, 10.0f, 5.0f }, 2.5f, COLOR_INK);
    // The four letters. B brakes.
    static const struct { const char *letter; Vector2 place; const Color *color; } buttons[] = {
        { "A", { 0, 16 }, &COLOR_GREEN }, { "B", { 16, 0 }, &COLOR_RED }, { "X", { -16, 0 }, &COLOR_ACCENT }, { "Y", { 0, -16 }, &COLOR_GOLD } };
    Vector2 middle = { o.x + 54.0f, o.y + 42.0f };
    for (int i = 0; i < COUNT_OF(buttons); i++) {
        Vector2 at = Vector2Add(middle, buttons[i].place);
        bool down = i == 1 && pad->brake;
        FillDot(at, 9.0f, down ? *buttons[i].color : COLOR_INK);
        DrawLabel(buttons[i].letter, at.x, at.y - 6.5f, 13.0f, down ? COLOR_IVORY : *buttons[i].color, WEIGHT_BOLD, ALIGN_CENTER);
    }
    // What this flight uses, on the grips.
    DrawLabel("Fly", o.x - 80.0f, o.y + 94.0f, 13.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_CENTER);
    DrawLabel("Brake", o.x + 80.0f, o.y + 94.0f, 13.0f, pad->brake ? COLOR_ACCENT : COLOR_IVORY, WEIGHT_REGULAR, ALIGN_CENTER);
}

void DrawDemoControls(const Demo *demo, const Settings *settings) {
    Rectangle area = GetCanvasArea();
    if (demo->device == DEVICE_KEYBOARD) DrawKeyboard(area.x + 24.0f, area.y + area.height - 24.0f, &demo->keys, settings->invertPitch);
    if (demo->device == DEVICE_GAMEPAD) DrawGamepad(area.x + 14.0f, area.y + area.height - 10.0f, &demo->pad);
}
