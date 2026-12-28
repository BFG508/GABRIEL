#include "hud.h"

#include <math.h>
#include <stdio.h>

#include "canvas.h"

static char message[96];
static Color messageColor;
static float messageTime;
static const float messageLength = 1.9f;

// --- Text helpers ----------------------------------------------------------

const char *FormatTime(float seconds) {
    if (seconds < 0.0f) seconds = 0.0f;
    int hundredths = (int)(seconds * 100.0f + 0.5f);
    return TextFormat("%02d:%02d.%02d", hundredths / 6000, hundredths / 100 % 60, hundredths % 100);
}

float ConvertSpeed(float metersPerSecond, int units) { return metersPerSecond * (units == UNITS_AVIATION ? 1.94384f : 3.6f); }
float ConvertAltitude(float meters, int units) { return meters * (units == UNITS_AVIATION ? 3.28084f : 1.0f); }

const char *FormatDistance(float meters, int units) {
    if (units == UNITS_AVIATION) return meters < 926.0f ? TextFormat("%d ft", (int)(meters * 3.28084f / 10.0f) * 10) : TextFormat("%.1f NM", (double)(meters / 1852.0f));
    return meters < 1000.0f ? TextFormat("%d m", (int)(meters / 10.0f) * 10) : TextFormat("%.1f km", (double)(meters / 1000.0f));
}

void ShowMessage(const char *text, Color color) {
    snprintf(message, sizeof(message), "%s", text);
    messageColor = color;
    messageTime = messageLength;
}

static float frameTime;             // Seconds since the last image.

void UpdateMessages(float dt) {
    frameTime = dt;
    messageTime = fmaxf(messageTime - dt, 0.0f);
}
void ClearMessages(void) { messageTime = 0.0f; }

// --- Instruments -----------------------------------------------------------

