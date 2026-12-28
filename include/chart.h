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
// A course line with one waypoint per mission. The flown ones carry the color of their medal.
void DrawProgressRoute(float x, float y, float width, const Profile *profile);

#endif
