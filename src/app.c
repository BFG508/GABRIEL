#include "app.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "aircraft_models.h"
#include "audio.h"
#include "canvas.h"
#include "chart.h"
#include "demo.h"
#include "effects.h"
#include "hangar.h"
#include "hud.h"
#include "input.h"
#include "mission.h"
#include "options.h"
#include "pace.h"
#include "platform.h"
#include "profile.h"
#include "render.h"
#include "studio.h"
#include "target.h"
#include "touch.h"
#include "widgets.h"
#include "worker.h"

typedef enum Screen { SCREEN_TITLE, SCREEN_LEVELS, SCREEN_CHOICE, SCREEN_HANGAR, SCREEN_SETTINGS, SCREEN_RECORDS, SCREEN_HELP, SCREEN_FLIGHT, SCREEN_PAUSE, SCREEN_RESULT, SCREEN_NAME } Screen;

static Profile profile;
static Screen screen, settingsReturn;
static bool closing, worldReady;

// What happens at the end of the frame, when the old screen is complete and can be blended into the new one.
typedef enum Change { CHANGE_NONE, CHANGE_SCREEN, CHANGE_RESUME, CHANGE_RETRY, CHANGE_LOAD, CHANGE_START } Change;
static Change change;
static Screen nextScreen;
static float blend, blendLength = 1.0f;     // Seconds that the old screen is still visible.
static Vector2 entrance;                    // Where the parts of a screen come from.

typedef enum LoadStage { LOAD_NONE, LOAD_PLANNING, LOAD_FINISHING, LOAD_READY } LoadStage;
static LoadStage loadStage;
static bool loadPlanned;
static float loadShown;                     // The part of the course drawn while loading.

static World world;
static Flight flight, previousFlight;
static Vector3 previousObjects[MAX_WORLD_OBJECTS];
static float previousHeadings[MAX_WORLD_OBJECTS];
static int previousCount;
static Mission mission;
static FollowCamera follow;
static TouchState touch;
static float stepTime, appTime, screenTime, showroomAngle, warningTimer;
static bool wreckHidden;
static PressLatch presses;
static bool leftApp;                        // The player went to another app or window. Only a flight pauses for it.
static bool watching;                       // The autopilot flies, and the player looks at its hands.
static Demo demo;
static InputDevice demoDevice;

static int selectedLevel;
static AircraftId selectedAircraft;
static int recordRank = -1, recordsLevel;
static Screen recordsReturn;                // The title, or the missions.
static FlightModel recordsModel;
static float bestBefore;
static char nameText[NAME_LENGTH + 1];
static KeyRepeat holdRepeat;
static float listScroll, demoAngle = 4.0f;     // The menu opens with the sun on the near side of the aircraft.
static Quality automaticQuality;           // The one that Balanced uses now.
static int fastestRate;                    // Images per second of the screen, at most.

// --- Helpers ---------------------------------------------------------------

static int GetDepth(Screen which) {
    if (which == SCREEN_RECORDS) return recordsReturn == SCREEN_LEVELS ? 2 : 1;
    return which == SCREEN_TITLE ? 0 : which == SCREEN_CHOICE ? 2 : which >= SCREEN_FLIGHT ? 3 : 1;
}

static void ShowScreen(Screen next) {
    bool panel = next == SCREEN_PAUSE || next == SCREEN_RESULT || next == SCREEN_NAME;
    entrance = panel ? (Vector2){ 0.0f, 22.0f } : (Vector2){ GetDepth(next) >= GetDepth(screen) ? 30.0f : -30.0f, 0.0f };
    if (screen == SCREEN_HANGAR && next != SCREEN_HANGAR) CloseHangar();
    if (next == SCREEN_HANGAR) OpenHangar(selectedAircraft);
    if (next == SCREEN_HANGAR || next == SCREEN_CHOICE) SetRenderResolution(1.0f);      // A flight may have left it lower.
    screen = next;
    screenTime = 0.0f;
    listScroll = next == SCREEN_LEVELS ? -1.0f : 0.0f;     // The mission screen finds its own row.
    if (next == SCREEN_LEVELS || next == SCREEN_TITLE || next == SCREEN_CHOICE || next == SCREEN_HANGAR) PlayMusic(MUSIC_MENU);
    if (next == SCREEN_NAME) PlayMusic(MUSIC_FINISH);
    if (next == SCREEN_RESULT) PlayMusic(mission.state == MISSION_WON ? MUSIC_SCORE : MUSIC_LOST);
}

static void AskFor(Change what) { change = what; }

static void OpenScreen(Screen next) {
    nextScreen = next;
    AskFor(CHANGE_SCREEN);
}

// The times of the selected mission, which nobody needs to fly first.
static void OpenRecords(Screen from) {
    recordsReturn = from;
    recordsLevel = selectedLevel;
    recordsModel = GetFlightModel(&profile.settings);
    OpenScreen(SCREEN_RECORDS);
}

// Back to where they were opened, and in the missions to the last one on show.
static void CloseRecords(void) {
    if (recordsReturn == SCREEN_LEVELS) selectedLevel = recordsLevel;
    OpenScreen(recordsReturn);
}

// The parts of a screen arrive one after another. They answer to the player
// from the first frame, in the place where they are going to stay.
static void Enter(int order) {
    if (profile.settings.reduceMotion) return;
    float t = EaseOut((screenTime - 0.022f * (float)order) / 0.28f);
    SetCanvasGroup(t, entrance.x * (1.0f - t), entrance.y * (1.0f - t));
}

static void EndEnter(void) { SetCanvasGroup(1.0f, 0.0f, 0.0f); }

// Only a computer program has a window with a size to choose.
static bool HasOwnWindow(void) { return !IsPhone() && !IsWebPage(); }

// The browser can leave the full screen by itself, so there the page knows better than the setting.
static bool FillsScreen(void) { return IsWebPage() ? IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) : !profile.settings.windowed; }

static void ChangeWindow(void) {
    profile.settings.windowed = FillsScreen();
    if (IsWebPage()) ToggleBorderlessWindowed();
}

static void ApplySettings(void) {
    const Settings *s = &profile.settings;
    SetAudioVolumes(s->musicVolume * s->musicVolume, s->effectsVolume * s->effectsVolume, s->engineVolume * s->engineVolume);
    SetRenderQuality(s->quality >= 0 ? (Quality)s->quality : automaticQuality);
    follow.mode = (FollowMode)s->camera;
    ShowFlagOf1936(s->flagOf1936);
    SetWindowShape(s->windowed, s->windowSize);
    SetRenderLines(s->windowed && HasOwnWindow() ? 0 : s->resolution);
    SetFrameLimit(s->frameRate);
}

static bool IsAircraftAllowed(int level, AircraftId id) { return (GetLevel(level)->allowed & ALLOW(id)) != 0U; }

static const char *GetMedalName(int medal) {
    static const char *const names[4] = { "Gold", "Silver", "Bronze", "No Medal" };
    return names[medal >= 0 && medal < 4 ? medal : 3];
}

static Color GetMedalColor(int medal) { return medal == 0 ? COLOR_GOLD : medal == 1 ? COLOR_SILVER : medal == 2 ? COLOR_BRONZE : COLOR_LINE; }

static void DrawStar(Vector2 c, float r, Color color) {
    for (int i = 0; i < 5; i++) {
        float a = -PI * 0.5f + (float)i * 2.0f * PI / 5.0f, inner = r * 0.42f;
        Vector2 tip = { c.x + cosf(a) * r, c.y + sinf(a) * r };
        Vector2 left = { c.x + cosf(a - PI / 5.0f) * inner, c.y + sinf(a - PI / 5.0f) * inner }, right = { c.x + cosf(a + PI / 5.0f) * inner, c.y + sinf(a + PI / 5.0f) * inner };
        FillTriangle2(tip, left, right, color);
        FillTriangle2(c, left, right, color);
    }
}

static void DrawMedal(Vector2 at, float radius, int medal) {
    if (medal > 2) {
        DrawArc(at, radius, 0.0f, 360.0f, 2.0f, COLOR_LINE);
        return;
    }
    Color color = GetMedalColor(medal);
    FillDot(at, radius, ShadeColor(color, 0.72f));
    FillDot(at, radius * 0.82f, color);
    DrawStar(at, radius * 0.60f, ShadeColor(color, 0.58f));
}

static void DrawKindIcon(LevelKind kind, Vector2 c, float r, Color color) {
    switch (kind) {
        case KIND_RINGS: DrawArc(c, r * 0.85f, 0.0f, 360.0f, r * 0.28f, color); break;
        case KIND_LANDING:
            DrawStroke((Vector2){ c.x - r * 0.8f, c.y + r }, (Vector2){ c.x - r * 0.3f, c.y - r }, r * 0.22f, color);
            DrawStroke((Vector2){ c.x + r * 0.8f, c.y + r }, (Vector2){ c.x + r * 0.3f, c.y - r }, r * 0.22f, color);
            DrawStroke((Vector2){ c.x, c.y + r }, (Vector2){ c.x, c.y + r * 0.3f }, r * 0.2f, color);
            DrawStroke((Vector2){ c.x, c.y - r * 0.1f }, (Vector2){ c.x, c.y - r * 0.6f }, r * 0.16f, color);
            break;
        case KIND_RESTRICTED:
            DrawArc((Vector2){ c.x, c.y + r * 0.7f }, r * 1.5f, 215.0f, 325.0f, r * 0.22f, color);
            DrawArc((Vector2){ c.x, c.y + r * 0.7f }, r * 0.85f, 215.0f, 325.0f, r * 0.22f, color);
            FillDot((Vector2){ c.x, c.y + r * 0.7f }, r * 0.26f, color);
            break;
        case KIND_RESCUE:
            FillRound((Rectangle){ c.x - r * 0.28f, c.y - r * 0.9f, r * 0.56f, r * 1.8f }, 1.5f, color);
            FillRound((Rectangle){ c.x - r * 0.9f, c.y - r * 0.28f, r * 1.8f, r * 0.56f }, 1.5f, color);
            break;
        case KIND_DELIVERY:
            DrawOutline((Rectangle){ c.x - r * 0.8f, c.y - r * 0.7f, r * 1.6f, r * 1.5f }, 2.0f, r * 0.2f, color);
            DrawStroke((Vector2){ c.x, c.y - r * 0.7f }, (Vector2){ c.x, c.y }, r * 0.24f, color);
            break;
        case KIND_SPEED:
            for (int i = 0; i < 2; i++) {
                float x = c.x - r * 0.7f + r * 0.8f * (float)i;
                DrawStroke((Vector2){ x, c.y - r * 0.75f }, (Vector2){ x + r * 0.7f, c.y }, r * 0.24f, color);
                DrawStroke((Vector2){ x + r * 0.7f, c.y }, (Vector2){ x, c.y + r * 0.75f }, r * 0.24f, color);
            }
            break;
        case KIND_ALTITUDE:
            DrawStroke((Vector2){ c.x, c.y + r * 0.95f }, (Vector2){ c.x, c.y - r * 0.8f }, r * 0.24f, color);
            DrawStroke((Vector2){ c.x, c.y - r * 0.85f }, (Vector2){ c.x - r * 0.65f, c.y - r * 0.15f }, r * 0.24f, color);
            DrawStroke((Vector2){ c.x, c.y - r * 0.85f }, (Vector2){ c.x + r * 0.65f, c.y - r * 0.15f }, r * 0.24f, color);
            break;
        case KIND_TAKEOFF:
            DrawStroke((Vector2){ c.x - r, c.y + r * 0.8f }, (Vector2){ c.x + r, c.y + r * 0.8f }, r * 0.22f, color);
            DrawStroke((Vector2){ c.x - r * 0.8f, c.y + r * 0.3f }, (Vector2){ c.x + r * 0.75f, c.y - r * 0.7f }, r * 0.24f, color);
            DrawStroke((Vector2){ c.x + r * 0.8f, c.y - r * 0.72f }, (Vector2){ c.x + r * 0.1f, c.y - r * 0.8f }, r * 0.22f, color);
            DrawStroke((Vector2){ c.x + r * 0.8f, c.y - r * 0.72f }, (Vector2){ c.x + r * 0.45f, c.y - r * 0.1f }, r * 0.22f, color);
            break;
        case KIND_FORMATION:
            for (int i = 0; i < 3; i++) {
                Vector2 p = { c.x + (i == 0 ? 0.0f : i == 1 ? -r * 0.6f : r * 0.6f), c.y + (i == 0 ? -r * 0.5f : r * 0.45f) };
                FillTriangle2((Vector2){ p.x, p.y - r * 0.45f }, (Vector2){ p.x - r * 0.4f, p.y + r * 0.4f }, (Vector2){ p.x + r * 0.4f, p.y + r * 0.4f }, color);
            }
            break;
        case KIND_FINAL: default: DrawStar(c, r * 1.1f, color); break;
    }
}

