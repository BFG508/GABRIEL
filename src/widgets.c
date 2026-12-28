#include "widgets.h"

#include <math.h>
#include <string.h>

#include "audio.h"
#include "platform.h"

#define MAX_WIDGETS 128         // More than MAX_LEVELS: the mission screen has one for each mission.

typedef struct WidgetRow { Rectangle area; bool enabled, horizontal; } WidgetRow;

static MenuInput input;
static WidgetRow rows[MAX_WIDGETS];
// What each widget remembers to move smoothly. `fresh` ones start at rest.
typedef struct WidgetMotion { float glow, press, slide, value; bool fresh; } WidgetMotion;
static WidgetMotion motions[MAX_WIDGETS];
static Rectangle ring;              // The outline that travels from one widget to the next.
static bool ringFresh = true;
static int rowCount, focus, active = -1, currentScreen = -1;
static float frameTime, screenAge;
static Vector2 pressPoint;
static bool clipping, dragging;
static Rectangle clip;
static float *scrollValue, scrollLimit, scrollSpeed, scrollDebt;
static bool focusMoved;

void BeginWidgets(const MenuInput *menuInput, int screen, int firstFocus, float dt) {
    input = *menuInput;
    frameTime = dt;
    screenAge += dt;
    rowCount = 0;
    if (screen != currentScreen) {
        currentScreen = screen;
        focus = firstFocus;
        active = -1;
        focusMoved = true;
        memset(motions, 0, sizeof(motions));
        for (int i = 0; i < MAX_WIDGETS; i++) motions[i].fresh = true;
        ringFresh = true;
        screenAge = 0.0f;
        scrollDebt = scrollSpeed = 0.0f;
        input.pressed = input.released = input.down = false;
    }
    if (input.pressed) {
        pressPoint = input.pointer;
        dragging = false;
        active = -1;
    }
    if (input.down && Vector2Distance(pressPoint, input.pointer) > 14.0f) dragging = true;
}

int GetFocusIndex(void) { return focus; }

static Vector2 Center(Rectangle r) { return (Vector2){ r.x + r.width * 0.5f, r.y + r.height * 0.5f }; }

// Finds the closest widget in a direction, preferring those that line up.
static int FindNeighbor(int dx, int dy) {
    if (focus < 0 || focus >= rowCount) return 0;
    Vector2 from = Center(rows[focus].area);
    float bestScore = 1.0e9f;
    int best = -1;
    for (int pass = 0; pass < 2 && best < 0; pass++) {
        for (int i = 0; i < rowCount; i++) {
            if (i == focus || !rows[i].enabled) continue;
            Vector2 d = Vector2Subtract(Center(rows[i].area), from);
            float along = d.x * (float)dx + d.y * (float)dy, across = fabsf(d.x * (float)dy) + fabsf(d.y * (float)dx);
            if (pass == 0 && along <= 2.0f) continue;
            // Second pass: nothing that way, so wrap to the opposite side.
            if (pass == 1) {
                if (dx != 0 || along >= -2.0f) continue;
                along += 4000.0f;
            }
            float overlap = dx != 0 ? (rows[i].area.height + rows[focus].area.height) * 0.5f : (rows[i].area.width + rows[focus].area.width) * 0.5f;
            float score = along + fmaxf(across - overlap * 0.8f, 0.0f) * 3.0f + across * 0.3f;
            if (score < bestScore) { bestScore = score; best = i; }
        }
    }
    return best;
}

