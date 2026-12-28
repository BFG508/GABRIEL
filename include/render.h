// Turns the state of the game into an image. It only reads the simulation.
#ifndef RENDER_H
#define RENDER_H

#include "aircraft_models.h"
#include "cameras.h"
#include "mission.h"

typedef enum Quality { QUALITY_LOW, QUALITY_MEDIUM, QUALITY_HIGH, QUALITY_ULTRA, QUALITY_COUNT } Quality;

bool InitRenderer(Quality quality);
void ShutdownRenderer(void);
void SetRenderQuality(Quality quality);
Quality GetRenderQuality(void);
void SetRenderLines(int lines);             // Height of the image of the scene, or 0 for the one of the screen.
void SetRenderResolution(float share);      // The part of those lines in use, up to 1.
float GetRenderResolution(void);

// Prepares everything for a level at once, before the first frame.
void PrepareScene(const World *world, Vector3 start);
// The same in steps, so that the screen keeps moving: clear, plan beside the
// game, and then finish a little in each frame until it returns true.
void ClearScene(void);
void PlanScene(const World *world);
bool FinishScene(const World *world, Vector3 start);

typedef struct SceneView {
    const World *world;
    const Mission *mission;     // NULL in menus: no rings or markers.
    const Flight *flight;       // NULL when there is no aircraft.
    AircraftPose pose;
    bool inCockpit, hideAircraft;
    Camera3D camera;
} SceneView;

// The first image makes the driver prepare every shader, which may take seconds.
// A patient one goes part by part and answers the system in between.
void SetRenderPatience(bool on);

// Draws the whole 3D scene to the screen. The interface goes on top afterwards.
void RenderScene(const SceneView *view);
// A single aircraft on a dark stage, to choose one before a mission. `center` is
// where the aircraft appears, in fractions of the screen.
void RenderShowroom(AircraftId id, float angle, float time, Vector2 center, float zoom);

// The same stage with loose pieces on it, for the hangar.
typedef struct StageItem {
    Mesh mesh, glass;
    Matrix transform;
    float light, alpha;         // 1 is the normal state of both.
    Color lining;               // Of its skin seen from inside.
} StageItem;
typedef struct Stage {
    Camera3D camera;            // About 17 units away from what it looks at, to suit the light and the shadows.
    Vector2 shift;              // Moves the image, in halves of the screen. X goes right and Y goes up.
    float floorScale;
    float panel;                // Size of the panels of the skin, in meters.
} Stage;
void RenderStage(const Stage *stage, const StageItem *items, int count);
float GetPanelSize(AircraftId id);

#endif
