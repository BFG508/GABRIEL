// 2D drawing for the interface: a home-made vector font and smooth shapes.
// Every coordinate is in virtual units, which scale with the screen.
#ifndef CANVAS_H
#define CANVAS_H

#include "core.h"

typedef enum Align { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT } Align;
typedef enum Weight { WEIGHT_REGULAR, WEIGHT_BOLD } Weight;

// Degree sign, on a character code that plain text never uses.
#define DEGREE "\x7f"

// Palette.
extern const Color COLOR_INK, COLOR_PANEL, COLOR_RAISED, COLOR_LINE, COLOR_IVORY, COLOR_MUTED;
extern const Color COLOR_ACCENT, COLOR_ACTION, COLOR_ORANGE, COLOR_SKY, COLOR_GOLD, COLOR_GREEN, COLOR_RED, COLOR_SILVER, COLOR_BRONZE;

void InitCanvas(void);
void ShutdownCanvas(void);
// Recomputes the scale. `minWidth` x `minHeight` is the smallest virtual size.
void BeginCanvas(float minWidth, float minHeight, float zoom);

float GetCanvasScale(void);
Rectangle GetCanvasArea(void);              // Without the parts hidden by notches.
Vector2 GetCanvasSize(void);
void SetCanvasInsets(float left, float top, float right, float bottom);     // In pixels.
Vector2 ScreenToCanvas(Vector2 point);

float MeasureLabel(const char *text, float size, Weight weight);
void DrawLabel(const char *text, float x, float y, float size, Color color, Weight weight, Align align);
// Breaks lines at spaces. Returns the height used. With a transparent color it only measures.
float DrawParagraph(const char *text, float x, float y, float width, float size, Color color, Align align);

// The pen strokes of a letter as pairs of points, for text on 3D models. Capitals
// are 7 units tall. Returns the number of points and how far the next letter starts.
// The codes from 1 to 7 are letters for these texts: BE, GHE, U, E, EF and EL of the
// Cyrillic alphabet, and the N with a tilde.
int GetLetterStrokes(char letter, Vector2 *points, int capacity, float *advance);

void FillRound(Rectangle area, float radius, Color color);
void FillRect(Rectangle area, Color color);
void FillGradient(Rectangle area, Color top, Color bottom);
void FillGradientH(Rectangle area, Color left, Color right);
void FillDot(Vector2 center, float radius, Color color);
void FillTriangle2(Vector2 a, Vector2 b, Vector2 c, Color color);
void DrawStroke(Vector2 a, Vector2 b, float width, Color color);
void DrawArc(Vector2 center, float radius, float startDegrees, float endDegrees, float width, Color color);
void DrawOutline(Rectangle area, float radius, float width, Color color);

// Everything drawn from now on fades and moves together. (1, 0, 0) is the normal state.
void SetCanvasGroup(float alpha, float shiftX, float shiftY);
// Call it before drawing anything without this file.
void FlushCanvas(void);

void DrawCanvasTexture(Texture2D texture, Rectangle area);

void BeginClip(Rectangle area);
void EndClip(void);

#endif