void EndWidgets(void) {
    int before = focus;
    if (rowCount > 0) {
        if (focus < 0 || focus >= rowCount) focus = 0;
        int dx = rows[focus].horizontal ? 0 : input.moveX, dy = input.moveY;
        if (dy != 0) dx = 0;
        if (dx != 0 || dy != 0) {
            int next = FindNeighbor(dx, dy);
            if (next >= 0) focus = next;
        }
    }
    if (before != focus) {
        focusMoved = true;
        PlaySoundEffect(SOUND_MOVE);
    } else {
        focusMoved = false;
    }
    if (!input.down) active = -1;
    // With the keyboard or a gamepad, an outline shows where the focus goes.
    if (input.pointerVisible || GetInputDevice() == DEVICE_TOUCH || rowCount == 0) { ringFresh = true; return; }
    Rectangle to = rows[focus].area;
    float t = ringFresh ? 1.0f : 1.0f - expf(-26.0f * frameTime);
    ring = (Rectangle){ Lerp(ring.x, to.x, t), Lerp(ring.y, to.y, t), Lerp(ring.width, to.width, t), Lerp(ring.height, to.height, t) };
    ringFresh = false;
    DrawOutline((Rectangle){ ring.x - 4.0f, ring.y - 4.0f, ring.width + 8.0f, ring.height + 8.0f }, 14.0f, 2.0f, WithAlpha(COLOR_IVORY, SmoothStep(0.05f, 0.25f, screenAge)));
}

WidgetState TouchArea(Rectangle area, bool enabled, bool takesHorizontal) {
    WidgetState state = { 0 };
    if (rowCount >= MAX_WIDGETS) return state;
    int index = rowCount++;
    rows[index] = (WidgetRow){ area, enabled, takesHorizontal };
    bool visible = !clipping || CheckCollisionPointRec(input.pointer, clip);
    bool inside = visible && CheckCollisionPointRec(input.pointer, area);
    if (enabled) {
        if (inside && input.pointerVisible && !dragging && focus != index && active < 0) {
            focus = index;
            PlaySoundEffect(SOUND_MOVE);
        }
        if (inside && input.pressed) { active = index; focus = index; }
        state.held = active == index && input.down && (!dragging || takesHorizontal);
        state.clicked = active == index && input.released && inside && !dragging;
    }
    state.focused = focus == index;
    state.reached = state.focused && !input.pointerVisible && GetInputDevice() != DEVICE_TOUCH;
    if (state.focused && enabled) {
        if (input.confirm) state.clicked = true;
        if (takesHorizontal) state.adjust = input.moveX;
        if (clipping && focusMoved && scrollValue != NULL && !input.pointerVisible) {      // Bring the focus into view.
            float top = area.y - clip.y - 10.0f, bottom = area.y + area.height - clip.y - clip.height + 10.0f;
            if (top < 0.0f) scrollDebt = top;
            else if (bottom > 0.0f) scrollDebt = bottom;
        }
    }
    WidgetMotion *motion = &motions[index];
    motion->glow = Damp(motion->glow, state.focused ? 1.0f : 0.0f, 22.0f, frameTime);
    if (state.clicked) motion->press = 1.0f;
    motion->press = state.held ? 1.0f : Damp(motion->press, 0.0f, 16.0f, frameTime);
    state.glow = motion->glow;
    state.press = motion->press;
    return state;
}

// --- Widgets ---------------------------------------------------------------

Rectangle GetPressedArea(Rectangle area, float press) {
    float inset = press * 3.0f;
    return (Rectangle){ area.x + inset, area.y + inset * 0.7f, area.width - inset * 2.0f, area.height - inset * 1.4f };
}

bool Button(Rectangle area, const char *label, ButtonStyle style, bool enabled) {
    WidgetState state = TouchArea(area, enabled, false);
    if (state.clicked) PlaySoundEffect(SOUND_CONFIRM);
    Rectangle r = GetPressedArea(area, state.press);
    Color fill = style == BUTTON_PRIMARY ? COLOR_ACTION : style == BUTTON_NORMAL ? MixColor(COLOR_RAISED, COLOR_IVORY, state.glow) : WithAlpha(COLOR_IVORY, state.glow * 0.14f);
    Color text = style == BUTTON_PRIMARY ? COLOR_INK : style == BUTTON_NORMAL ? MixColor(COLOR_IVORY, COLOR_INK, state.glow) : MixColor(COLOR_MUTED, COLOR_IVORY, state.glow);
    if (!enabled) { fill = WithAlpha(COLOR_RAISED, 0.5f); text = WithAlpha(COLOR_MUTED, 0.6f); }
    // The fill never changes its color, so a pointer over it shows as an outline.
    if (style == BUTTON_PRIMARY && enabled && input.pointerVisible && state.glow > 0.05f) DrawOutline((Rectangle){ r.x - 4.0f, r.y - 4.0f, r.width + 8.0f, r.height + 8.0f }, 14.0f, 2.0f, WithAlpha(COLOR_IVORY, state.glow));
    FillRound(r, 10.0f, fill);
    float size = fminf(20.0f, area.height * 0.46f), width = MeasureLabel(label, size, WEIGHT_BOLD);
    if (width > r.width - 16.0f) size *= (r.width - 16.0f) / width;
    DrawLabel(label, r.x + r.width * 0.5f, r.y + (r.height - size) * 0.5f, size, text, WEIGHT_BOLD, ALIGN_CENTER);
    return state.clicked;
}

