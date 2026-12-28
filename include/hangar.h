// The hangar: any aircraft on a stage, to turn it, take it apart and look at
// each piece. app.c draws its three parts, so that each one arrives in turn.
#ifndef HANGAR_H
#define HANGAR_H

#include "input.h"

void OpenHangar(AircraftId first);
void CloseHangar(void);                     // Gives its memory back.
bool StepBackInHangar(void);                // From a piece to all of them, and then to the whole aircraft. False if it already was.

int GetHangarList(void);                    // Changes when the list shows other things, to move the focus.
int GetHangarFocus(void);                   // The row of the list that starts with the focus.
const char *GetHangarTitle(void);

void UpdateHangar(const MenuInput *input, bool reduceMotion, float dt);     // Also draws the stage.
void DrawHangarList(bool settled);          // Not `settled`: the screen has just opened, and the focus chooses nothing yet.
void DrawHangarPanel(void);

// Every aircraft in one list, with a heading above each family. The choice before a mission uses it too.
float GetAircraftListHeight(float step);
Rectangle PlaceAircraftRow(Rectangle list, float top, float step, int index);       // Draws the heading, if it is the first one of its family.

#if defined(GABRIEL_TOOLS)
void PoseHangar(AircraftId id, bool apart, int piece);      // At once, for pictures. The piece may be -1.
#endif

#endif