// A vertical tape with a moving scale, on its own panel. `side` is -1 when the numbers go to the left of the line.
static void DrawTape(Rectangle area, float value, float minor, int majorEvery, float unitsPerPixel, float side, const char *title, const char *unit, const char *note, const char *noteValue, bool alert) {
    float left = side < 0.0f ? area.x - 10.0f : area.x - 32.0f, right = left + 112.0f;
    FillRound((Rectangle){ left, area.y - 30.0f, 112.0f, area.height + 58.0f }, 14.0f, WithAlpha(COLOR_INK, 0.55f));
    DrawLabel(title, left + 12.0f, area.y - 23.0f, 14.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(unit, right - 12.0f, area.y - 23.0f, 14.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_RIGHT);
    DrawLabel(note, left + 12.0f, area.y + area.height + 6.0f, 14.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_LEFT);
    DrawLabel(noteValue, right - 12.0f, area.y + area.height + 6.0f, 14.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_RIGHT);
    float edge = side < 0.0f ? area.x + area.width : area.x, middle = area.y + area.height * 0.5f;
    DrawStroke((Vector2){ edge, area.y }, (Vector2){ edge, area.y + area.height }, 1.5f, WithAlpha(COLOR_IVORY, 0.7f));
    int first = (int)ceilf((value - area.height * 0.5f * unitsPerPixel) / minor), last = (int)floorf((value + area.height * 0.5f * unitsPerPixel) / minor);
    for (int i = first; i <= last; i++) {
        if (i < 0 && side < 0.0f) continue;        // Speed is never negative.
        float y = middle - ((float)i * minor - value) / unitsPerPixel;
        float fade = Saturate(fminf(y - area.y, area.y + area.height - y) / 22.0f);
        bool major = i % majorEvery == 0;
        DrawStroke((Vector2){ edge, y }, (Vector2){ edge + side * (major ? 12.0f : 6.0f), y }, 1.5f, WithAlpha(COLOR_IVORY, 0.75f * fade));
        if (major && fabsf(y - middle) > 20.0f) DrawLabel(TextFormat("%d", (int)roundf((float)i * minor)), edge + side * 18.0f, y - 7.0f, 14.0f, WithAlpha(COLOR_IVORY, 0.85f * fade), WEIGHT_REGULAR, side < 0.0f ? ALIGN_RIGHT : ALIGN_LEFT);
    }
    Rectangle box = { side < 0.0f ? edge - 76.0f : edge + 4.0f, middle - 16.0f, 72.0f, 32.0f };
    FillRound(box, 7.0f, alert ? COLOR_RED : WithAlpha(COLOR_INK, 0.92f));
    float size = fabsf(value) < 9999.5f ? 22.0f : 18.0f;     // Five digits need the whole box.
    DrawLabel(TextFormat("%d", (int)roundf(value)), box.x + box.width * 0.5f, middle - size * 0.5f, size, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
}

static void DrawHeading(float centerX, float y, float heading, float bearing, bool hasTarget) {
    const float width = 300.0f, perDegree = 3.0f;
    FillGradientH((Rectangle){ centerX - width * 0.5f, y, width * 0.5f, 30.0f }, WithAlpha(COLOR_INK, 0.0f), WithAlpha(COLOR_INK, 0.6f));
    FillGradientH((Rectangle){ centerX, y, width * 0.5f, 30.0f }, WithAlpha(COLOR_INK, 0.6f), WithAlpha(COLOR_INK, 0.0f));
    float degrees = heading * RAD2DEG;
    if (degrees < 0.0f) degrees += 360.0f;
    int start = (int)ceilf((degrees - width * 0.5f / perDegree) / 10.0f), end = (int)floorf((degrees + width * 0.5f / perDegree) / 10.0f);
    for (int i = start; i <= end; i++) {
        float offset = ((float)i * 10.0f - degrees) * perDegree, fade = Saturate((width * 0.5f - fabsf(offset)) / 40.0f);
        int shown = ((i * 10) % 360 + 360) % 360;
        if (shown % 30 != 0) { DrawStroke((Vector2){ centerX + offset, y + 20.0f }, (Vector2){ centerX + offset, y + 27.0f }, 1.5f, WithAlpha(COLOR_IVORY, 0.6f * fade)); continue; }
        const char *label = shown == 0 ? "N" : shown == 90 ? "E" : shown == 180 ? "S" : shown == 270 ? "W" : TextFormat("%d", shown / 10);
        DrawLabel(label, centerX + offset, y + 8.0f, 16.0f, WithAlpha(shown % 90 == 0 ? COLOR_ORANGE : COLOR_IVORY, fade), WEIGHT_BOLD, ALIGN_CENTER);
    }
    FillTriangle2((Vector2){ centerX - 6.0f, y - 1.0f }, (Vector2){ centerX + 6.0f, y - 1.0f }, (Vector2){ centerX, y + 7.0f }, COLOR_IVORY);
    if (hasTarget) {
        float offset = ClampF(WrapAngle(bearing - heading) * RAD2DEG * perDegree, -width * 0.5f + 8.0f, width * 0.5f - 8.0f);
        FillTriangle2((Vector2){ centerX + offset - 6.0f, y + 36.0f }, (Vector2){ centerX + offset + 6.0f, y + 36.0f }, (Vector2){ centerX + offset, y + 28.0f }, COLOR_GOLD);
    }
}

static void DrawHorizon(Vector2 center, float radius, const Flight *flight) {
    float bank = flight->bank, pitch = ClampF(flight->pitch * RAD2DEG, -40.0f, 40.0f) / 40.0f * radius;
    FillDot(center, radius + 3.0f, WithAlpha(COLOR_INK, 0.9f));
    // Ground and sky, as thin horizontal slices of the disc in its own rotated frame.
    Vector2 right = { cosf(-bank), sinf(-bank) }, down = { -right.y, right.x };
    const int slices = 40;
    for (int i = 0; i < slices; i++) {
        float t = ((float)i + 0.5f) / (float)slices * 2.0f - 1.0f, half = sqrtf(1.0f - t * t) * radius, thick = 2.0f * radius / (float)slices + 0.7f;
        Vector2 middle = Vector2Add(center, Vector2Scale(down, t * radius));
        Color color = t * radius < pitch ? (Color){ 74, 140, 190, 255 } : (Color){ 134, 96, 64, 255 };
        DrawStroke(Vector2Subtract(middle, Vector2Scale(right, half)), Vector2Add(middle, Vector2Scale(right, half)), thick, color);
    }
    DrawArc(center, radius + 1.0f, 0.0f, 360.0f, 3.0f, COLOR_INK);      // Covers the steps of the slices.
    for (int step = -2; step <= 2; step++) {
        float y = pitch - (float)step * radius * 0.375f, width = step == 0 ? radius * 0.92f : radius * 0.28f;
        if (fabsf(y) > radius * 0.8f) continue;
        if (step == 0) width = sqrtf(fmaxf(radius * radius - y * y, 0.0f));
        Vector2 middle = Vector2Add(center, Vector2Scale(down, y));
        DrawStroke(Vector2Subtract(middle, Vector2Scale(right, width)), Vector2Add(middle, Vector2Scale(right, width)), step == 0 ? 1.8f : 1.2f, WithAlpha(COLOR_IVORY, 0.9f));
    }
    DrawStroke((Vector2){ center.x - radius * 0.55f, center.y }, (Vector2){ center.x - radius * 0.2f, center.y }, 3.0f, COLOR_ORANGE);
    DrawStroke((Vector2){ center.x + radius * 0.2f, center.y }, (Vector2){ center.x + radius * 0.55f, center.y }, 3.0f, COLOR_ORANGE);
    FillDot(center, 2.5f, COLOR_ORANGE);
    // Slip ball.
    float slip = ClampF(flight->sideslip * 3.0f, -1.0f, 1.0f);
    FillRound((Rectangle){ center.x - 24.0f, center.y + radius + 7.0f, 48.0f, 9.0f }, 4.5f, WithAlpha(COLOR_INK, 0.8f));
    FillDot((Vector2){ center.x + slip * 18.0f, center.y + radius + 11.5f }, 4.0f, COLOR_IVORY);
}

static float DrawChip(float x, float y, const char *text, bool lit, Color color) {
    float width = MeasureLabel(text, 13.0f, WEIGHT_BOLD) + 18.0f;
    FillRound((Rectangle){ x, y, width, 22.0f }, 11.0f, lit ? color : WithAlpha(COLOR_INK, 0.55f));
    DrawLabel(text, x + width * 0.5f, y + 4.5f, 13.0f, lit ? COLOR_INK : WithAlpha(COLOR_IVORY, 0.55f), WEIGHT_BOLD, ALIGN_CENTER);
    return x + width + 6.0f;
}

static void DrawPower(float x, float y, float height, const Flight *flight) {
    float low = flight->assisted && CanHover(flight->id) ? -0.25f : 0.0f;
    float wanted = Saturate((flight->throttle - low) / (1.0f - low)), actual = Saturate(flight->power);
    FillRound((Rectangle){ x, y, 10.0f, height }, 5.0f, WithAlpha(COLOR_INK, 0.6f));
    FillRound((Rectangle){ x + 2.0f, y + 2.0f + (height - 4.0f) * (1.0f - actual), 6.0f, (height - 4.0f) * actual }, 3.0f, flight->engineFailed ? COLOR_RED : COLOR_ACCENT);
    float mark = y + (height - 4.0f) * (1.0f - wanted) + 2.0f;
    FillRound((Rectangle){ x - 4.0f, mark - 1.5f, 18.0f, 3.0f }, 1.5f, COLOR_IVORY);
}

// --- Navigation ------------------------------------------------------------

static bool GetTarget(const Mission *mission, Vector3 *target) {
    if (mission->current >= mission->taskCount || mission->state == MISSION_WON || mission->state == MISSION_LOST) return false;
    if (!HasTarget(&mission->level->tasks[mission->current])) return false;
    *target = mission->targets[mission->current];
    return true;
}

static void DrawTargetMarker(const HudView *view, Vector3 target) {
    Vector2 size = GetCanvasSize();
    Rectangle area = GetCanvasArea();
    float distance = Vector3Distance(view->flight->position, target);
    Vector3 forward = Vector3Normalize(Vector3Subtract(view->camera.target, view->camera.position)), to = Vector3Subtract(target, view->camera.position);
    bool ahead = Vector3DotProduct(forward, to) > 1.0f;
    Vector2 p = ScreenToCanvas(GetWorldToScreen(target, view->camera));
    float left = area.x + 120.0f, right = area.x + area.width - 120.0f, top = area.y + 84.0f, bottom = area.y + area.height - 110.0f;
    bool visible = ahead && p.x > left && p.x < right && p.y > top && p.y < bottom;
    const char *label = FormatDistance(distance, view->settings->units);
    if (visible) {
        const Task *task = &view->mission->level->tasks[view->mission->current];
        // Close to a ring the ring itself is the best guide.
        float alpha = task->type == TASK_RING ? SmoothStep(140.0f, 420.0f, distance) : SmoothStep(30.0f, 120.0f, distance);
        Color color = WithAlpha(COLOR_GOLD, alpha);
        const float r = 13.0f;
        Vector2 d[4] = { { p.x, p.y - r }, { p.x + r, p.y }, { p.x, p.y + r }, { p.x - r, p.y } };
        for (int i = 0; i < 4; i++) DrawStroke(d[i], d[(i + 1) % 4], 2.2f, color);
        DrawLabel(label, p.x, p.y - 34.0f, 15.0f, color, WEIGHT_BOLD, ALIGN_CENTER);
        return;
    }
    // Off screen: an arrow on an ellipse around the center.
    Vector3 side = Vector3Normalize(Vector3CrossProduct(forward, view->camera.up)), up = Vector3CrossProduct(side, forward);
    Vector2 direction = { Vector3DotProduct(to, side), -Vector3DotProduct(to, up) };
    if (Vector2Length(direction) < 0.01f) direction = (Vector2){ 0.0f, 1.0f };
    direction = Vector2Normalize(direction);
    Vector2 middle = { size.x * 0.5f, (top + bottom) * 0.5f }, at = { middle.x + direction.x * (right - left) * 0.34f, middle.y + direction.y * (bottom - top) * 0.44f };
    Vector2 normal = { -direction.y, direction.x };
    Vector2 tip = Vector2Add(at, Vector2Scale(direction, 17.0f)), back = Vector2Subtract(at, Vector2Scale(direction, 7.0f));
    FillTriangle2(tip, Vector2Add(back, Vector2Scale(normal, 13.0f)), Vector2Subtract(back, Vector2Scale(normal, 13.0f)), COLOR_GOLD);
    DrawLabel(label, at.x - direction.x * 34.0f, at.y - direction.y * 26.0f - 8.0f, 15.0f, COLOR_GOLD, WEIGHT_BOLD, ALIGN_CENTER);
}

static void DrawMinimap(const HudView *view, Vector2 center, float radius) {
    const Flight *flight = view->flight;
    const Mission *mission = view->mission;
    const World *world = view->world;
    Vector3 target = { 0 };
    bool hasTarget = GetTarget(mission, &target);
    float distance = hasTarget ? Vector2Distance((Vector2){ target.x, target.z }, (Vector2){ flight->position.x, flight->position.z }) : 0.0f;
    static float range = 2500.0f;       // Zooms to keep the target in sight.
    float wanted = hasTarget ? ClampF(distance * 1.35f, 900.0f, 7000.0f) : 5000.0f;
    range = Damp(range, wanted, 1.8f, frameTime);
    float zoom = radius / range, c = cosf(-flight->heading), s = sinf(-flight->heading);
    FillDot(center, radius + 2.0f, WithAlpha(COLOR_INK, 0.62f));
    DrawArc(center, radius, 0.0f, 360.0f, 1.5f, WithAlpha(COLOR_IVORY, 0.4f));
    #define MAP_POINT(wx, wz) ((Vector2){ center.x + (((wx) - flight->position.x) * c - ((wz) - flight->position.z) * s) * zoom, center.y + (((wx) - flight->position.x) * s + ((wz) - flight->position.z) * c) * zoom })
    for (int i = 0; i < world->objectCount; i++) {
        const WorldObject *object = &world->objects[i];
        if (object->type != OBJECT_RUNWAY && object->type != OBJECT_CARRIER && object->type != OBJECT_FRIGATE && object->type != OBJECT_HELIPAD && object->type != OBJECT_HOSPITAL) continue;
        float half = object->type == OBJECT_RUNWAY ? object->length * 0.5f : 60.0f;
        Vector3 a = ObjectToWorld(object, (Vector3){ 0, 0, -half }), b = ObjectToWorld(object, (Vector3){ 0, 0, half });
        Vector2 pa = MAP_POINT(a.x, a.z), pb = MAP_POINT(b.x, b.z);
        if (Vector2Distance(pa, center) > radius || Vector2Distance(pb, center) > radius) continue;
        DrawStroke(pa, pb, object->type == OBJECT_RUNWAY ? 3.0f : 5.0f, WithAlpha(COLOR_IVORY, 0.65f));
    }
    for (int i = 0; i < MAX_RADARS; i++) {
        const Radar *radar = &mission->level->radars[i];
        if (radar->radius <= 0.0f) continue;
        Vector2 at = MAP_POINT(radar->x + GetLevelPathOffset(mission->level, radar->z), radar->z);
        for (int k = 0; k < 24; k++) {      // Only the part of the circle inside the map.
            float a0 = (float)k / 24.0f * 2.0f * PI, a1 = (float)(k + 1) / 24.0f * 2.0f * PI, r = radar->radius * zoom;
            Vector2 pa = { at.x + cosf(a0) * r, at.y + sinf(a0) * r }, pb = { at.x + cosf(a1) * r, at.y + sinf(a1) * r };
            if (Vector2Distance(pa, center) < radius && Vector2Distance(pb, center) < radius) DrawStroke(pa, pb, 1.8f, COLOR_RED);
        }
    }
    for (int i = mission->taskCount - 1; hasTarget && i >= mission->current; i--) {
        Vector2 at = MAP_POINT(mission->targets[i].x, mission->targets[i].z), d = Vector2Subtract(at, center);
        bool next = i == mission->current;
        if (Vector2Length(d) > radius - 5.0f) {
            if (!next) continue;
            at = Vector2Add(center, Vector2Scale(Vector2Normalize(d), radius - 5.0f));
        }
        FillDot(at, next ? 5.0f : 3.0f, next ? COLOR_GOLD : WithAlpha(COLOR_SILVER, 0.7f));
    }
    #undef MAP_POINT
    FillTriangle2((Vector2){ center.x, center.y - 8.0f }, (Vector2){ center.x - 6.0f, center.y + 6.0f }, (Vector2){ center.x + 6.0f, center.y + 6.0f }, COLOR_ORANGE);
}

// --- Warnings --------------------------------------------------------------

static bool IsTerrainAhead(const Flight *flight, const World *world) {
    if (flight->onGround || flight->airspeed < 25.0f || flight->gear > 0.5f) return false;
    for (float t = 1.0f; t <= 4.0f; t += 0.5f) {
        Vector3 p = Vector3Add(flight->position, Vector3Scale(flight->velocity, t));
        if (p.y < fmaxf(GetTerrainHeight(world, p.x, p.z), world->waterLevel) + 4.0f) return true;
    }
    return false;
}

static void DrawWarning(const HudView *view, float y) {
    const Flight *flight = view->flight;
    const LevelDef *level = view->mission->level;
    const char *text = NULL;
    Color color = COLOR_RED;
    float height = flight->position.y - fmaxf(GetTerrainHeight(view->world, flight->position.x, flight->position.z), view->world->waterLevel);
    if (!CanHover(flight->id) && !flight->onGround && flight->stall > 0.25f) text = "STALL";
    else if (view->mission->exposed) text = "RADAR CONTACT";
    else if (IsTerrainAhead(flight, view->world)) text = "PULL UP";
    else if (level->ceiling > 0.0f && height > level->ceiling * 0.82f) { text = "TOO HIGH"; color = COLOR_GOLD; }
    else if (flight->engineFailed && !flight->onGround) { text = "ENGINE OUT"; color = COLOR_GOLD; }
    if (text == NULL) return;
    float width = MeasureLabel(text, 22.0f, WEIGHT_BOLD) + 40.0f, x = GetCanvasSize().x * 0.5f;
    FillRound((Rectangle){ x - width * 0.5f, y, width, 36.0f }, 18.0f, color);
    DrawLabel(text, x, y + 7.0f, 22.0f, COLOR_INK, WEIGHT_BOLD, ALIGN_CENTER);
}

// --- The whole display -----------------------------------------------------

static void DrawMissionPanel(const HudView *view, Rectangle area) {
    const Mission *mission = view->mission;
    float x = area.x + 20.0f, y = area.y + 16.0f;
    float left = GetTimeLeft(mission);
    bool stealth = mission->level->radars[0].radius > 0.0f || mission->detection > 0.0f;
    FillRound((Rectangle){ x - 12.0f, y - 8.0f, 248.0f, 72.0f + (left >= 0.0f ? 24.0f : 0.0f) + (stealth ? 22.0f : 0.0f) }, 14.0f, WithAlpha(COLOR_INK, 0.55f));
    DrawLabel(FormatTime(GetMissionTime(mission)), x, y, 32.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    if (mission->penalty > 0.0f) DrawLabel(TextFormat("+%d s", (int)mission->penalty), x + MeasureLabel("00:00.00", 32.0f, WEIGHT_BOLD) + 12.0f, y + 12.0f, 16.0f, COLOR_RED, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(mission->level->name, x, y + 38.0f, 16.0f, WithAlpha(COLOR_IVORY, 0.8f), WEIGHT_REGULAR, ALIGN_LEFT);
    if (left >= 0.0f) DrawLabel(TextFormat("Time Left %s", FormatTime(left)), x, y + 62.0f, 16.0f, left < 20.0f ? COLOR_RED : COLOR_GOLD, WEIGHT_BOLD, ALIGN_LEFT);
    if (stealth) {
        float w = 150.0f, yy = y + (left >= 0.0f ? 86.0f : 62.0f);
        DrawLabel("Detection", x, yy, 14.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_LEFT);
        FillRound((Rectangle){ x + 72.0f, yy + 4.0f, w, 7.0f }, 3.5f, COLOR_LINE);
        if (mission->detection > 0.01f) FillRound((Rectangle){ x + 72.0f, yy + 4.0f, w * mission->detection, 7.0f }, 3.5f, COLOR_RED);
    }
}

void DrawHud(const HudView *view) {
    const Flight *flight = view->flight;
    const Mission *mission = view->mission;
    Vector2 size = GetCanvasSize();
    Rectangle area = GetCanvasArea();
    float centerX = size.x * 0.5f, middleY = area.y + area.height * 0.5f;
    int units = view->settings->units;
    Vector3 target = { 0 };
    bool hasTarget = GetTarget(mission, &target);

    if (hasTarget) DrawTargetMarker(view, target);
    DrawMissionPanel(view, area);
    float bearing = atan2f(target.x - flight->position.x, -(target.z - flight->position.z));
    DrawHeading(centerX, area.y + 12.0f, flight->heading, bearing, hasTarget);
    if (mission->state == MISSION_RUNNING) {
        const char *task = GetTaskText(mission);
        float width = MeasureLabel(task, 17.0f, WEIGHT_BOLD) + 28.0f;
        FillRound((Rectangle){ centerX - width * 0.5f, area.y + 54.0f, width, 27.0f }, 13.5f, WithAlpha(COLOR_INK, 0.6f));
        DrawLabel(task, centerX, area.y + 59.0f, 17.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
        if (mission->hold > 0.01f) {
            FillRound((Rectangle){ centerX - 90.0f, area.y + 88.0f, 180.0f, 8.0f }, 4.0f, WithAlpha(COLOR_INK, 0.7f));
            FillRound((Rectangle){ centerX - 90.0f, area.y + 88.0f, 180.0f * Saturate(mission->hold), 8.0f }, 4.0f, COLOR_GREEN);
        }
        DrawWarning(view, area.y + 106.0f);
    }

    // Tapes sit closer to the center on wide screens, so that the eyes travel less.
    float spread = fminf(area.width * 0.5f - 96.0f, 400.0f), tape = 210.0f;
    if (view->touch) {
        // Between the clock and the throttle. On a narrow screen the tape is shorter, or steps aside.
        float s = view->settings->touchSize, room = area.height - 262.0f * s - 180.0f;
        tape = 140.0f;
        if (spread + 86.0f > area.width * 0.5f - 82.0f * s && room < tape) {
            if (room >= 90.0f) tape = room;
            else spread = fminf(spread, area.width * 0.5f - 88.0f - 157.0f * s);
        }
        middleY = area.y + 144.0f + tape * 0.5f;
    }
    if (view->corner > 0.0f) {      // The virtual keys or the hints need the room below the speed.
        float room = area.height - view->corner - 40.0f;
        tape = fminf(tape, room - 172.0f);
        middleY = fminf(middleY, area.y + room - tape * 0.5f);
    }
    float speed = ConvertSpeed(flight->airspeed, units), altitude = ConvertAltitude(flight->altitude, units);
    bool slow = !CanHover(flight->id) && !flight->onGround && flight->stall > 0.1f;
    DrawTape((Rectangle){ centerX - spread - 70.0f, middleY - tape * 0.5f, 70.0f, tape }, speed, 10.0f, 5, 0.75f, -1.0f, "Speed", units == UNITS_AVIATION ? "kt" : "km/h", "Power", TextFormat("%d %%", (int)roundf(Saturate(flight->power) * 100.0f)), slow);
    // Below 300 m the height over the ground matters more than the altitude.
    bool low = flight->heightAboveGround < 300.0f && !flight->onGround;
    const char *ground = low ? TextFormat("%d", (int)roundf(ConvertAltitude(fmaxf(flight->heightAboveGround, 0.0f), units))) : "";
    float coarse = units == UNITS_AVIATION ? 4.0f : 1.0f;
    DrawTape((Rectangle){ centerX + spread, middleY - tape * 0.5f, 70.0f, tape }, altitude, 20.0f * coarse, 5, 1.5f * coarse, 1.0f, "Altitude", units == UNITS_AVIATION ? "ft" : "m", low ? "Ground" : "", ground, false);
    DrawPower(centerX - spread + 12.0f, middleY - tape * 0.5f, tape, flight);
    // Climb rate, as a bar that grows from the middle of the altitude tape.
    float climb = ClampF(flight->verticalSpeed / 20.0f, -1.0f, 1.0f) * tape * 0.5f, x = centerX + spread - 12.0f;
    FillRound((Rectangle){ x, middleY - tape * 0.5f, 5.0f, tape }, 2.5f, WithAlpha(COLOR_INK, 0.55f));
    FillRound((Rectangle){ x, climb > 0.0f ? middleY - climb : middleY, 5.0f, fabsf(climb) }, 2.5f, climb > 0.0f ? COLOR_SKY : COLOR_ORANGE);

    float radius = view->touch ? 40.0f : 48.0f, bottom = area.y + area.height;
    DrawHorizon((Vector2){ centerX, bottom - radius - (view->touch ? 28.0f : 58.0f) }, radius, flight);
    const char *chips[4];       // On a phone the buttons themselves show these states.
    bool lit[4];
    Color colors[4];
    int count = 0;
    if (!view->touch && flight->spec->retractableGear) { chips[count] = "GEAR"; lit[count] = flight->gearDown; colors[count++] = COLOR_GREEN; }
    if (!view->touch && flight->spec->hasFlaps) { chips[count] = "FLAPS"; lit[count] = flight->flapsDown; colors[count++] = COLOR_SKY; }
    if (!view->touch && !CanHover(flight->id)) { chips[count] = "BRAKE"; lit[count] = flight->onGround && flight->brakesOn; colors[count++] = COLOR_GOLD; }
    float total = -6.0f;
    for (int i = 0; i < count; i++) total += MeasureLabel(chips[i], 13.0f, WEIGHT_BOLD) + 24.0f;
    float at = centerX - total * 0.5f;
    for (int i = 0; i < count; i++) at = DrawChip(at, bottom - 32.0f, chips[i], lit[i], colors[i]);

    float mapRadius = view->touch ? 48.0f : 62.0f;
    DrawMinimap(view, view->touch ? (Vector2){ area.x + area.width - 190.0f * view->settings->touchSize - mapRadius, area.y + mapRadius + 12.0f } : (Vector2){ area.x + area.width - mapRadius - 20.0f, area.y + mapRadius + 18.0f }, mapRadius);

    if (messageTime > 0.0f) {
        float t = 1.0f - messageTime / messageLength, alpha = Saturate(t * 9.0f) * Saturate((1.0f - t) * 4.0f), rise = 14.0f * (1.0f - Saturate(t * 7.0f));
        float text = 34.0f, width = MeasureLabel(message, text, WEIGHT_BOLD) + 56.0f;
        FillRound((Rectangle){ centerX - width * 0.5f, area.y + area.height * 0.27f + rise, width, 54.0f }, 27.0f, WithAlpha(COLOR_INK, 0.6f * alpha));
        DrawLabel(message, centerX, area.y + area.height * 0.27f + 10.0f + rise, text, WithAlpha(messageColor, alpha), WEIGHT_BOLD, ALIGN_CENTER);
    }
}