static WidgetMotion *GetLastMotion(void) { return &motions[rowCount > 0 ? rowCount - 1 : 0]; }

static void DrawRowBack(Rectangle area, const char *label, float glow) {
    // The row lies on the panel of its group. Only the focused one is raised.
    if (glow > 0.02f) FillRound((Rectangle){ area.x + 4.0f, area.y + 2.0f, area.width - 8.0f, area.height - 4.0f }, 8.0f, WithAlpha(COLOR_RAISED, glow));
    DrawLabel(label, area.x + 16.0f, area.y + (area.height - 18.0f) * 0.5f, 18.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_LEFT);
}

bool Slider(Rectangle area, const char *label, float *value, float low, float high, float step, const char *shown) {
    WidgetState state = TouchArea(area, true, true);
    float before = *value;
    Rectangle track = { area.x + area.width * 0.48f, area.y + area.height * 0.5f - 3.0f, area.width * 0.52f - 92.0f, 6.0f };
    if (state.adjust != 0) *value = ClampF(roundf(*value / step) * step + step * (float)state.adjust, low, high);
    if (state.held && pressPoint.x > track.x - 16.0f) {
        float t = Saturate((input.pointer.x - track.x) / track.width);
        *value = ClampF(roundf(Lerp(low, high, t) / step) * step, low, high);
    }
    DrawRowBack(area, label, state.glow);
    WidgetMotion *motion = GetLastMotion();
    float wanted = (*value - low) / (high - low);
    motion->value = state.held || motion->fresh ? wanted : Damp(motion->value, wanted, 24.0f, frameTime);
    motion->fresh = false;
    float t = motion->value;
    FillRound(track, 3.0f, COLOR_LINE);
    FillRound((Rectangle){ track.x, track.y, track.width * t, track.height }, 3.0f, COLOR_ACCENT);
    FillDot((Vector2){ track.x + track.width * t, track.y + 3.0f }, 8.0f + state.glow * 2.0f, COLOR_IVORY);
    DrawLabel(shown, area.x + area.width - 16.0f, area.y + (area.height - 17.0f) * 0.5f, 17.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_RIGHT);
    return fabsf(*value - before) > 1.0e-5f;
}

static void DrawChevron(Vector2 at, float direction, Color color) {
    DrawStroke((Vector2){ at.x - 3.0f * direction, at.y - 6.0f }, (Vector2){ at.x + 3.0f * direction, at.y }, 2.4f, color);
    DrawStroke((Vector2){ at.x + 3.0f * direction, at.y }, (Vector2){ at.x - 3.0f * direction, at.y + 6.0f }, 2.4f, color);
}

