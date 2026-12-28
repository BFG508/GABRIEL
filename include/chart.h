// The flight chart of a mission: relief, coast, runways and the route, drawn
// from the same data that the mission uses.
#ifndef CHART_H
#define CHART_H

#include "canvas.h"
#include "profile.h"

#define CHART_ASPECT 2.4f           // Width divided by height.

// `progress` is the part of the course that is drawn, from 0 to 1.
void DrawMissionChart(Rectangle area, int level, float progress);
float GetRouteLength(int level);    // Meters, from the start to the last objective.
void UnloadChart(void);
// A course line with one waypoint for each of 30 missions. The flown ones carry the color of their medal.
#define PROGRESS_LEVELS 30
int GetFirstShown(int last, int count);     // The first 30, or those that end at the last one played, counted from 0.
void DrawProgressRoute(float x, float y, float width, const Profile *profile);

#endif
