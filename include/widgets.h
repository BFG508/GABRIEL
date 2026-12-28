// Buttons, sliders and lists. Each widget is one function call per frame, and
// all of them work with a mouse, a finger, the keyboard and a gamepad.
#ifndef WIDGETS_H
#define WIDGETS_H

#include "canvas.h"
#include "input.h"

typedef struct WidgetState {
    bool focused, held, clicked;
    bool reached;               // Focused with keys or a gamepad, and not only under a pointer.
    int adjust;                 // -1 or 1 when a focused widget receives left or right.
    float glow;                 // 0..1, follows the focus smoothly.
    float press;                // 0..1, sinks under a finger and springs back.
} WidgetState;

typedef enum ButtonStyle { BUTTON_NORMAL, BUTTON_PRIMARY, BUTTON_QUIET } ButtonStyle;

// Changing `screen` moves the focus to the widget number `firstFocus`.
void BeginWidgets(const MenuInput *input, int screen, int firstFocus, float dt);
void EndWidgets(void);
int GetFocusIndex(void);

// The base of every widget: registers an area and reports what happens to it.
WidgetState TouchArea(Rectangle area, bool enabled, bool takesHorizontal);
bool Button(Rectangle area, const char *label, ButtonStyle style, bool enabled);
bool Slider(Rectangle area, const char *label, float *value, float low, float high, float step, const char *shown);
bool Choice(Rectangle area, const char *label, const char *const *options, int count, int *value);
bool Toggle(Rectangle area, const char *label, bool *value);

// Everything between these two calls scrolls together. Returns the offset to add to y.
float BeginScroll(Rectangle area, float contentHeight, float *scroll);
void EndScroll(void);

// Height of a list row: a comfortable target for a thumb, or a denser one for a mouse.
float GetRowHeight(void);
// Draws a button-like shape that sinks a little when it is pressed.
Rectangle GetPressedArea(Rectangle area, float press);
void DrawHairline(float x, float y, float width);
void DrawPanel(Rectangle area, float opacity);
void DrawKeyHint(float x, float y, const char *key, const char *action, float *nextX);

#endif