bool Choice(Rectangle area, const char *label, const char *const *options, int count, int *value) {
    WidgetState state = TouchArea(area, true, true);
    int move = state.adjust;
    float left = area.x + area.width * 0.48f, right = area.x + area.width - 14.0f, middle = (left + right) * 0.5f;
    if (state.clicked) move = input.pointerVisible && input.released && input.pointer.x < middle - 40.0f && input.pointer.x > left - 20.0f ? -1 : 1;
    if (move != 0) {
        *value = (*value + move + count) % count;
        PlaySoundEffect(SOUND_MOVE);
        GetLastMotion()->slide = (float)move;
    }
    DrawRowBack(area, label, state.glow);
    float y = area.y + area.height * 0.5f;
    DrawChevron((Vector2){ left + 4.0f, y }, -1.0f, MixColor(COLOR_MUTED, COLOR_IVORY, state.glow));
    DrawChevron((Vector2){ right - 4.0f, y }, 1.0f, MixColor(COLOR_MUTED, COLOR_IVORY, state.glow));
    WidgetMotion *motion = GetLastMotion();         // The new value comes from the side of the arrow.
    motion->slide = Damp(motion->slide, 0.0f, 18.0f, frameTime);
    DrawLabel(options[*value >= 0 && *value < count ? *value : 0], middle + motion->slide * 22.0f, y - 9.0f, 18.0f, WithAlpha(COLOR_IVORY, 1.0f - fabsf(motion->slide)), WEIGHT_BOLD, ALIGN_CENTER);
    return move != 0;
}

bool Toggle(Rectangle area, const char *label, bool *value) {
    static const char *const names[2] = { "Off", "On" };
    int index = *value ? 1 : 0;
    bool changed = Choice(area, label, names, 2, &index);
    *value = index == 1;
    return changed;
}

// --- Scrolling -------------------------------------------------------------

float BeginScroll(Rectangle area, float contentHeight, float *scroll) {
    clipping = true;
    clip = area;
    scrollValue = scroll;
    scrollLimit = fmaxf(contentHeight - area.height, 0.0f);
    static Vector2 lastPointer;
    bool inside = CheckCollisionPointRec(pressPoint, area);
    if (input.down && dragging && inside) {
        float delta = lastPointer.y - input.pointer.y;
        *scroll += delta;
        scrollSpeed = frameTime > 0.0f ? delta / frameTime : 0.0f;
        scrollDebt = 0.0f;
    } else {
        *scroll += scrollSpeed * frameTime;         // Keeps gliding after a flick.
        scrollSpeed = Damp(scrollSpeed, 0.0f, 5.0f, frameTime);
    }
    lastPointer = input.pointer;
    if (CheckCollisionPointRec(input.pointer, area)) scrollDebt -= input.wheel * 84.0f;
    float move = scrollDebt * (1.0f - expf(-20.0f * frameTime));    // Wheels and arrows also glide.
    *scroll += move;
    scrollDebt -= move;
    *scroll = ClampF(*scroll, 0.0f, scrollLimit);
    BeginClip(area);
    return -*scroll;
}

void EndScroll(void) {
    EndClip();
    if (scrollLimit > 1.0f) {
        float share = clip.height / (clip.height + scrollLimit), height = clip.height * share;
        FillRound((Rectangle){ clip.x + clip.width - 4.0f, clip.y + (clip.height - height) * (*scrollValue / scrollLimit), 4.0f, height }, 2.0f, WithAlpha(COLOR_MUTED, 0.6f));
    }
    clipping = false;
    scrollValue = NULL;
}

// --- Decoration ------------------------------------------------------------

float GetRowHeight(void) { return IsPhone() || GetInputDevice() == DEVICE_TOUCH ? 64.0f : 44.0f; }
void DrawHairline(float x, float y, float width) { FillRect((Rectangle){ x, y, width, 1.0f }, WithAlpha(COLOR_IVORY, 0.09f)); }
void DrawPanel(Rectangle area, float opacity) { FillRound(area, 16.0f, WithAlpha(COLOR_INK, opacity)); }

void DrawKeyHint(float x, float y, const char *key, const char *action, float *nextX) {
    float width = fmaxf(MeasureLabel(key, 14.0f, WEIGHT_BOLD) + 14.0f, 24.0f);
    FillRound((Rectangle){ x, y, width, 22.0f }, 6.0f, WithAlpha(COLOR_RAISED, 0.95f));
    DrawLabel(key, x + width * 0.5f, y + 4.0f, 14.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
    DrawLabel(action, x + width + 8.0f, y + 4.0f, 14.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_LEFT);
    if (nextX != NULL) *nextX = x + width + 8.0f + MeasureLabel(action, 14.0f, WEIGHT_REGULAR) + 20.0f;
}