static bool Header(const char *title, Rectangle area) {
    // On a phone the target reaches the corner of the screen.
    float reach = GetRowHeight() > 50.0f ? 10.0f : 0.0f;
    Rectangle r = { area.x + 20.0f, area.y + 12.0f, 88.0f, 44.0f };
    WidgetState state = TouchArea((Rectangle){ r.x - reach, r.y - reach, r.width + reach * 2.0f, r.height + reach * 2.0f }, true, false);
    if (state.clicked) PlaySoundEffect(SOUND_BACK);
    Enter(0);
    Color text = MixColor(COLOR_IVORY, COLOR_INK, state.glow);
    FillRound(GetPressedArea(r, state.press), 10.0f, MixColor(WithAlpha(COLOR_RAISED, 0.9f), COLOR_IVORY, state.glow));
    DrawStroke((Vector2){ r.x + 20.0f, r.y + 16.0f }, (Vector2){ r.x + 14.0f, r.y + 22.0f }, 2.4f, text);
    DrawStroke((Vector2){ r.x + 14.0f, r.y + 22.0f }, (Vector2){ r.x + 20.0f, r.y + 28.0f }, 2.4f, text);
    DrawLabel("Back", r.x + 30.0f, r.y + 13.0f, 18.0f, text, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(title, area.x + 128.0f, area.y + 17.0f, 32.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    EndEnter();
    return state.clicked;
}

// --- The world -------------------------------------------------------------

static void RememberState(void) {
    previousFlight = flight;
    for (int i = 0; i < world.objectCount; i++) {
        previousObjects[i] = world.objects[i].position;
        previousHeadings[i] = world.objects[i].heading;
    }
    previousCount = world.objectCount;
}

static void BeginFlight(void) {
    ResetFollowCamera(&follow, &flight);
    ClearEffects();
    ClearMessages();
    ResetTouch();
    CalibrateTilt();
    RememberState();
    stepTime = 0.0f;
    wreckHidden = false;
    if (watching) ResetDemo(&demo);
    presses = (PressLatch){ 0 };
    recordRank = -1;
    // Settle the camera behind the aircraft before the first frame.
    for (int i = 0; i < 60; i++) UpdateFollowCamera(&follow, &flight, &world, (Vector2){ 0 }, false, 1.0f / 30.0f);
    ShowScreen(SCREEN_FLIGHT);
    PlayMusic(MUSIC_FLIGHT);
}

// Beside the game: works out the mission and its ground.
static void PlanMission(void) {
    loadPlanned = StartMission(&mission, &world, &flight, selectedLevel, selectedAircraft, watching || !profile.settings.realistic);
    if (loadPlanned && watching) {
        Settings settings = GetDemoSettings(&profile.settings);
        RehearseDemo(&demo, demoDevice, &settings, &mission, &world, &flight, selectedAircraft);
    }
    if (loadPlanned) PlanScene(&world);
}

static void StartLoading(void) {
    demoDevice = IsPhone() ? GetFlightDevice() : IsGamepadConnected() ? DEVICE_GAMEPAD : DEVICE_KEYBOARD;
    if (!IsAircraftAllowed(selectedLevel, selectedAircraft)) selectedAircraft = GetLevel(selectedLevel)->recommended;
    worldReady = false;
    ClearScene();
    loadStage = LOAD_PLANNING;
    loadShown = screenTime = 0.0f;
    profile.lastLevel = selectedLevel;
    profile.lastAircraft = selectedAircraft;
    SaveProfile(&profile);
    StartWork(PlanMission);
}

// A little of the work in each frame, so that the chart keeps moving.
static void ContinueLoading(void) {
    HelpWork(0.012f);
    double start = GetTime();
    while (loadStage != LOAD_READY && GetTime() - start < 0.005) {
        if (loadStage == LOAD_PLANNING) {
            if (!IsWorkDone()) return;
            FinishWork();
            loadStage = loadPlanned ? LOAD_FINISHING : LOAD_NONE;
            if (!loadPlanned) { OpenScreen(SCREEN_TITLE); return; }
        } else if (FinishScene(&world, flight.position)) {
            worldReady = true;
            loadStage = LOAD_READY;
        }
    }
}

static void RetryMission(void) {
    RestartMission(&mission, &world, &flight, selectedAircraft, watching || !profile.settings.realistic);
    BeginFlight();
}

static void LoadMenuWorld(void) {
    Weather calm = { .wind = { 2.0f, 0.0f, 1.0f } };
    WorldObject carrier = { .type = OBJECT_CARRIER, .x = 1700.0f, .z = 3300.0f, .yaw = 40.0f, .motion = MOTION_CIRCLE, .speed = 6.0f, .circleRadius = 3000.0f };
    if (!InitWorld(&world, MAP_ISLANDS, TIME_NOON, calm, &carrier, 1)) return;
    AnswerSystem();
    ClearScene();
    PlanScene(&world);
    do AnswerSystem(); while (!FinishScene(&world, (Vector3){ 0.0f, 0.0f, 2200.0f }));
    worldReady = true;
}

// A peaceful flight around the airfield behind the menus.
static void DrawMenuBackdrop(float dt) {
    if (!worldReady) { ClearBackground(COLOR_INK); return; }
    demoAngle += dt * 0.022f;
    UpdateWorld(&world, dt);
    float radius = 2700.0f, height = 330.0f;
    Vector3 position = { cosf(demoAngle) * radius, height, sinf(demoAngle) * radius };
    position.y = fmaxf(position.y, GetTerrainHeight(&world, position.x, position.z) + 170.0f);
    static float smoothHeight;
    if (smoothHeight <= 0.0f) smoothHeight = position.y;
    smoothHeight = Damp(smoothHeight, position.y, 0.5f, dt);
    position.y = smoothHeight;
    Flight cover = { .id = COVER_AIRCRAFT, .spec = GetAircraft(COVER_AIRCRAFT), .position = position, .heightAboveGround = 200.0f, .power = 0.6f, .rotorAngle = appTime * 60.0f };
    // Fly along the circle with a gentle bank.
    Matrix turn = MatrixMultiply(MatrixRotateZ(-12.0f * DEG2RAD), MatrixRotateY(PI - demoAngle));
    cover.attitude = QuaternionFromMatrix(turn);
    cover.velocity = Vector3Scale(Vector3Transform((Vector3){ 0, 0, -1 }, turn), 60.0f);
    SceneView view = { .world = &world, .flight = &cover };
    view.pose = GetFlightPose(&cover);
    float distance = cover.spec->cameraDistance * 1.25f, angle = 0.75f + 0.25f * sinf(appTime * 0.11f);
    Vector3 behind = Vector3Transform((Vector3){ sinf(angle) * distance, cover.spec->cameraHeight * 0.55f, cosf(angle) * distance }, MatrixRotateY(PI - demoAngle));
    Vector3 aside = Vector3Transform((Vector3){ -distance * 0.34f, 0.0f, distance * 0.10f }, MatrixRotateY(PI - demoAngle + angle * 0.6f));
    // A tall window sees less at the sides, so it opens the lens.
    float aspect = (float)GetRenderWidth() / (float)GetRenderHeight(), lens = 2.0f * atanf(tanf(23.0f * DEG2RAD) * fmaxf(1.45f / aspect, 1.0f)) * RAD2DEG;
    view.camera = (Camera3D){ .position = Vector3Add(position, behind), .target = Vector3Add(position, aside), .up = { 0, 1, 0 }, .fovy = fminf(lens, 95.0f), .projection = CAMERA_PERSPECTIVE };
    UpdateEffects(&world, NULL, NULL, dt);
    RenderScene(&view);
}

static void DrawMenuShade(float strength) {
    Vector2 size = GetCanvasSize();
    FillGradientH((Rectangle){ 0.0f, 0.0f, size.x, size.y }, WithAlpha(COLOR_INK, strength), WithAlpha(COLOR_INK, strength * 0.45f));
}

// --- Title -----------------------------------------------------------------

// What the letters of the name stand for. The initials stand out.
static void DrawMeaning(float x, float y, float size) {
    static const char *const words[] = { "General", "Aviation", "&", "Basic", "Raylib", "Interactive", "Engine", "Layer" };
    for (int i = 0; i < COUNT_OF(words); i++) {
        const char *initial = TextFormat("%c", words[i][0]), *rest = words[i];
        if (rest[0] != '&') {       // The sign is not one of the letters.
            DrawLabel(initial, x, y, size, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
            x += MeasureLabel(initial, size, WEIGHT_BOLD);
            rest++;
        }
        DrawLabel(rest, x, y, size, MixColor(COLOR_MUTED, COLOR_IVORY, 0.4f), WEIGHT_REGULAR, ALIGN_LEFT);
        x += MeasureLabel(rest, size, WEIGHT_REGULAR) + size * 0.34f;
    }
}

#define QUOTE(text) #text
#define TEXT_OF(text) QUOTE(text)

static void DrawTitle(float dt) {
    DrawMenuBackdrop(dt);
    Vector2 size = GetCanvasSize();
    Rectangle area = GetCanvasArea();
    FillGradientH((Rectangle){ 0.0f, 0.0f, fmaxf(size.x * 0.62f, 820.0f), size.y }, WithAlpha(COLOR_INK, 0.86f), WithAlpha(COLOR_INK, 0.0f));
    const float width = 272.0f, height = GetRowHeight() > 50.0f ? 56.0f : 48.0f, gap = height + 8.0f;
    float x = area.x + 56.0f, y = area.y + (area.height - 188.0f - gap * (IsWebPage() ? 4.0f : 5.0f)) * 0.5f;
    Enter(0);
    DrawLabel("GABRIEL", x - 4.0f, y, 88.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    Enter(1);
    DrawMeaning(x, y + 90.0f, 17.0f);
    Enter(2);
    DrawProgressRoute(x, y + 136.0f, 444.0f, &profile);
    int won = CountMissionsWon(&profile), count = GetLevelCount();
    DrawLabel(won == 0 ? TextFormat("%d Missions to Fly", count) : won == count ? TextFormat("All %d Missions Flown", count) : TextFormat("%d of %d Missions Flown", won, count), x, y + 152.0f, 17.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_LEFT);
    float row = y + 188.0f;
    Enter(4);
    if (Button((Rectangle){ x, row, width, height }, "Fly", BUTTON_PRIMARY, true)) OpenScreen(SCREEN_LEVELS);
    Enter(6);
    if (Button((Rectangle){ x, row + gap, width, height }, "Hangar", BUTTON_NORMAL, true)) OpenScreen(SCREEN_HANGAR);
    Enter(8);
    if (Button((Rectangle){ x, row + gap * 2.0f, width, height }, "Best Times", BUTTON_NORMAL, true)) OpenRecords(SCREEN_TITLE);
    Enter(10);
    float half = (width - 8.0f) * 0.5f;
    if (Button((Rectangle){ x, row + gap * 3.0f, half, height }, "Settings", BUTTON_NORMAL, true)) { settingsReturn = SCREEN_TITLE; OpenScreen(SCREEN_SETTINGS); }
    if (Button((Rectangle){ x + half + 8.0f, row + gap * 3.0f, half, height }, "How to Fly", BUTTON_NORMAL, true)) { settingsReturn = SCREEN_TITLE; OpenScreen(SCREEN_HELP); }
    Enter(12);
    if (!IsWebPage() && Button((Rectangle){ x, row + gap * 4.0f, width, height }, "Quit", BUTTON_QUIET, true)) closing = true;
#if defined(GABRIEL_HISTORICAL)
    static const char *const version = "Historical Edition, Version " TEXT_OF(GAME_VERSION);
#else
    static const char *const version = "Version " TEXT_OF(GAME_VERSION);
#endif
    DrawLabel(version, area.x + area.width - 24.0f, area.y + area.height - 34.0f, 14.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_RIGHT);
    EndEnter();
}

// --- Mission selection -----------------------------------------------------

static const char *GetTimeName(TimeOfDay time) {
    static const char *const names[TIME_COUNT] = { "Noon", "Morning", "Sunset", "Night", "Storm", "Snowfall" };
    return names[(int)time >= 0 && time < TIME_COUNT ? time : TIME_NOON];
}

static void DrawLevelDetails(Rectangle panel, int index) {
    const LevelDef *level = GetLevel(index);
    DrawPanel(panel, 0.90f);
    Rectangle chart = { panel.x + 8.0f, panel.y + 8.0f, panel.width - 16.0f, (panel.width - 16.0f) / CHART_ASPECT };
    static int shown = -1;
    static float shownTime;
    shownTime = shown == index && screenTime > 0.0f ? shownTime + GetScreenPeriod() : 0.0f;
    shown = index;
    DrawMissionChart(chart, index, profile.settings.reduceMotion ? 1.0f : SmoothStep(0.0f, 0.55f, shownTime));
    float x = panel.x + 20.0f, y = chart.y + chart.height + 14.0f, width = panel.width - 40.0f;
    float title = fminf(28.0f, 28.0f * width / MeasureLabel(level->name, 28.0f, WEIGHT_BOLD));
    DrawLabel(level->name, x, y, title, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(TextFormat("%s, %s", GetMapName(level->map), GetTimeName(level->timeOfDay)), x, y + 34.0f, 16.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
    DrawLabel(TextFormat("%s, Difficulty %d of 5", FormatDistance(GetRouteLength(index), profile.settings.units), level->difficulty), x + width, y + 34.0f, 16.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_RIGHT);
    y += 62.0f + DrawParagraph(level->briefing, x, y + 62.0f, width, 17.0f, COLOR_IVORY, ALIGN_LEFT) + 10.0f;
    // With a time of the player, the rest of the line is shared out between the medals.
    float best = GetBestOfBoth(&profile, index), column = width / 3.0f, letters = width < 400.0f ? 13.5f : 15.0f, medal = letters * 0.6f;
    if (best > 0.0f) column = medal * 2.6f + MeasureLabel(FormatTime(level->medals[2]), letters, WEIGHT_REGULAR);
    if (best > 0.0f) column += fminf(36.0f, (width - column * 3.0f - MeasureLabel(TextFormat("You %s", FormatTime(best)), letters, WEIGHT_BOLD)) / 3.0f);
    for (int i = 0; i < 3; i++) {
        float at = x + column * (float)i;
        DrawMedal((Vector2){ at + medal, y + 9.0f }, medal, i);
        DrawLabel(FormatTime(level->medals[i]), at + medal * 2.6f, y + 1.0f, letters, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
    }
    if (best > 0.0f) DrawLabel(TextFormat("You %s", FormatTime(best)), x + width, y + 1.0f, letters, COLOR_IVORY, WEIGHT_BOLD, ALIGN_RIGHT);
    if (y + 60.0f > panel.y + panel.height - 74.0f) return;
    int suited = 0;
    for (int i = 0; i < AIRCRAFT_COUNT; i++) if (IsAircraftAllowed(index, (AircraftId)i)) suited++;
    DrawHairline(x, y + 29.0f, width);
    DrawLabel(GetAircraft(level->recommended)->name, x, y + 39.0f, 16.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(suited == 1 ? "The Only One for It" : TextFormat("Recommended, of %d", suited), x + width, y + 39.0f, 16.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_RIGHT);
}

static int CountLevelPages(void) { return (GetLevelCount() + LEVELS_PER_PAGE - 1) / LEVELS_PER_PAGE; }

static void TurnPage(int page) {
    int now = selectedLevel / LEVELS_PER_PAGE;
    if (page < 0 || page >= CountLevelPages() || page == now) return;
    selectedLevel = (int)fminf((float)(selectedLevel + (page - now) * LEVELS_PER_PAGE), (float)(GetLevelCount() - 1));
    PlaySoundEffect(SOUND_MOVE);
}

// One tab for each page, with a line that shows how much of it is flown.
static void DrawPageTabs(Rectangle area) {
    int pages = CountLevelPages();
    float width = 92.0f, gap = 6.0f, x = area.x + area.width - 20.0f - (float)pages * (width + gap) + gap, y = area.y + 12.0f;
    InputDevice device = GetInputDevice();
    bool hints = device == DEVICE_GAMEPAD || (device != DEVICE_TOUCH && !IsPhone());
    if (hints && pages > 1) {
        x -= 34.0f;
        DrawKeyHint(x - 36.0f, y + 11.0f, device == DEVICE_GAMEPAD ? "LB" : "Q", "", NULL);
        DrawKeyHint(x + (float)pages * (width + gap) + 2.0f, y + 11.0f, device == DEVICE_GAMEPAD ? "RB" : "E", "", NULL);
    }
    for (int i = 0; i < pages; i++) {
        Rectangle r = { x + (float)i * (width + gap), y, width, 44.0f };
        WidgetState state = TouchArea(r, true, false);
        if (state.clicked) TurnPage(i);
        bool open = selectedLevel / LEVELS_PER_PAGE == i;
        int first = i * LEVELS_PER_PAGE, last = (int)fminf((float)(first + LEVELS_PER_PAGE), (float)GetLevelCount()), won = 0;
        for (int k = first; k < last; k++) if (GetBestOfBoth(&profile, k) > 0.0f) won++;
        float lit = open ? 1.0f : state.glow * 0.35f;
        r = GetPressedArea(r, state.press);
        FillRound(r, 10.0f, MixColor(WithAlpha(COLOR_RAISED, 0.9f), COLOR_IVORY, lit));
        DrawLabel(TextFormat("%d to %d", first + 1, last), r.x + r.width * 0.5f, r.y + 10.0f, 17.0f, open ? COLOR_INK : COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
        FillRound((Rectangle){ r.x + 14.0f, r.y + 33.0f, r.width - 28.0f, 3.0f }, 1.5f, WithAlpha(open ? COLOR_INK : COLOR_IVORY, 0.25f));
        if (won > 0) FillRound((Rectangle){ r.x + 14.0f, r.y + 33.0f, (r.width - 28.0f) * (float)won / (float)(last - first), 3.0f }, 1.5f, open ? COLOR_INK : COLOR_ACCENT);
    }
}

static void DrawLevelTile(Rectangle r, int index, float glow, float press) {
    const LevelDef *level = GetLevel(index);
    FillRound(GetPressedArea(r, press), 8.0f, MixColor(WithAlpha(COLOR_PANEL, 0.88f), COLOR_IVORY, glow));
    if (index == selectedLevel) DrawOutline(r, 8.0f, 2.0f, COLOR_IVORY);
    Color text = MixColor(COLOR_IVORY, COLOR_INK, glow);
    const char *number = TextFormat("%d", index + 1);
    DrawLabel(number, r.x + 10.0f, r.y + 8.0f, 20.0f, text, WEIGHT_BOLD, ALIGN_LEFT);
    float best = GetBestOfBoth(&profile, index);
    if (best > 0.0f) DrawMedal((Vector2){ r.x + 22.0f + MeasureLabel(number, 20.0f, WEIGHT_BOLD), r.y + 18.0f }, 8.0f, GetMedal(level, best));
    DrawKindIcon(level->kind, (Vector2){ r.x + r.width - 18.0f, r.y + 18.0f }, 8.0f, MixColor(COLOR_MUTED, COLOR_INK, glow));
    // A long name on a small tile gets smaller letters instead of reaching the number.
    float size = 15.0f, lines = DrawParagraph(level->name, r.x + 10.0f, 0.0f, r.width - 16.0f, size, BLANK, ALIGN_LEFT);
    while (lines > r.height - 35.0f && size > 9.0f) {
        size -= 1.0f;
        lines = DrawParagraph(level->name, r.x + 10.0f, 0.0f, r.width - 16.0f, size, BLANK, ALIGN_LEFT);
    }
    DrawParagraph(level->name, r.x + 10.0f, r.y + r.height - 6.0f - lines, r.width - 16.0f, size, text, ALIGN_LEFT);
}

// The same list to fly a mission and to watch the autopilot.
static void OpenChoice(bool watch) {
    watching = watch;
    if (!IsAircraftAllowed(selectedLevel, selectedAircraft)) selectedAircraft = GetLevel(selectedLevel)->recommended;
    OpenScreen(SCREEN_CHOICE);
}

// The page in use, and the ones beside it while they slide. Returns the mission to describe.
static int DrawLevelPages(Rectangle grid, const MenuInput *input, float dt) {
    enum { COLUMNS = 5, ROWS = LEVELS_PER_PAGE / COLUMNS };
    static float places[ROWS];      // The page that each row shows. In between, it is on its way.
    static float dragFrom, wheelRest;
    static bool dragged;
    const float gap = 8.0f, w = (grid.width - gap * 4.0f) / (float)COLUMNS, h = (grid.height - gap * 4.0f) / (float)ROWS, stride = grid.width + 20.0f;
    // Pages follow a finger, and a short pull is enough to turn one.
    if (input->pressed) { dragged = CheckCollisionPointRec(input->pointer, grid); dragFrom = input->pointer.x; }
    float pull = dragged && (input->down || input->released) ? input->pointer.x - dragFrom : 0.0f;
    if (fabsf(pull) < 14.0f) pull = 0.0f;
    if (dragged && input->released && fabsf(pull) > grid.width * 0.14f) TurnPage(selectedLevel / LEVELS_PER_PAGE + (pull < 0.0f ? 1 : -1));
    if (input->released) { dragged = false; pull = 0.0f; }
    if (input->page != 0) TurnPage(selectedLevel / LEVELS_PER_PAGE + input->page);
    wheelRest -= dt;
    if (input->wheel != 0.0f && wheelRest <= 0.0f && CheckCollisionPointRec(input->pointer, grid)) {
        TurnPage(selectedLevel / LEVELS_PER_PAGE + (input->wheel < 0.0f ? 1 : -1));
        wheelRest = 0.35f;
    }
    int page = selectedLevel / LEVELS_PER_PAGE, shown = selectedLevel, count = GetLevelCount(), pages = CountLevelPages();
    for (int row = 0; row < ROWS; row++) {
        // The top row leads and the others come after it, like a flock.
        if (screenTime <= dt || profile.settings.reduceMotion) places[row] = (float)page;
        else if (pull != 0.0f) places[row] = Damp(places[row], ClampF((float)page - pull / stride, -0.12f, (float)pages - 0.88f), 40.0f, dt);
        else places[row] = Damp(places[row], (float)page, 15.0f - 1.7f * (float)row, dt);
    }
    // A finger that slides over a tile does not choose it, so only a tap changes what the panel says.
    bool finger = GetInputDevice() == DEVICE_TOUCH;
    BeginClip((Rectangle){ grid.x - 4.0f, grid.y - 4.0f, grid.width + 8.0f, grid.height + 8.0f });
    for (int slot = 0; slot < LEVELS_PER_PAGE; slot++) {
        int row = slot / COLUMNS, index = page * LEVELS_PER_PAGE + slot;
        Rectangle rest = { grid.x + (float)(slot % COLUMNS) * (w + gap), grid.y + (float)row * (h + gap), w, h };
        WidgetState state = TouchArea(rest, index < count, false);
        if (index < count) {
            if (state.reached && screenTime > 0.1f) selectedLevel = index;
            if (state.focused && !finger) shown = index;
            if (state.clicked && fabsf(places[row] - (float)page) < 0.5f) {
                PlaySoundEffect(SOUND_CONFIRM);
                // The first tap or click selects, for the buttons beside the grid, and the second one opens.
                if (selectedLevel != index) selectedLevel = index;
                else {
                    OpenChoice(false);
                }
            }
        }
        Enter(1 + slot % COLUMNS + row);
        for (int p = (int)floorf(places[row]); p <= (int)floorf(places[row]) + 1; p++) {
            float x = rest.x + ((float)p - places[row]) * stride;
            int each = p * LEVELS_PER_PAGE + slot;
            if (p < 0 || each >= count || x > grid.x + grid.width || x + w < grid.x) continue;
            float glow = finger ? (each == selectedLevel ? 1.0f : 0.0f) : p == page ? state.glow : 0.0f;
            DrawLevelTile((Rectangle){ x, rest.y, w, h }, each, glow, p == page ? state.press : 0.0f);
        }
    }
    EndEnter();
    EndClip();
    return shown;
}

static void DrawLevels(float dt, const MenuInput *input) {
    DrawMenuBackdrop(dt);
    DrawMenuShade(0.80f);
    Rectangle area = GetCanvasArea();
    if (Header("Missions", area)) OpenScreen(SCREEN_TITLE);
    DrawPageTabs(area);
    // A tall window does not stretch the grid, and a very wide one keeps room below the chart.
    float top = area.y + 72.0f, height = fminf(area.height - 92.0f, 680.0f);
    float details = fminf((area.width - 60.0f) * 0.44f, fmaxf((height - 236.0f) * CHART_ASPECT + 16.0f, 400.0f)), gridWidth = area.width - 60.0f - details;
    int shown = DrawLevelPages((Rectangle){ area.x + 20.0f, top, gridWidth, height }, input, dt);
    float left = area.x + 20.0f + gridWidth + 20.0f;
    Rectangle panel = { left, top, details, height };
    Enter(6);
    DrawLevelDetails(panel, shown);
    float room = panel.width - 32.0f - 16.0f, times = room * 0.30f, pilot = room * 0.27f, x = panel.x + 16.0f, low = panel.y + panel.height - 68.0f;
    if (Button((Rectangle){ x, low, times, 52.0f }, "Best Times", BUTTON_NORMAL, true)) OpenRecords(SCREEN_LEVELS);
    if (Button((Rectangle){ x + times + 8.0f, low, pilot, 52.0f }, "Autopilot", BUTTON_NORMAL, true)) {
        selectedAircraft = GetLevel(selectedLevel)->recommended;
        OpenChoice(true);
    }
    if (Button((Rectangle){ x + times + pilot + 16.0f, low, room - times - pilot, 52.0f }, "Choose Aircraft", BUTTON_PRIMARY, true)) OpenChoice(false);
    EndEnter();
}

// --- Hangar ----------------------------------------------------------------

static void DrawRating(float x, float y, float width, const char *label, float value) {
    DrawLabel(label, x, y, 15.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
    float left = x + 74.0f, cell = (width - 74.0f - 16.0f) / 5.0f;
    for (int i = 0; i < 5; i++) FillRound((Rectangle){ left + (cell + 4.0f) * (float)i, y + 6.0f, cell, 4.0f }, 2.0f, MixColor(COLOR_LINE, COLOR_IVORY, Saturate(value - (float)i)));
}

static void DrawChoice(float dt) {
    showroomAngle += dt * 0.35f;
    Rectangle area = GetCanvasArea();
    Vector2 size = GetCanvasSize();
    // One aircraft leaves the stage and the next one comes in from the other side.
    static AircraftId staged;
    static float stageShift, stageSide;
    static Vector3 ratings;
    bool still = profile.settings.reduceMotion;
    if (screenTime <= dt || still) { staged = selectedAircraft; stageShift = 0.0f; }
    if (staged != selectedAircraft) {
        if (stageSide == 0.0f) stageSide = selectedAircraft > staged ? 1.0f : -1.0f;
        stageShift = Approach(stageShift, -stageSide, dt / 0.09f);
        if (stageShift == -stageSide) { staged = selectedAircraft; stageShift = stageSide; stageSide = 0.0f; }
    } else {
        stageSide = 0.0f;
        stageShift = Damp(stageShift, 0.0f, 13.0f, dt);
    }
    float middle = (area.x + 262.0f + (size.x - area.x - 262.0f) * 0.5f) / size.x;
    RenderShowroom(staged, showroomAngle + stageShift * 0.5f, appTime, (Vector2){ middle + stageShift * 0.62f, 0.45f }, 1.15f);
    if (Header(watching ? "Watch the Autopilot" : "Choose Aircraft", area)) OpenScreen(SCREEN_LEVELS);
    const LevelDef *level = GetLevel(selectedLevel);
    FlightModel model = GetFlightModel(&profile.settings);
    DrawLabel(TextFormat("For Mission %d, %s", selectedLevel + 1, level->name), area.x + area.width - 24.0f, area.y + 26.0f, 18.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_RIGHT);

    // The whole list fits with a mouse. With a finger the rows are taller and it scrolls.
    Rectangle list = { area.x + 20.0f, area.y + 72.0f, 236.0f, area.height - 92.0f };
    float step = Clamp(list.height / (float)AIRCRAFT_COUNT, GetRowHeight(), 76.0f);
    list.height = fminf(list.height, GetAircraftListHeight(step));
    Enter(1);
    DrawPanel(list, 0.86f);
    float top = list.y + BeginScroll(list, GetAircraftListHeight(step), &listScroll);
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        AircraftId id = (AircraftId)i;
        const AircraftSpec *spec = GetAircraft(id);
        bool allowed = IsAircraftAllowed(selectedLevel, id), chosen = id == selectedAircraft;
        Rectangle r = PlaceAircraftRow(list, top, step, i);
        WidgetState state = TouchArea(r, true, false);
        if ((state.clicked || (state.focused && GetInputDevice() != DEVICE_TOUCH && screenTime > 0.1f)) && !chosen) selectedAircraft = id;
        if (state.clicked) {
            PlaySoundEffect(allowed ? SOUND_CONFIRM : SOUND_CLIP);
            if (chosen && allowed && GetInputDevice() != DEVICE_TOUCH) AskFor(CHANGE_LOAD);
        }
        float lit = chosen ? 1.0f : state.glow * 0.35f;
        if (lit > 0.02f) FillRound((Rectangle){ r.x + 4.0f, r.y + 2.0f, r.width - 8.0f, r.height - 4.0f }, 12.0f, WithAlpha(COLOR_IVORY, lit));
        Color text = chosen ? COLOR_INK : allowed ? COLOR_IVORY : COLOR_MUTED;
        DrawLabel(spec->name, r.x + 16.0f, r.y + r.height * 0.5f - 18.0f, 18.0f, text, WEIGHT_BOLD, ALIGN_LEFT);
        const char *note = !allowed ? "Not Suited to This Mission" : id == level->recommended ? "Recommended" : spec->role;
        DrawLabel(note, r.x + 16.0f, r.y + r.height * 0.5f + 2.0f, 13.0f, WithAlpha(text, 0.78f), id == level->recommended ? WEIGHT_BOLD : WEIGHT_REGULAR, ALIGN_LEFT);
        // The medal and the best time of this aircraft in the mission.
        float best = GetAircraftTime(&profile, selectedLevel, model, id);
        if (best > 0.0f && allowed) {
            DrawMedal((Vector2){ r.x + r.width - 24.0f, r.y + r.height * 0.5f - 9.0f }, 8.0f, GetMedal(level, best));
            DrawLabel(FormatTime(best), r.x + r.width - 16.0f, r.y + r.height * 0.5f + 2.0f, 13.0f, text, WEIGHT_BOLD, ALIGN_RIGHT);
        }
    }
    EndScroll();

    const AircraftSpec *spec = GetAircraft(selectedAircraft);
    ratings = DampV(ratings, (Vector3){ (float)spec->speed, (float)spec->agility, (float)spec->stability }, still ? 1000.0f : 14.0f, dt);
    Enter(4);
    Rectangle panel = { area.x + 274.0f, area.y + area.height - 168.0f, area.width - 294.0f, 148.0f };
    DrawPanel(panel, 0.82f);
    float x = panel.x + 22.0f, half = panel.width * 0.5f - 34.0f;
    DrawLabel(spec->name, x, panel.y + 16.0f, 28.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawParagraph(spec->summary, x, panel.y + 52.0f, half, 15.0f, COLOR_MUTED, ALIGN_LEFT);
    DrawLabel(TextFormat("Top Speed %d %s", (int)roundf(ConvertSpeed(GetTopSpeed(spec), profile.settings.units)), profile.settings.units == UNITS_AVIATION ? "kt" : "km/h"), x, panel.y + 112.0f, 15.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_LEFT);
    float best = GetAircraftTime(&profile, selectedLevel, model, selectedAircraft);
    if (best > 0.0f) {
        const char *yours = TextFormat(half < 360.0f ? "%s" : "Your Best %s", FormatTime(best));
        DrawLabel(yours, x + half, panel.y + 112.0f, 15.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_RIGHT);
        DrawMedal((Vector2){ x + half - MeasureLabel(yours, 15.0f, WEIGHT_BOLD) - 16.0f, panel.y + 120.0f }, 9.0f, GetMedal(level, best));
    }
    float right = panel.x + panel.width * 0.5f + 6.0f, wide = panel.width * 0.5f - 28.0f;
    DrawRating(right, panel.y + 16.0f, wide, "Speed", ratings.x);
    DrawRating(right, panel.y + 38.0f, wide, "Agility", ratings.y);
    DrawRating(right, panel.y + 60.0f, wide, "Stability", ratings.z);
    float buttonWidth = (wide - 10.0f) * 0.5f, low = panel.y + 88.0f;
    if (watching) {
        // The autopilot always uses assisted flight.
        if (Button((Rectangle){ right, low, buttonWidth, 44.0f }, "Fly It Yourself", BUTTON_NORMAL, true)) watching = false;
    } else if (Button((Rectangle){ right, low, buttonWidth, 44.0f }, profile.settings.realistic ? "Realistic Flight" : "Assisted Flight", BUTTON_NORMAL, true)) {
        profile.settings.realistic = !profile.settings.realistic;
    }
    if (Button((Rectangle){ right + buttonWidth + 10.0f, low, buttonWidth, 44.0f }, watching ? "Watch" : "Take Off", BUTTON_PRIMARY, IsAircraftAllowed(selectedLevel, selectedAircraft))) AskFor(CHANGE_LOAD);
    EndEnter();
}

// --- Hangar ----------------------------------------------------------------

static void DrawHangar(float dt, const MenuInput *input) {
    UpdateHangar(input, profile.settings.reduceMotion, dt);
    if (Header(GetHangarTitle(), GetCanvasArea()) && !StepBackInHangar()) OpenScreen(SCREEN_TITLE);
    Enter(1);
    DrawHangarList(screenTime > 0.1f);
    Enter(4);
    DrawHangarPanel();
    EndEnter();
}

// --- Settings --------------------------------------------------------------

static void DrawSettings(float dt) {
    static const char *const levels[QUALITY_COUNT] = { "Low", "Medium", "High", "Ultra" };
    static const char *const units[2] = { "km/h, Meters", "Knots, Feet" };
    static const char *const modes[2] = { "Assisted", "Realistic" };
    static const char *const cameras[FOLLOW_MODE_COUNT] = { "Chase", "Wide", "Cockpit" };
    static const char *const steering[2] = { "Virtual Stick", "Tilt the Phone" };
    if (settingsReturn == SCREEN_PAUSE) ClearBackground(COLOR_INK);
    else DrawMenuBackdrop(dt);
    DrawMenuShade(0.86f);
    Settings *s = &profile.settings;
    Rectangle area = GetCanvasArea();
    if (Header("Settings", area)) {
        SaveProfile(&profile);
        OpenScreen(settingsReturn);
    }
    Enter(1);
    float width = fminf(area.width - 60.0f, 760.0f), x = area.x + (area.width - width) * 0.5f, gap = GetRowHeight();
    Rectangle view = { x - 8.0f, area.y + 72.0f, width + 24.0f, area.height - 84.0f };
    // The hints are for keys and gamepads, so a phone needs a gamepad to offer them.
    bool touchDevice = IsPhone(), hints = !touchDevice || IsGamepadConnected(), changed = false;
    int touchRows = touchDevice ? (HasTiltSensor() ? 4 : 3) : 0, flightRows = hints ? 5 : 4;
    int graphicsRows = 6 + (CanFillScreen() ? 1 : 0) + (HasFlagOf1936() ? 1 : 0), rows = 4 + graphicsRows + flightRows + touchRows;
    float y = view.y + BeginScroll(view, gap * (float)rows + 52.0f * (touchDevice ? 4.0f : 3.0f) + 20.0f, &listScroll);
    // Each group is one panel, with a thin line between its rows.
    #define SECTION(title, count) do { \
        DrawLabel(title, x + 16.0f, y + 16.0f, 17.0f, COLOR_MUTED, WEIGHT_BOLD, ALIGN_LEFT); \
        y += 42.0f; \
        DrawPanel((Rectangle){ x, y, width, gap * (float)(count) }, 0.88f); \
        for (int line = 1; line < (count); line++) DrawHairline(x + 16.0f, y + gap * (float)line, width - 32.0f); \
    } while (0)
    #define END_SECTION() (y += 10.0f)
    #define ROW ((Rectangle){ x, y, width, gap })
    SECTION("Sound", 3);
    changed |= Slider(ROW, "Music", &s->musicVolume, 0.0f, 1.0f, 0.05f, TextFormat("%d %%", (int)roundf(s->musicVolume * 100.0f))); y += gap;
    changed |= Slider(ROW, "Effects", &s->effectsVolume, 0.0f, 1.0f, 0.05f, TextFormat("%d %%", (int)roundf(s->effectsVolume * 100.0f))); y += gap;
    changed |= Slider(ROW, "Engine and Wind", &s->engineVolume, 0.0f, 1.0f, 0.05f, TextFormat("%d %%", (int)roundf(s->engineVolume * 100.0f))); y += gap;
    END_SECTION();
    SECTION("Graphics", graphicsRows);
    int quality = s->quality + 1;
    char balanced[32], rateNames[MAX_OPTIONS][24], sizeNames[MAX_OPTIONS][32];
    const char *qualities[QUALITY_COUNT + 1] = { balanced }, *rateList[MAX_OPTIONS], *sizeList[MAX_OPTIONS];
    snprintf(balanced, sizeof(balanced), "Balanced, %s", levels[automaticQuality]);
    for (int i = 0; i < QUALITY_COUNT; i++) qualities[i + 1] = levels[i];
    if (Choice(ROW, "Quality", qualities, QUALITY_COUNT + 1, &quality)) { s->quality = quality - 1; changed = true; } y += gap;
    int rates[MAX_OPTIONS], rateCount = ListFrameRates(fastestRate, !HasOwnWindow(), rates), rate = FindOption(rates, rateCount, s->frameRate);
    for (int i = 0; i < rateCount; i++) {
        snprintf(rateNames[i], sizeof(rateNames[i]), i == 0 ? "Match Screen, %d" : "%d", i == 0 ? (int)roundf(1.0f / GetScreenPeriod()) : rates[i]);
        rateList[i] = rateNames[i];
    }
    if (Choice(ROW, "Frames per Second", rateList, rateCount, &rate)) { s->frameRate = rates[rate]; changed = true; } y += gap;
    // In full screen the scene changes its lines and the interface stays sharp. A window changes its size.
    bool inWindow = s->windowed && HasOwnWindow();
    int screenWide = HasOwnWindow() ? GetMonitorWidth(GetCurrentMonitor()) : GetRenderWidth(), screenHigh = HasOwnWindow() ? GetMonitorHeight(GetCurrentMonitor()) : GetRenderHeight();
    if (!inWindow && HasOwnWindow()) {
        screenWide = (int)roundf((float)screenWide * GetPixelsPerPoint());
        screenHigh = (int)roundf((float)screenHigh * GetPixelsPerPoint());
    }
    int sizes[MAX_OPTIONS], sizeCount = ListLines(screenHigh, sizes), *sizeValue = inWindow ? &s->windowSize : &s->resolution, size = FindOption(sizes, sizeCount, *sizeValue);
    float shape = inWindow ? 16.0f / 9.0f : (float)screenWide / fmaxf((float)screenHigh, 1.0f);
    for (int i = 0; i < sizeCount; i++) {
        if (i == 0 && inWindow) snprintf(sizeNames[i], sizeof(sizeNames[i]), "Two Thirds");
        else snprintf(sizeNames[i], sizeof(sizeNames[i]), i == 0 ? "Native, %d x %d" : "%d x %d", i == 0 ? screenWide : (int)roundf((float)sizes[i] * shape), i == 0 ? screenHigh : sizes[i]);
        sizeList[i] = sizeNames[i];
    }
    if (Choice(ROW, inWindow ? "Window Size" : "Resolution", sizeList, sizeCount, &size)) { *sizeValue = sizes[size]; changed = true; } y += gap;
    changed |= Slider(ROW, "Interface Size", &s->uiScale, 0.8f, 1.3f, 0.05f, TextFormat("%d %%", (int)roundf(s->uiScale * 100.0f))); y += gap;
    if (CanFillScreen()) {
        bool full = FillsScreen();
        if (Toggle(ROW, "Full Screen", &full)) { ChangeWindow(); changed = true; }
        y += gap;
    }
    changed |= Choice(ROW, "Camera", cameras, FOLLOW_MODE_COUNT, &s->camera); y += gap;
    changed |= Toggle(ROW, "Reduce Motion in Menus", &s->reduceMotion); y += gap;
    if (HasFlagOf1936()) {
        // Two models of the Hindenburg: the real one, and the one of the usual edition.
        changed |= Toggle(ROW, "Historical Models", &s->flagOf1936); y += gap;
    }
    END_SECTION();
    SECTION("Flight", flightRows);
    int mode = s->realistic ? 1 : 0;
    if (Choice(ROW, "Flight Model", modes, 2, &mode)) s->realistic = mode == 1;
    y += gap;
    changed |= Choice(ROW, "Units", units, 2, &s->units); y += gap;
    changed |= Slider(ROW, "Control Sensitivity", &s->sensitivity, 0.5f, 1.5f, 0.05f, TextFormat("%d %%", (int)roundf(s->sensitivity * 100.0f))); y += gap;
    changed |= Toggle(ROW, "Invert Climb and Dive", &s->invertPitch); y += gap;
    if (hints) { changed |= Toggle(ROW, "Show Control Hints", &s->showHelp); y += gap; }
    if (touchDevice) {
        END_SECTION();
        SECTION("Touch Controls", touchRows);
        if (HasTiltSensor()) { changed |= Choice(ROW, "Steering", steering, 2, &s->touchSteering); y += gap; }
        changed |= Toggle(ROW, "Left-Handed Layout", &s->swapTouchSides); y += gap;
        changed |= Slider(ROW, "Control Size", &s->touchSize, 0.8f, 1.4f, 0.05f, TextFormat("%d %%", (int)roundf(s->touchSize * 100.0f))); y += gap;
        changed |= Slider(ROW, "Control Opacity", &s->touchOpacity, 0.3f, 1.0f, 0.05f, TextFormat("%d %%", (int)roundf(s->touchOpacity * 100.0f))); y += gap;
    }
    if (Button((Rectangle){ x, y + 12.0f, width, gap - 8.0f }, "Restore Defaults", BUTTON_QUIET, true)) {
        Profile fresh;
        ResetProfile(&fresh);
        *s = fresh.settings;
        changed = true;
    }
    #undef SECTION
    #undef END_SECTION
    #undef ROW
    EndEnter();
    EndScroll();
    if (changed) ApplySettings();
}

// --- Best times ------------------------------------------------------------

static void DrawRecordTable(Rectangle area, int level, FlightModel model, int highlighted) {
    const Record *rows = profile.records[level][model];
    bool wide = area.width > 600.0f;
    float step = area.height / (float)(RECORDS_PER_LEVEL + 1), size = fminf(17.0f, step * 0.52f), pad = (step - size) * 0.5f;
    float pilot = area.x + 78.0f, aircraft = area.x + area.width * (wide ? 0.40f : 0.48f), date = area.x + area.width * 0.72f, right = area.x + area.width - 16.0f;
    DrawLabel("Pilot", pilot, area.y + pad, size * 0.9f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
    DrawLabel("Aircraft", aircraft, area.y + pad, size * 0.9f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
    if (wide) DrawLabel("Date", date, area.y + pad, size * 0.9f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_RIGHT);
    DrawLabel("Time", right, area.y + pad, size * 0.9f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_RIGHT);
    if (rows[0].time <= 0.0f) {
        DrawHairline(area.x + 16.0f, area.y + step, area.width - 32.0f);
        DrawLabel(TextFormat("Nobody Has Finished This Mission in %s Mode", model == MODEL_REALISTIC ? "Realistic" : "Assisted"), area.x + area.width * 0.5f, area.y + area.height * 0.40f, 20.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
        DrawLabel(TextFormat("Time to Beat for Gold: %s", FormatTime(GetLevel(level)->medals[0])), area.x + area.width * 0.5f, area.y + area.height * 0.40f + 32.0f, 17.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_CENTER);
        return;
    }
    for (int i = 0; i < RECORDS_PER_LEVEL && rows[i].time > 0.0f; i++) {
        const Record *record = &rows[i];
        Rectangle r = { area.x, area.y + step * (float)(i + 1), area.width, step };
        bool lit = i == highlighted;
        DrawHairline(r.x + 16.0f, r.y, r.width - 32.0f);
        if (lit) FillRound((Rectangle){ r.x + 4.0f, r.y + 1.0f, r.width - 8.0f, r.height - 2.0f }, 8.0f, COLOR_IVORY);
        Color text = lit ? COLOR_INK : COLOR_IVORY, quiet = lit ? COLOR_INK : COLOR_MUTED;
        float y = r.y + pad;
        DrawLabel(TextFormat("%d", i + 1), r.x + 38.0f, y, size, quiet, WEIGHT_REGULAR, ALIGN_RIGHT);
        DrawMedal((Vector2){ r.x + 58.0f, r.y + r.height * 0.5f }, fminf(8.0f, step * 0.3f), GetMedal(GetLevel(level), record->time));
        DrawLabel(record->name, pilot, y, size, text, WEIGHT_BOLD, ALIGN_LEFT);
        DrawLabel(GetAircraft(record->aircraft)->name, aircraft, y, size, quiet, WEIGHT_REGULAR, ALIGN_LEFT);
        if (wide && record->date > 0) DrawLabel(TextFormat("%04d-%02d-%02d", record->date / 10000, record->date / 100 % 100, record->date % 100), date, y, size, quiet, WEIGHT_REGULAR, ALIGN_RIGHT);
        DrawLabel(FormatTime(record->time), right, y, size, text, WEIGHT_BOLD, ALIGN_RIGHT);
    }
}

static void DrawRecords(float dt) {
    static const char *names[MAX_LEVELS];
    static const char *const models[FLIGHT_MODEL_COUNT] = { "Assisted", "Realistic" };
    DrawMenuBackdrop(dt);
    DrawMenuShade(0.84f);
    for (int i = 0; i < GetLevelCount(); i++) names[i] = GetLevel(i)->name;
    Rectangle area = GetCanvasArea();
    if (Header("Best Times", area)) CloseRecords();
    Enter(1);
    float width = fminf(area.width - 60.0f, 860.0f), x = area.x + (area.width - width) * 0.5f, y = area.y + 72.0f, row = GetRowHeight();
    DrawPanel((Rectangle){ x, y, width, area.height - 92.0f }, 0.88f);
    float half = width * 0.5f;
    Choice((Rectangle){ x, y + 4.0f, half, row }, TextFormat("Mission %d", recordsLevel + 1), names, GetLevelCount(), &recordsLevel);
    int model = (int)recordsModel;
    if (Choice((Rectangle){ x + half, y + 4.0f, half, row }, "Flight Model", models, FLIGHT_MODEL_COUNT, &model)) recordsModel = (FlightModel)model;
    const Logbook *log = &profile.logbook[recordsLevel];
    float bottom = area.y + area.height - 20.0f;
    DrawRecordTable((Rectangle){ x, y + row + 8.0f, width, bottom - 36.0f - y - row - 8.0f }, recordsLevel, recordsModel, -1);
    DrawHairline(x + 16.0f, bottom - 34.0f, width - 32.0f);
    DrawLabel(log->flights == 0 ? "Not Flown Yet" : TextFormat("Flown %d %s, Finished %d", log->flights, log->flights == 1 ? "Time" : "Times", log->wins), x + 16.0f, bottom - 26.0f, 16.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
    EndEnter();
}

// --- Help ------------------------------------------------------------------

static void DrawHelp(float dt) {
    static const char *const rows[][4] = {
        { "Climb and Dive", "Space / Shift", "Left Stick", "Stick Down / Up" },
        { "Turn", "A / D", "Left Stick", "Stick Left / Right" },
        { "Throttle", "W / S", "Triggers", "Right Slider" },
        { "Rudder", "Q / E", "Bumpers", "Arrow Buttons" },
        { "Brake", "B", "Circle / B", "BRAKE" },
        { "Flaps, Landing Gear", "F, G", "Square, Triangle", "FLAPS, GEAR" },
        { "Look Around", "Arrow Keys", "Right Stick", "Drag the Sky" },
        { "Camera", "C", "D-Pad Up", "Camera Button" },
        { "Restart, Pause", "R, P", "Select, Start", "Pause Button" },
    };
    if (settingsReturn == SCREEN_PAUSE) ClearBackground(COLOR_INK);
    else DrawMenuBackdrop(dt);
    DrawMenuShade(0.88f);
    Rectangle area = GetCanvasArea();
    if (Header("How to Fly", area)) OpenScreen(settingsReturn);
    Enter(1);
    // Only the controls of this device: keys on a computer, fingers on a phone.
    enum { KEYS = 1, GAMEPAD, TOUCH };
    static const char *const heads[4] = { "", "Keyboard", "Gamepad", "Touch" };
    bool phone = IsPhone(), pad = !phone || IsGamepadConnected();
    int columns[2] = { phone ? TOUCH : KEYS, GAMEPAD }, columnCount = pad ? 2 : 1;
    float width = fminf(area.width - 40.0f, 860.0f), x = area.x + (area.width - width) * 0.5f, y = area.y + 72.0f;
    float first = x + 16.0f + width * (pad ? 0.38f : 0.5f), between = width * 0.31f;
    DrawPanel((Rectangle){ x, y, width, 32.0f + 34.0f * (float)COUNT_OF(rows) + 64.0f }, 0.88f);
    for (int c = 0; c < columnCount; c++) DrawLabel(heads[columns[c]], first + between * (float)c, y + 8.0f, 16.0f, COLOR_MUTED, WEIGHT_BOLD, ALIGN_LEFT);
    y += 32.0f;
    for (int i = 0; i < COUNT_OF(rows); i++) {
        DrawHairline(x + 16.0f, y, width - 32.0f);
        DrawLabel(rows[i][0], x + 16.0f, y + 9.0f, 16.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
        for (int c = 0; c < columnCount; c++) DrawLabel(rows[i][columns[c]], first + between * (float)c, y + 9.0f, 16.0f, COLOR_IVORY, WEIGHT_REGULAR, ALIGN_LEFT);
        y += 34.0f;
    }
    DrawHairline(x + 16.0f, y, width - 32.0f);
    y += 12.0f;
    float column = (width - 56.0f) * 0.5f;
    DrawParagraph("Assisted: The Aircraft Levels Itself, Coordinates Its Turns and Avoids Stalls. Helicopters Hover When You Let Go.", x + 16.0f, y, column, 15.0f, COLOR_IVORY, ALIGN_LEFT);
    DrawParagraph("Realistic: You Fly Every Axis. Watch Your Speed, Use the Rudder and Land Gently, Below 3 m/s.", x + 40.0f + column, y, column, 15.0f, COLOR_IVORY, ALIGN_LEFT);
}

// --- Flight ----------------------------------------------------------------

static void HandleMissionEvents(unsigned events) {
    if (events & EVENT_TASK_DONE) {
        int done = mission.current - 1;
        const Task *task = &mission.level->tasks[done >= 0 ? done : 0];
        if (task->type == TASK_RING) {
            AddRingBurst(mission.targets[done], GetRingNormal(task), task->radius);
            PlaySoundEffect(SOUND_RING);
        } else {
            PlaySoundEffect(SOUND_CHECKPOINT);
        }
        if (task->type == TASK_DROP && world.objects[world.objectCount - 1].type != OBJECT_PARCEL) AddWaterDrop(flight.position, flight.velocity);
        if (!(events & EVENT_WON)) ShowMessage(TextFormat("%d of %d", mission.current, mission.taskCount), COLOR_GOLD);
        VibrateGamepad(0.25f, 0.12f);
        VibratePhone(25);
    }
    if (events & EVENT_CLIPPED) {
        PlaySoundEffect(SOUND_CLIP);
        ShowMessage("Ring Clipped, 3 s Penalty", COLOR_RED);
        VibrateGamepad(0.6f, 0.2f);
        VibratePhone(60);
    }
    if (events & EVENT_TOUCHDOWN) {
        PlaySoundEffect(SOUND_TOUCHDOWN);
        if (mission.state == MISSION_RUNNING && flight.touchdownSink > 0.2f) {
            const char *grade = flight.touchdownSink < 1.0f ? "Soft" : flight.touchdownSink < 2.0f ? "Good" : "Hard";
            ShowMessage(TextFormat("%s Touchdown, %.1f m/s", grade, (double)flight.touchdownSink), flight.touchdownSink < 2.0f ? COLOR_GREEN : COLOR_GOLD);
        }
        VibrateGamepad(0.3f, 0.15f);
    }
    if (events & EVENT_WON) {
        PlaySoundEffect(SOUND_WIN);
        ShowMessage("Mission Complete", COLOR_GREEN);
        PlayMusic(MUSIC_FINISH);
        if (watching) return;       // The times are only for those who fly.
        FlightModel model = GetFlightModel(&profile.settings);
        bestBefore = GetBestTime(&profile, selectedLevel, model);
        recordRank = GetRecordRank(&profile, selectedLevel, model, GetMissionTime(&mission));
        KeepAircraftTime(&profile, selectedLevel, model, selectedAircraft, GetMissionTime(&mission));
        profile.logbook[selectedLevel].flights++;
        profile.logbook[selectedLevel].wins++;
        SaveScores(&profile, selectedLevel);
    }
    if (events & EVENT_LOST) {
        if (!watching) { profile.logbook[selectedLevel].flights++; SaveScores(&profile, selectedLevel); }
        PlaySoundEffect(SOUND_LOSE);
        PlayMusic(MUSIC_LOST);
    }
}

static void HandleCrash(void) {
    if (flight.crash == CRASH_NONE || wreckHidden) return;
    bool water = flight.crash == CRASH_WATER;
    float speed = Vector3Length(flight.velocity);
    bool violent = speed > 22.0f || flight.crash == CRASH_TERRAIN || flight.crash == CRASH_OBSTACLE;
    if (violent || water) AddExplosion(flight.position, flight.velocity, water);
    wreckHidden = violent || water;
    PlaySoundEffect(water ? SOUND_SPLASH : SOUND_CRASH);
    VibrateGamepad(1.0f, 0.5f);
    VibratePhone(250);
}

// Continues the motion of the last two steps, so that it is smooth at any refresh rate.
static World GetSmoothWorld(float t) {
    World shown = world;
    for (int i = 0; i < world.objectCount && i < previousCount; i++) {     // A parcel may have just appeared.
        shown.objects[i].position = Vector3Lerp(previousObjects[i], world.objects[i].position, t);
        shown.objects[i].heading = previousHeadings[i] + WrapAngle(world.objects[i].heading - previousHeadings[i]) * t;
    }
    return shown;
}

static void DrawFlightScene(float dt, Vector2 look, bool frozen) {
    static World shownWorld;
    // A little ahead of the last step, up to this very moment: showing the past
    // would add a whole step of delay to the controls.
    float t = 1.0f + Saturate(stepTime / FLIGHT_STEP);
    if (frozen || flight.crash != CRASH_NONE) t = 1.0f;
    shownWorld = GetSmoothWorld(t);
    Flight shown = flight;
    shown.position = Vector3Lerp(previousFlight.position, flight.position, t);
    shown.attitude = QuaternionSlerp(previousFlight.attitude, flight.attitude, t);
    shown.ground.height = Lerp(previousFlight.ground.height, flight.ground.height, t);
    if (fabsf(previousFlight.ground.height - flight.ground.height) > 1.0f) shown.ground.height = flight.ground.height;
    AircraftPose pose = GetFlightPose(&shown);
    bool ended = mission.state == MISSION_WON || mission.state == MISSION_LOST;
    if (!frozen) {
        UpdateEffects(&shownWorld, &shown, &pose, dt);
        UpdateFollowCamera(&follow, &shown, &shownWorld, look, ended, dt);
    }
    SceneView view = { .world = &shownWorld, .mission = &mission, .flight = &shown, .pose = pose, .camera = follow.view,
                       .inCockpit = follow.mode == CAMERA_COCKPIT && !ended, .hideAircraft = wreckHidden };
    RenderScene(&view);
}

static bool UsesTouch(void) { return ShowsTouchControls(IsPhone(), watching ? demoDevice : GetFlightDevice()); }

static void DrawBriefing(bool touching) {
    const LevelDef *level = mission.level;
    Rectangle area = GetCanvasArea();
    float width = 600.0f, height = 160.0f, x = area.x + (area.width - width) * 0.5f, y = area.y + (touching ? 116.0f : 92.0f);
    float alpha = SmoothStep(0.0f, 0.2f, screenTime);
    y -= (1.0f - alpha) * 8.0f;
    FillRound((Rectangle){ x, y, width, height }, 16.0f, WithAlpha(COLOR_INK, 0.86f * alpha));
    DrawLabel(level->name, x + width * 0.5f, y + 22.0f, 30.0f, WithAlpha(COLOR_IVORY, alpha), WEIGHT_BOLD, ALIGN_CENTER);
    DrawParagraph(level->briefing, x + 40.0f, y + 66.0f, width - 80.0f, 18.0f, WithAlpha(COLOR_IVORY, alpha), ALIGN_CENTER);
    DrawLabel(watching ? "Watch the Controls. The Autopilot Flies" : touching ? "Touch the Controls to Start" : "Move Any Control to Start", x + width * 0.5f, y + height - 38.0f, 18.0f, WithAlpha(COLOR_ACTION, alpha), WEIGHT_BOLD, ALIGN_CENTER);
}

#define HINTS_HEIGHT 184.0f        // From the bottom of the screen.

static void DrawControlHints(void) {
    if (watching || !profile.settings.showHelp || mission.time > 25.0f || !ShowsControlHints(IsPhone(), GetFlightDevice())) return;
    Rectangle area = GetCanvasArea();
    float x = area.x + 20.0f, y = area.y + area.height - 34.0f;
    bool pad = GetFlightDevice() == DEVICE_GAMEPAD;
    typedef struct Hint { const char *key, *action; } Hint;
    static const Hint keyboard[] = { { "W S", "Throttle" }, { "A D", "Turn" }, { "Space Shift", "Climb, Dive" }, { "Q E", "Rudder" }, { "C", "Camera" }, { "P", "Pause" } };
    static const Hint gamepad[] = { { "Triggers", "Throttle" }, { "Left Stick", "Fly" }, { "Bumpers", "Rudder" }, { "Up", "Camera" }, { "Start", "Pause" } };
    const Hint *hints = pad ? gamepad : keyboard;
    int count = pad ? COUNT_OF(gamepad) : COUNT_OF(keyboard);
    FillRound((Rectangle){ x - 12.0f, y - 28.0f * (float)(count - 1) - 10.0f, 200.0f, 28.0f * (float)count + 16.0f }, 14.0f, WithAlpha(COLOR_INK, 0.55f));
    for (int i = count - 1; i >= 0; i--) {
        DrawKeyHint(x, y, hints[i].key, hints[i].action, NULL);
        y -= 28.0f;
    }
}

static void DrawDemoSign(bool touching) {
    if (mission.state != MISSION_RUNNING) return;
    Rectangle area = GetCanvasArea();
    const char *text = TextFormat("Autopilot, %s", GetAircraft(selectedAircraft)->name);
    // Right below the clock, which grows with a time limit or a radar. A phone has the speed close to it.
    float size = touching ? 14.0f : 15.0f, height = touching ? 22.0f : 26.0f, width = MeasureLabel(text, size, WEIGHT_BOLD) + 24.0f;
    float x = area.x + 8.0f, y = area.y + (touching ? 84.0f : 90.0f) + (GetTimeLeft(&mission) >= 0.0f ? 24.0f : 0.0f) + (mission.level->radars[0].radius > 0.0f ? 22.0f : 0.0f);
    FillRound((Rectangle){ x, y, width, height }, height * 0.5f, COLOR_ACCENT);
    DrawLabel(text, x + width * 0.5f, y + (height - size) * 0.5f - 0.5f, size, COLOR_INK, WEIGHT_BOLD, ALIGN_CENTER);
}

static void UpdateFlight(float dt) {
    bool touching = UsesTouch();
    touch = (TouchState){ .pilot.throttleSet = -1.0f };
    Settings demoSettings = GetDemoSettings(&profile.settings);
    const Settings *settings = watching ? &demoSettings : &profile.settings;
    if (touching) touch = watching ? WatchTouch(settings) : ReadTouch(settings, &flight, GetTilt());
    // The autopilot shows a gamepad on this phone, so there is no button to touch. Any tap pauses.
    static bool tapped;
    bool tapping = watching && !touching && IsPhone() && GetTouchPointCount() > 0;
    if (tapping && !tapped && screenTime > 0.25f) touch.active = touch.pause = true;
    tapped = tapping;
    FlightInput input = GetFlightInput(&profile.settings, &touch, dt);
    bool ended = mission.state == MISSION_WON || mission.state == MISSION_LOST;

    if (watching && mission.state == MISSION_READY && screenTime > 3.5f) mission.state = MISSION_RUNNING;
    if (mission.state == MISSION_READY && screenTime > 0.25f && input.anyControl && !input.pause && !input.camera) mission.state = MISSION_RUNNING;
    if (input.camera && !ended) {
        follow.mode = (FollowMode)(((int)follow.mode + 1) % FOLLOW_MODE_COUNT);
        profile.settings.camera = (int)follow.mode;
        PlaySoundEffect(SOUND_MOVE);
        ShowMessage(GetCameraName(follow.mode), COLOR_IVORY);
    }
    if (input.restart) { PlaySoundEffect(SOUND_CONFIRM); AskFor(CHANGE_RETRY); }
    if ((input.pause || leftApp) && !ended) { PlaySoundEffect(SOUND_BACK); OpenScreen(SCREEN_PAUSE); SaveProfile(&profile); }
    if (input.help) profile.settings.showHelp = !profile.settings.showHelp;

    HoldPresses(&presses, &input.pilot);
    unsigned events = 0U;
    CrashReason crashBefore = flight.crash;
    bool gearBefore = flight.gearDown, flapsBefore = flight.flapsDown;
    stepTime += dt;
    while (stepTime >= FLIGHT_STEP) {
        stepTime -= FLIGHT_STEP;
        RememberState();
        TakePresses(&presses, &input.pilot);
        if (watching && mission.state != MISSION_READY) input.pilot = StepDemo(&demo, settings, &mission, &world, &flight);
        if (!watching || mission.state != MISSION_READY) StepMission(&mission, &world, &flight, input.pilot);
        events |= mission.events;
    }
    if (flight.crash != CRASH_NONE && crashBefore == CRASH_NONE) HandleCrash();
    if (gearBefore != flight.gearDown || flapsBefore != flight.flapsDown) PlaySoundEffect(SOUND_SWITCH);
    HandleMissionEvents(events);
    warningTimer -= dt;
    if (mission.exposed && mission.state == MISSION_RUNNING && warningTimer <= 0.0f) {
        PlaySoundEffect(SOUND_WARNING);
        warningTimer = 0.62f;
    }
    UpdateMessages(dt);
    SetFlightAudio(mission.state == MISSION_WON && mission.endTimer > 4.0f ? NULL : &flight, follow.mode == CAMERA_COCKPIT && !ended);

    DrawFlightScene(dt, input.look, false);
    float corner = watching && !touching ? DEMO_HEIGHT : settings->showHelp && ShowsControlHints(IsPhone(), GetFlightDevice()) ? HINTS_HEIGHT : 0.0f;
    HudView hud = { &flight, &mission, &world, settings, follow.view, touching, GetTouchMargin(settings), corner };
    DrawHud(&hud);
    if (touching && !ended) DrawTouchControls(settings, &flight);
    if (watching && !ended) DrawDemoControls(&demo, settings);
    if (watching && !ended) DrawDemoSign(touching);
    DrawControlHints();
    if (mission.state == MISSION_READY) DrawBriefing(touching);
    if (ended && change == CHANGE_NONE && mission.endTimer > (mission.state == MISSION_WON ? 2.0f : 1.8f)) {
        bool typing = !watching && mission.state == MISSION_WON && recordRank >= 0;
        snprintf(nameText, sizeof(nameText), "%s", profile.lastName);
        OpenScreen(typing ? SCREEN_NAME : SCREEN_RESULT);
    }
}

// Keeps the world alive behind the panels that follow a mission.
static void DrawEndedFlight(float dt, float shade) {
    stepTime += dt;
    PilotInput idle = { .throttleSet = -1.0f, .brake = true };
    while (stepTime >= FLIGHT_STEP) {
        stepTime -= FLIGHT_STEP;
        RememberState();
        StepMission(&mission, &world, &flight, idle);
    }
    SetFlightAudio(NULL, false);
    DrawFlightScene(dt, (Vector2){ 0 }, false);
    Vector2 size = GetCanvasSize();
    FillRect((Rectangle){ 0.0f, 0.0f, size.x, size.y }, WithAlpha(COLOR_INK, shade * SmoothStep(0.0f, 0.4f, screenTime)));
}

static void DrawPause(float dt) {
    SetFlightAudio(NULL, false);
    DrawFlightScene(dt, (Vector2){ 0 }, true);
    Vector2 size = GetCanvasSize();
    FillRect((Rectangle){ 0.0f, 0.0f, size.x, size.y }, WithAlpha(COLOR_INK, 0.62f * SmoothStep(0.0f, 0.18f, screenTime)));
    Rectangle area = GetCanvasArea();
    Enter(0);
    const float h = GetRowHeight() > 50.0f ? 56.0f : 46.0f, gap = h + 8.0f, tall = 104.0f + gap * 6.0f + 12.0f;
    float width = 336.0f, x = area.x + (area.width - width) * 0.5f, y = area.y + (area.height - tall) * 0.5f;
    DrawPanel((Rectangle){ x - 20.0f, y, width + 40.0f, tall }, 0.92f);
    DrawLabel("Paused", x + width * 0.5f, y + 20.0f, 32.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
    DrawLabel(TextFormat("%s, %s", mission.level->name, FormatTime(GetMissionTime(&mission))), x + width * 0.5f, y + 64.0f, 16.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_CENTER);
    y += 104.0f;
    if (Button((Rectangle){ x, y, width, h }, "Resume", BUTTON_PRIMARY, true)) AskFor(CHANGE_RESUME);
    if (Button((Rectangle){ x, y + gap, width, h }, watching ? "Watch Again" : "Restart Mission", BUTTON_NORMAL, true)) AskFor(CHANGE_RETRY);
    if (watching && Button((Rectangle){ x, y + gap * 2.0f, width, h }, "Fly It Yourself", BUTTON_NORMAL, true)) { watching = false; AskFor(CHANGE_RETRY); }
    // Nobody needs help to watch.
    if (!watching && Button((Rectangle){ x, y + gap * 2.0f, width, h }, "How to Fly", BUTTON_NORMAL, true)) { settingsReturn = SCREEN_PAUSE; OpenScreen(SCREEN_HELP); }
    if (Button((Rectangle){ x, y + gap * 3.0f, width, h }, "Change Aircraft", BUTTON_NORMAL, true)) OpenScreen(SCREEN_CHOICE);
    if (Button((Rectangle){ x, y + gap * 4.0f, width, h }, "Settings", BUTTON_NORMAL, true)) { settingsReturn = SCREEN_PAUSE; OpenScreen(SCREEN_SETTINGS); }
    if (Button((Rectangle){ x, y + gap * 5.0f, width, h }, "Leave Mission", BUTTON_QUIET, true)) OpenScreen(SCREEN_LEVELS);
    EndEnter();
}

static void DrawResult(float dt) {
    DrawEndedFlight(dt, 0.55f);
    Rectangle area = GetCanvasArea();
    bool won = mission.state == MISSION_WON;
    FlightModel model = GetFlightModel(&profile.settings);
    bool table = won && !watching && GetBestTime(&profile, selectedLevel, model) > 0.0f;
    float width = fminf(area.width - 40.0f, table ? 880.0f : 520.0f), row = GetRowHeight() > 50.0f ? 56.0f : 46.0f, height = fminf(area.height - 24.0f, 254.0f + (row + 8.0f) * 3.0f + 16.0f);
    float x = area.x + (area.width - width) * 0.5f, y = area.y + (area.height - height) * 0.5f;
    Enter(0);
    DrawPanel((Rectangle){ x, y, width, height }, 0.93f);
    float left = table ? width * 0.40f : width, middle = x + left * 0.5f;
    float time = GetMissionTime(&mission);
    if (won) {
        int medal = GetMedal(mission.level, time);
        // The clock runs up to the time, and then the medal drops into place.
        const float medalAt = 0.75f;
        bool still = profile.settings.reduceMotion;
        float counted = still ? 1.0f : EaseOut((screenTime - 0.12f) / (medalAt - 0.12f)), drop = still ? 1.0f : Saturate((screenTime - medalAt) / 0.28f);
        if (medal < 3 && screenTime >= medalAt && screenTime - dt < medalAt) PlaySoundEffect(SOUND_CHECKPOINT);
        if (drop > 0.0f || medal > 2) DrawMedal((Vector2){ middle, y + 72.0f }, 40.0f * (medal > 2 ? 1.0f : 1.0f + 0.9f * (1.0f - EaseOut(drop)) - 0.10f * sinf(drop * PI)), medal);
        DrawLabel(medal < 3 ? TextFormat("%s Medal", GetMedalName(medal)) : "Mission Complete", middle, y + 128.0f, 24.0f, medal < 3 ? WithAlpha(GetMedalColor(medal), drop) : COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
        DrawLabel(FormatTime(time * counted), middle, y + 158.0f, 44.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
        const char *note = watching ? "Flown by the Autopilot, So It Is Not Saved" : mission.penalty > 0.0f ? TextFormat("Includes %d s of Penalties", (int)mission.penalty) : bestBefore > 0.0f && time < bestBefore ? TextFormat("%.2f s Faster Than Your Best", (double)(bestBefore - time)) : medal > 0 ? TextFormat("%s From %s", GetMedalName(medal - 1), FormatTime(mission.level->medals[medal - 1])) : TextFormat("%.2f s Under the Gold Time", (double)(mission.level->medals[0] - time));
        DrawLabel(note, middle, y + 210.0f, 15.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_CENTER);
    } else {
        DrawLabel("Mission Failed", middle, y + 56.0f, 38.0f, COLOR_RED, WEIGHT_BOLD, ALIGN_CENTER);
        DrawParagraph(mission.result != NULL ? mission.result : "", x + 40.0f, y + 112.0f, left - 80.0f, 20.0f, COLOR_IVORY, ALIGN_CENTER);
        DrawLabel(TextFormat("Objectives Done: %d of %d", mission.current, mission.taskCount), middle, y + 172.0f, 16.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_CENTER);
    }
    float buttons = left - 48.0f, bx = x + 24.0f, step = row + 8.0f, by = y + height - 20.0f - row;
    bool hasNext = selectedLevel + 1 < GetLevelCount();
    if (watching) {
        if (Button((Rectangle){ bx, by - step * 2.0f, buttons, row }, "Fly It Yourself", BUTTON_PRIMARY, true)) OpenChoice(false);
    } else if (won && hasNext) {
        if (Button((Rectangle){ bx, by - step * 2.0f, buttons, row }, "Next Mission", BUTTON_PRIMARY, true)) { selectedLevel++; OpenChoice(false); }
    } else if (!won) {
        if (Button((Rectangle){ bx, by - step * 2.0f, buttons, row }, "Try Again", BUTTON_PRIMARY, true)) AskFor(CHANGE_RETRY);
    }
    // After "Try Again" there is no need to offer the same flight twice.
    bool again = won || watching;
    float half = again ? (buttons - 8.0f) * 0.5f : buttons;
    if (again && Button((Rectangle){ bx, by - step, half, row }, watching ? "Watch Again" : "Fly Again", BUTTON_NORMAL, true)) AskFor(CHANGE_RETRY);
    if (Button((Rectangle){ bx + buttons - half, by - step, half, row }, "Change Aircraft", BUTTON_NORMAL, true)) OpenScreen(SCREEN_CHOICE);
    if (Button((Rectangle){ bx, by, buttons, row }, "Missions", BUTTON_NORMAL, true)) OpenScreen(SCREEN_LEVELS);
    if (table) DrawRecordTable((Rectangle){ x + left, y + 12.0f, width - left - 12.0f, height - 28.0f }, selectedLevel, model, recordRank);
    EndEnter();
}

// --- Name entry ------------------------------------------------------------

static void AppendName(char c) {
    size_t length = strlen(nameText);
    if (length >= NAME_LENGTH || (c == ' ' && length == 0)) return;
    nameText[length] = c;
    nameText[length + 1] = '\0';
    PlaySoundEffect(SOUND_TYPE);
}

static void EraseName(int count) {
    size_t length = strlen(nameText);
    if (count > 0 && length > 0) PlaySoundEffect(SOUND_ERASE);
    while (count-- > 0 && length > 0) nameText[--length] = '\0';
}

static void SaveName(void) {
    CleanName(nameText);
    if (nameText[0] == '\0') snprintf(nameText, sizeof(nameText), "Pilot");
    snprintf(profile.lastName, sizeof(profile.lastName), "%s", nameText);
    Record record = { .aircraft = selectedAircraft, .time = GetMissionTime(&mission), .date = GetToday() };
    memcpy(record.name, nameText, sizeof(record.name));
    recordRank = AddRecord(&profile, selectedLevel, GetFlightModel(&profile.settings), record);
    if (!SaveScores(&profile, selectedLevel)) ShowMessage("The Record Could Not Be Saved", COLOR_RED);
    SaveProfile(&profile);     // The name of the pilot.
    OpenScreen(SCREEN_RESULT);
}

static void DrawNameEntry(float dt, const MenuInput *input) {
    static const char *const keys = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.! ";
    DrawEndedFlight(dt, 0.55f);
    for (const char *c = input->typed; *c != '\0'; c++) AppendName(*c);
    EraseName(input->erase);
    Rectangle area = GetCanvasArea();
    const float cell = 60.0f, high = GetRowHeight() > 50.0f ? 56.0f : 48.0f;
    float width = 640.0f, height = 224.0f + (high + 4.0f) * 4.0f, x = area.x + (area.width - width) * 0.5f, y = area.y + (area.height - height) * 0.5f;
    Enter(0);
    DrawPanel((Rectangle){ x, y, width, height }, 0.94f);
    static const char *const places[RECORDS_PER_LEVEL] = { "Best Time", "Second Best Time", "Third Best Time", "Fourth Best Time", "Fifth Best Time", "Sixth Best Time", "Seventh Best Time", "Eighth Best Time", "Ninth Best Time", "Tenth Best Time" };
    DrawLabel(places[recordRank >= 0 && recordRank < RECORDS_PER_LEVEL ? recordRank : 0], x + width * 0.5f, y + 16.0f, 28.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
    DrawLabel(TextFormat("%s, %s", mission.level->name, FormatTime(GetMissionTime(&mission))), x + width * 0.5f, y + 50.0f, 17.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_CENTER);
    Rectangle field = { x + 130.0f, y + 80.0f, width - 260.0f, 52.0f };
    FillRound(field, 8.0f, COLOR_RAISED);
    float textWidth = MeasureLabel(nameText, 32.0f, WEIGHT_BOLD), middle = field.x + field.width * 0.5f;
    DrawLabel(nameText, middle, field.y + 11.0f, 32.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_CENTER);
    if (nameText[0] == '\0') DrawLabel("Your Name", middle, field.y + 15.0f, 22.0f, WithAlpha(COLOR_MUTED, 0.7f), WEIGHT_REGULAR, ALIGN_CENTER);
    else if (fmodf(appTime, 1.0f) < 0.55f && strlen(nameText) < NAME_LENGTH) FillRound((Rectangle){ middle + textWidth * 0.5f + 3.0f, field.y + 12.0f, 3.0f, 30.0f }, 1.5f, COLOR_ACCENT);

    // Save comes first, so that Enter works right after typing.
    float bottom = y + height - 16.0f - high;
    if (Button((Rectangle){ x + width * 0.5f + 6.0f, bottom, 240.0f, high }, "Save", BUTTON_PRIMARY, true)) SaveName();
    // Holding this key erases like holding a real one.
    Rectangle eraseArea = { x + width * 0.5f - 246.0f, bottom, 240.0f, high };
    static int heldKey = -1;
    int heldNow = -1;
    WidgetState erase = TouchArea(eraseArea, true, false);
    FillRound(GetPressedArea(eraseArea, erase.press), 10.0f, MixColor(COLOR_RAISED, COLOR_IVORY, erase.glow));
    DrawLabel("Erase", eraseArea.x + 120.0f, bottom + (high - 20.0f) * 0.5f, 20.0f, MixColor(COLOR_IVORY, COLOR_INK, erase.glow), WEIGHT_BOLD, ALIGN_CENTER);
    if (erase.held) heldNow = 100;
    else if (erase.clicked && !input->released) EraseName(1);
    const float startX = x + (width - cell * 10.0f) * 0.5f;
    for (int i = 0; keys[i] != '\0'; i++) {
        Rectangle r = { startX + cell * (float)(i % 10) + 2.5f, y + 144.0f + (high + 4.0f) * (float)(i / 10), cell - 5.0f, high };
        WidgetState state = TouchArea(r, true, false);
        FillRound(GetPressedArea(r, state.press), 8.0f, MixColor(COLOR_PANEL, COLOR_IVORY, state.glow));
        Color text = MixColor(COLOR_IVORY, COLOR_INK, state.glow);
        if (keys[i] == ' ') DrawLabel("Space", r.x + r.width * 0.5f, r.y + (high - 15.0f) * 0.5f, 15.0f, text, WEIGHT_BOLD, ALIGN_CENTER);
        else DrawLabel(TextFormat("%c", keys[i]), r.x + r.width * 0.5f, r.y + (high - 22.0f) * 0.5f, 22.0f, text, WEIGHT_BOLD, ALIGN_CENTER);
        if (state.held) heldNow = i;
        else if (state.clicked && !input->released) AppendName(keys[i]);
    }
    if (heldNow != heldKey) holdRepeat = (KeyRepeat){ 0 };
    heldKey = heldNow;
    int times = StepKeyRepeat(&holdRepeat, heldNow >= 0, dt);
    for (int i = 0; i < times; i++) {
        if (heldNow == 100) EraseName(1);
        else if (heldNow >= 0) AppendName(keys[heldNow]);
    }
    EndEnter();
}

// --- Loop ------------------------------------------------------------------

static void DrawLoading(float dt) {
    ClearBackground(COLOR_INK);
    float goal = loadStage == LOAD_PLANNING ? 0.72f : loadStage == LOAD_FINISHING ? 0.92f : 1.0f;
    loadShown = Approach(loadShown, goal, dt * (loadStage == LOAD_READY ? 3.0f : 1.4f));
    if (loadStage == LOAD_READY && loadShown >= 1.0f) AskFor(CHANGE_START);
    Vector2 size = GetCanvasSize();
    const LevelDef *level = GetLevel(selectedLevel);
    float width = 720.0f, height = width / CHART_ASPECT, x = (size.x - width) * 0.5f, y = (size.y - height - 84.0f) * 0.5f;
    DrawMissionChart((Rectangle){ x, y, width, height }, selectedLevel, loadShown);
    DrawLabel(level->name, x, y + height + 18.0f, 32.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(TextFormat("Preparing %s", GetMapName(level->map)), x, y + height + 58.0f, 18.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
}

// Keeps up with the screen. First it paints fewer pixels and, if that is not
// enough, a simpler scene. It never drops below 60 images to reach a faster screen.
static void WatchPerformance(float dt) {
    static float wait, calm;            // Seconds since the last look, and flying with a lot of room to spare.
    static Quality most = QUALITY_ULTRA;
    static Screen watched = SCREEN_TITLE;
    if (profile.settings.quality >= 0) { SetRenderResolution(1.0f); return; }
    if (!IsPhone() && !IsWindowFocused()) { wait = 0.0f; return; }      // The system slows down a window behind another one.
    bool flying = screen == SCREEN_FLIGHT && loadStage == LOAD_NONE;
    if (IsWebPage() && loadStage != LOAD_NONE) { ForgetFrameWork(); wait = -0.5f; return; }    // A page loads between its images, so they are late.
    if (!flying && calm > 15.0f && automaticQuality < most) {
        // The first measure was too careful. A better image starts between two flights, where nobody notices the change.
        calm = 0.0f;
        profile.settings.balanced = (int)++automaticQuality;
        SetRenderQuality(automaticQuality);
    }
    wait += dt;
    if (wait < 0.5f) return;
    wait = 0.0f;
    float work = GetFrameWork(), load = work / (fmaxf(GetWantedPeriod(), 1.0f / 60.0f) * 0.80f), share = GetRenderResolution();
    if (work <= 0.0f) return;
    if (flying) calm = share >= 1.0f && load < 0.38f ? calm + 0.5f : 0.0f;
    // After painting fewer pixels, looks if it was worth it. If not, they come back.
    static float triedWork, triedShare, useless;     // `useless`: seconds left without trying again.
    if (screen != watched) { watched = screen; triedWork = useless = 0.0f; return; }
    useless = fmaxf(useless - 0.5f, 0.0f);
    if (triedWork > 0.0f) {
        bool helped = DidPixelsHelp(triedWork, triedShare, work, share);
        triedWork = 0.0f;
        if (!helped) {
            SetRenderResolution(1.0f);
            ForgetFrameWork();
            useless = 30.0f;
            return;
        }
    }
    if (load < 0.70f) SetRenderResolution(share + 0.05f);
    if (load <= 1.0f) return;
    float least = automaticQuality > QUALITY_LOW ? 0.7f : 0.4f;      // With nothing else to give up, a blurred image is better than a slow one.
    if (useless <= 0.0f && share > least + 0.02f) {
        triedWork = work;
        triedShare = share;
        SetRenderResolution(fmaxf(share * fmaxf(sqrtf(1.0f / load), 0.8f), least));
        ForgetFrameWork();
    } else if (flying && automaticQuality > QUALITY_LOW) {     // In the menus, a screen that is switched off also looks slow.
        automaticQuality = most = (Quality)((int)automaticQuality - 1);
        profile.settings.balanced = (int)automaticQuality;
        SetRenderQuality(automaticQuality);
        SetRenderResolution(useless > 0.0f ? 1.0f : 0.8f);
        ForgetFrameWork();
        useless = 0.0f;
    }
}

static void GoBack(void) {
    PlaySoundEffect(SOUND_BACK);
    switch (screen) {
        case SCREEN_TITLE: break;       // Leaving the game takes a deliberate choice.
        case SCREEN_LEVELS: OpenScreen(SCREEN_TITLE); break;
        case SCREEN_RECORDS: CloseRecords(); break;
        case SCREEN_CHOICE: case SCREEN_RESULT: OpenScreen(SCREEN_LEVELS); break;
        case SCREEN_HANGAR: if (!StepBackInHangar()) OpenScreen(SCREEN_TITLE); break;
        case SCREEN_SETTINGS: case SCREEN_HELP: SaveProfile(&profile); OpenScreen(settingsReturn); break;
        case SCREEN_PAUSE: AskFor(CHANGE_RESUME); break;
        case SCREEN_NAME: SaveName(); break;
        case SCREEN_FLIGHT: default: break;
    }
}

static void SetCanvas(void) {
    float base = IsPhone() ? 960.0f : Clamp((float)GetScreenWidth(), 960.0f, 1120.0f), zoom = profile.settings.uiScale;
    // The interface needs at least 960 x 540 units.
    float width = fmaxf(base / zoom, 960.0f);
    BeginCanvas(width, width * 0.5625f, 1.0f);
}

// The logo of the studio, `time` seconds after it began to appear.
static void ShowStudio(float time) {
    BeginDrawing();
    SetCanvas();
    // A web page moves the logo itself while it opens, so there the game goes on from its end.
    DrawStudio(profile.settings.reduceMotion || IsWebPage() ? STUDIO_ENTRY : time);
    FlushCanvas();
    TakeSnapshot();             // It fades into the title.
    EndDrawing();
    SwapScreenBuffer();
    WaitTime(0.004);
    AnswerSystem();
#if !defined(PLATFORM_ANDROID)
    PollInputEvents();          // The window can move and close from the start.
#endif
}

// The logo is on the screen while the game prepares its models and shaders, and
// for STUDIO_SECONDS at least. Until `end` it moves, and then it stays still.
static void PlayStudio(double start, float end) {
#if defined(GABRIEL_TOOLS)
    end = 0.0f;                 // Pictures do not wait.
#endif
    while (GetTime() - start < (double)end && !WindowShouldClose()) ShowStudio((float)(GetTime() - start));
    ShowStudio(STUDIO_ENTRY);
}

// --- Balanced --------------------------------------------------------------

static void DrawHiddenScene(bool first, int images) {
    AnswerSystem();
    SetRenderPatience(first);
    for (int i = 0; i < images; i++) {
        BeginDrawing();
        SetCanvas();
        DrawMenuBackdrop(0.0f);
        EndDrawing();
    }
    WaitForGraphics();
    SetRenderPatience(false);
    AnswerSystem();
}

// Seconds that this device needs for the scene of the title, without showing it.
// Other programs and a graphics card that is still waking up only make it look
// slower, so the best of a third of a second is the one that counts. A browser
// takes several milliseconds to answer that an image is ready, so there one
// answer is for eight images.
static float MeasureScene(void) {
    float best = 0.0f;
    int images = 1;
    double first = GetTime();
    for (int i = 0; i < 60 && (i < 2 || GetTime() - first < 0.33); i++) {     // The first one only prepares.
        double start = GetTime();
        DrawHiddenScene(i == 0, images);
        float time = (float)(GetTime() - start) / (float)images;
        images = IsWebPage() && time < 0.04f ? 8 : 1;
        if (i > 0 && (best <= 0.0f || time < best)) best = time;
    }
    return best;
}

// Tries the qualities the first time on each device, and remembers the best one.
static void FindBalance(void) {
    Settings *s = &profile.settings;
    int device = (GetGraphicsId() + GetRenderWidth() * 7919 + GetRenderHeight() * 104729 + s->resolution * 31 + (int)roundf(1.0f / GetWantedPeriod()) * 613 + (IsWebPage() ? 1 : 0)) % 1000000;
    if (s->balanced < 0 || s->balancedFor != device) {
        float seconds[QUALITY_COUNT] = { 0 };
        int quality = 0;
        while (!ChooseQuality(seconds, GetWantedPeriod(), &quality)) {
            SetRenderQuality((Quality)quality);
            seconds[quality] = MeasureScene();
            ShowStudio(STUDIO_ENTRY);
        }
        s->balanced = quality;
        s->balancedFor = device;
        SaveProfile(&profile);
    }
    automaticQuality = (Quality)s->balanced;
    SetRenderQuality(s->quality >= 0 ? (Quality)s->quality : automaticQuality);
}

bool InitApp(void) {
    LoadProfile(&profile);
    selectedLevel = profile.lastLevel;
    selectedAircraft = profile.lastAircraft;
    StartPlatform();
    SetWindowShape(profile.settings.windowed, profile.settings.windowSize);
#if !defined(PLATFORM_ANDROID)
    ClearWindowState(FLAG_WINDOW_HIDDEN);
#endif
    fastestRate = GetFastestRate();
    InitCanvas();
    StartAircraftModels();
    double start = GetTime();
    PlayStudio(start, STUDIO_ENTRY);
    // The logo is drawn again after each step, because Android may change the window for an empty one.
    InitAudio();
    ShowStudio(STUDIO_ENTRY);
    automaticQuality = profile.settings.balanced >= 0 ? (Quality)profile.settings.balanced : QUALITY_LOW;
    Quality quality = profile.settings.quality >= 0 ? (Quality)profile.settings.quality : automaticQuality;
    bool complete = InitRenderer(quality);
    if (!complete) {
        TraceLog(LOG_WARNING, "GABRIEL: some shaders are not available, using low quality");
        automaticQuality = QUALITY_LOW;
        SetRenderQuality(QUALITY_LOW);
    }
    ApplySettings();
    ShowStudio(STUDIO_ENTRY);
    LoadMenuWorld();
    ShowStudio(STUDIO_ENTRY);
    DrawHiddenScene(true, 1);
    ShowStudio(STUDIO_ENTRY);
    if (complete) FindBalance();
    PlayStudio(start, STUDIO_SECONDS);
    blend = blendLength = 0.5f;
    ShowScreen(SCREEN_TITLE);
    return true;
}

// Runs once the frame is complete. The old screen stays as a picture that fades over the new one.
static void ApplyChange(void) {
    if (change == CHANGE_NONE) return;
    Change what = change;
    change = CHANGE_NONE;
    TakeSnapshot();
    blend = blendLength = what == CHANGE_SCREEN || what == CHANGE_RESUME ? 0.18f : 0.32f;
    switch (what) {
        case CHANGE_SCREEN: ShowScreen(nextScreen); break;
        case CHANGE_RESUME:
            CalibrateTilt();
            ResetTouch();
            screen = SCREEN_FLIGHT;
            screenTime = 1.0f;
            break;
        case CHANGE_RETRY: RetryMission(); break;
        case CHANGE_LOAD:
            PlaySoundEffect(SOUND_DEPART);
            StartLoading();
            break;
        case CHANGE_START:
            loadStage = LOAD_NONE;
            BeginFlight();
            break;
        case CHANGE_NONE: default: break;
    }
}

static void UpdateAmbience(void) {
    bool outside = loadStage == LOAD_NONE && (screen == SCREEN_FLIGHT || screen == SCREEN_RESULT || screen == SCREEN_NAME);
    if (!outside) { SetWeatherAudio(0.0f, 0.10f); return; }
    float inside = follow.mode == CAMERA_COCKPIT && screen == SCREEN_FLIGHT ? 0.55f : 1.0f;
    float wind = Vector3Length(world.weather.wind) / 16.0f + world.weather.turbulence * 0.4f + (world.timeOfDay == TIME_SNOWFALL ? 0.25f : 0.0f);
    SetWeatherAudio((world.timeOfDay == TIME_STORM ? 1.0f : 0.0f) * inside, (0.15f + wind) * inside);
}

static void EndScreen(float dt) {
    UpdateAmbience();
    if (blend > 0.0f) {
        float left = blend / blendLength;
        DrawSnapshot(left * left);
        blend -= dt;
    }
    ApplyChange();
    FlushCanvas();
    EndDrawing();
}

void UpdateApp(float dt) {
    dt = ClampF(dt, 0.0f, 0.066f);      // After a hitch the game slows down instead of jumping.
    appTime += dt;
    screenTime += dt;
    UpdateInput(dt);
    leftApp = WasAppSuspended();        // Asked in the menus too, or the next flight would begin paused.
    if (!IsPhone() && IsKeyPressed(KEY_F11)) {
        ChangeWindow();
        ApplySettings();
        SaveProfile(&profile);
    }
    WatchPerformance(dt);
    BeginDrawing();
    SetCanvas();

    if (loadStage != LOAD_NONE) {
        ContinueLoading();
        SetFlightAudio(NULL, false);
        DrawLoading(dt);
        EndScreen(dt);
        return;
    }
    if (screen == SCREEN_FLIGHT) {
        UpdateFlight(dt);
    } else {
        MenuInput input = GetMenuInput(dt);
        SetFlightAudio(NULL, false);
        int first = screen == SCREEN_LEVELS ? selectedLevel % LEVELS_PER_PAGE + 1 + CountLevelPages() : screen == SCREEN_CHOICE ? (int)selectedAircraft + 1 : screen == SCREEN_HANGAR ? GetHangarFocus() : screen == SCREEN_SETTINGS || screen == SCREEN_RECORDS ? 1 : 0;
        BeginWidgets(&input, screen == SCREEN_HANGAR ? 100 + GetHangarList() : (int)screen, first, dt);
        switch (screen) {
            case SCREEN_TITLE: DrawTitle(dt); break;
            case SCREEN_LEVELS: DrawLevels(dt, &input); break;
            case SCREEN_CHOICE: DrawChoice(dt); break;
            case SCREEN_HANGAR: DrawHangar(dt, &input); break;
            case SCREEN_SETTINGS: DrawSettings(dt); break;
            case SCREEN_RECORDS: DrawRecords(dt); break;
            case SCREEN_HELP: DrawHelp(dt); break;
            case SCREEN_PAUSE: DrawPause(dt); break;
            case SCREEN_RESULT: DrawResult(dt); break;
            case SCREEN_NAME: DrawNameEntry(dt, &input); break;
            case SCREEN_FLIGHT: default: break;
        }
        EndWidgets();
        if (input.back && change == CHANGE_NONE) GoBack();
    }
    EndScreen(dt);
}

bool ShouldAppClose(void) { return closing; }

void ShutdownApp(void) {
    CloseHangar();
    FinishWork();
    SaveProfile(&profile);
    ShutdownAudio();
    ShutdownRenderer();
    UnloadChart();
    ShutdownCanvas();
    StopPlatform();
    FreeWorld(&world);
    // Android can start the game again inside the same process.
    closing = worldReady = false;
    change = CHANGE_NONE;
    loadStage = LOAD_NONE;
    blend = 0.0f;
    screen = SCREEN_TITLE;
}

#if defined(GABRIEL_TOOLS)
void OpenAppScreen(const char *name, int level, int aircraft) {
    static const char *const names[] = { "title", "levels", "choice", "hangar", "settings", "records", "help", "flight", "pause", "result", "name" };
    selectedLevel = recordsLevel = strcmp(name, "hangar") == 0 ? 0 : level;
    selectedAircraft = (AircraftId)aircraft;
    watching = strncmp(name, "demo", 4) == 0;       // Also "demo-pause" and "demo-result".
    if (strcmp(name, "demo-choice") == 0) { ShowScreen(SCREEN_CHOICE); return; }
    if (watching) {
        selectedAircraft = GetLevel(level)->recommended;
        demoDevice = (InputDevice)aircraft;
        PlanMission();
        PrepareScene(&world, flight.position);
        worldReady = true;
        BeginFlight();
        if (strcmp(name, "demo-pause") == 0) ShowScreen(SCREEN_PAUSE);
        if (strcmp(name, "demo-result") == 0) { mission.state = MISSION_WON; mission.time = 93.4f; ShowScreen(SCREEN_RESULT); }
        return;
    }
    for (int i = 0; i < COUNT_OF(names); i++) {
        if (strcmp(names[i], name) != 0) continue;
        if (i >= SCREEN_FLIGHT) {
            StartMission(&mission, &world, &flight, level, selectedAircraft, true);
            PrepareScene(&world, flight.position);
            worldReady = true;
            BeginFlight();
        }
        if (i == SCREEN_RESULT || i == SCREEN_NAME) { mission.state = MISSION_WON; mission.time = 93.4f; recordRank = 1; }
        if (i != SCREEN_FLIGHT) ShowScreen((Screen)i);
        if (i == SCREEN_HANGAR) PoseHangar(selectedAircraft, level > 0, level - 2);     // 0 is whole, 1 in pieces, and 2 the first piece.
    }
}
#endif
