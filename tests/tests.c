// Automatic tests. They run without a window:
//   tests units            math, saving, name input, physics, touch controls
//   tests part 1 4         a computer pilot must win a quarter of the missions
//   tests fly the-orbit    the same for one mission, and it shows the times
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aircraft_models.h"
#include "audio.h"
#include "cameras.h"
#include "canvas.h"
#include "chart.h"
#include "demo.h"
#include "input.h"
#include "kit.h"
#include "options.h"
#include "pace.h"
#include "physics.h"
#include "platform.h"
#include "profile.h"
#include "render.h"
#include "terrain.h"
#include "touch.h"
#include "worker.h"

static int failures;

#define CHECK(condition) do { if (!(condition)) { printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); failures++; } } while (0)

// --- Saving ----------------------------------------------------------------

static Record MakeRecord(const char *name, AircraftId aircraft, float time) {
    Record record = { .aircraft = aircraft, .time = time, .date = 20261227 };
    snprintf(record.name, sizeof(record.name), "%s", name);
    return record;
}

static void TestProfile(void) {
    static Profile saved, loaded;
    static char text[PROFILE_CAPACITY];
    ResetProfile(&saved);
    saved.settings.musicVolume = 0.35f;
    saved.settings.realistic = true;
    CHECK(!saved.settings.windowed && saved.settings.frameRate == 0 && saved.settings.resolution == 0 && saved.settings.quality == -1 && saved.settings.balanced == -1);
    saved.settings.quality = 2;
    saved.settings.windowed = true;
    saved.settings.frameRate = MAX_FRAME_RATE;
    saved.settings.resolution = 1440;
    saved.settings.windowSize = 720;
    CHECK(saved.settings.flagOf1936);
    saved.settings.flagOf1936 = false;
    saved.settings.balanced = QUALITY_ULTRA;
    saved.settings.balancedFor = 123456;
    saved.lastLevel = 17;
    saved.lastAircraft = AIRCRAFT_SPITFIRE;
    saved.logbook[4] = (Logbook){ 9, 3 };
    for (int i = 0; i < 14; i++) AddRecord(&saved, 4, MODEL_ASSISTED, MakeRecord(TextFormat("Pilot %d", i), AIRCRAFT_F16, 100.0f - (float)i));
    AddRecord(&saved, 4, MODEL_REALISTIC, MakeRecord("Ana Maria", AIRCRAFT_EXTRA, 91.5f));
    const Record *table = saved.records[4][MODEL_ASSISTED];
    CHECK(fabsf(GetBestTime(&saved, 4, MODEL_ASSISTED) - 87.0f) < 0.01f && fabsf(GetBestTime(&saved, 4, MODEL_REALISTIC) - 91.5f) < 0.01f);
    // The best time of an aircraft stays, even when ten faster ones fill the table.
    CHECK(AddRecord(&saved, 4, MODEL_ASSISTED, MakeRecord("Slow", AIRCRAFT_CESSNA, 300.0f)) == -1);
    KeepAircraftTime(&saved, 4, MODEL_ASSISTED, AIRCRAFT_CESSNA, 310.0f);
    KeepAircraftTime(&saved, 4, MODEL_ASSISTED, AIRCRAFT_COUNT, 1.0f);
    KeepAircraftTime(&saved, 4, MODEL_ASSISTED, AIRCRAFT_MI26, NAN);
    CHECK(fabsf(GetAircraftTime(&saved, 4, MODEL_ASSISTED, AIRCRAFT_CESSNA) - 300.0f) < 0.01f && fabsf(GetAircraftTime(&saved, 4, MODEL_ASSISTED, AIRCRAFT_F16) - 87.0f) < 0.01f);
    CHECK(GetAircraftTime(&saved, 4, MODEL_REALISTIC, AIRCRAFT_CESSNA) <= 0.0f && GetAircraftTime(&saved, 4, MODEL_ASSISTED, AIRCRAFT_MI26) <= 0.0f && GetAircraftTime(&saved, -1, MODEL_ASSISTED, AIRCRAFT_F16) <= 0.0f);
    CHECK(fabsf(GetBestOfBoth(&saved, 4) - 87.0f) < 0.01f && GetBestOfBoth(&saved, 5) <= 0.0f && CountMissionsWon(&saved) == 1);
    for (int i = 1; i < RECORDS_PER_LEVEL; i++) CHECK(table[i].time >= table[i - 1].time);
    CHECK(GetRecordRank(&saved, 4, MODEL_ASSISTED, 500.0f) == -1 && GetRecordRank(&saved, 4, MODEL_ASSISTED, 1.0f) == 0 && GetRecordRank(&saved, 4, MODEL_REALISTIC, 500.0f) == 1);
    CHECK(GetRecordRank(&saved, -1, MODEL_ASSISTED, 1.0f) == -1 && GetRecordRank(&saved, GetLevelCount(), MODEL_ASSISTED, 1.0f) == -1);
    CHECK(GetRecordRank(&saved, 0, MODEL_ASSISTED, -1.0f) == -1 && GetRecordRank(&saved, 0, MODEL_ASSISTED, NAN) == -1);

    ResetProfile(&loaded);
    CHECK(WriteSettings(&saved, text, sizeof(text)) > 0 && IsProfileIntact(text) && strstr(text, "time ") == NULL);
    ParseProfile(&loaded, text);
    int length = WriteScores(&saved, 4, text, sizeof(text));
    CHECK(length > 0 && IsProfileIntact(text));
    ParseProfile(&loaded, text);
    CHECK(loaded.settings.realistic && loaded.settings.quality == 2 && fabsf(loaded.settings.musicVolume - 0.35f) < 0.001f);
    CHECK(loaded.settings.windowed && loaded.settings.frameRate == MAX_FRAME_RATE && loaded.settings.resolution == 1440 && loaded.settings.windowSize == 720);
    CHECK(loaded.settings.balanced == QUALITY_ULTRA && loaded.settings.balancedFor == 123456);
    CHECK(loaded.lastLevel == 17 && loaded.lastAircraft == AIRCRAFT_SPITFIRE && loaded.logbook[4].flights == 9 && loaded.logbook[4].wins == 3);
    for (int i = 0; i < RECORDS_PER_LEVEL; i++) {
        const Record *row = &loaded.records[4][MODEL_ASSISTED][i];
        CHECK(strcmp(row->name, table[i].name) == 0 && row->aircraft == AIRCRAFT_F16 && row->date == 20261227 && fabsf(row->time - table[i].time) < 0.01f);
    }
    CHECK(strcmp(loaded.records[4][MODEL_REALISTIC][0].name, "Ana Maria") == 0);
    CHECK(fabsf(GetAircraftTime(&loaded, 4, MODEL_ASSISTED, AIRCRAFT_CESSNA) - 300.0f) < 0.01f && fabsf(GetAircraftTime(&loaded, 4, MODEL_REALISTIC, AIRCRAFT_EXTRA) - 91.5f) < 0.01f);

    // A cut file and a changed digit are both noticed.
    static char broken[sizeof(text)];
    memcpy(broken, text, sizeof(text));
    broken[length / 2] = '\0';
    CHECK(!IsProfileIntact(broken) && !IsProfileIntact(""));
    memcpy(broken, text, sizeof(text));
    char *digit = strstr(broken, "87.000");
    CHECK(digit != NULL);
    if (digit != NULL) digit[0] = '1';
    CHECK(!IsProfileIntact(broken));

    // Damaged lines must never break the game.
    ResetProfile(&loaded);
    ParseProfile(&loaded, "time nowhere assisted f16 12.0 20260101 X\ntime the-orbit assisted nothing 5 0 X\ntime the-orbit assisted f16 -5 0 X\ntime the-orbit assisted f16 nan 0 X\ntime the-orbit other f16 5 0 X\ntime the-orbit assisted f16 5\n"
                          "best the-orbit assisted f16 -5\nbest the-orbit assisted f16 nan\nbest the-orbit assisted nothing 5\nbest nowhere assisted f16 5\nbest the-orbit assisted\nmusicVolume 900\nquality -77\nuiScale nan\ngarbage\n\n\nlast nowhere nothing\nflown the-orbit 2 5\npilot \x01\x02\ntime flight-training assisted f16 33.5 7 ");
    CHECK(fabsf(loaded.settings.musicVolume - 1.0f) < 0.001f && loaded.settings.quality == -1 && fabsf(loaded.settings.uiScale - 1.0f) < 0.001f);
    CHECK(fabsf(GetAircraftTime(&loaded, 0, MODEL_ASSISTED, AIRCRAFT_F16) - 33.5f) < 0.01f && GetAircraftTime(&loaded, 1, MODEL_ASSISTED, AIRCRAFT_F16) <= 0.0f);     // Saves of 2.0 have only the table.
    CHECK(loaded.lastLevel == 0 && GetBestOfBoth(&loaded, 1) <= 0.0f && loaded.logbook[1].flights == 0);
    CHECK(strcmp(loaded.records[0][MODEL_ASSISTED][0].name, "Pilot") == 0 && loaded.records[0][MODEL_ASSISTED][0].date == 0);

    // Full tables still fit.
    for (int level = 0; level < GetLevelCount(); level++) {
        saved.logbook[level] = (Logbook){ 999999, 999999 };
        for (int m = 0; m < FLIGHT_MODEL_COUNT; m++) for (int i = 0; i < RECORDS_PER_LEVEL; i++) AddRecord(&saved, level, (FlightModel)m, MakeRecord("WWWWWWWWWWWW", AIRCRAFT_SR71, 3599.99f - (float)i));
        for (int m = 0; m < FLIGHT_MODEL_COUNT; m++) for (int a = 0; a < AIRCRAFT_COUNT; a++) KeepAircraftTime(&saved, level, (FlightModel)m, (AircraftId)a, 3599.99f);
    }
    for (int level = 0; level < GetLevelCount(); level++) CHECK(WriteScores(&saved, level, text, 4096) > 0 && IsProfileIntact(text));
    CHECK(WriteScores(&saved, 0, text, 500) == -1 && WriteSettings(&saved, text, 100) == -1);
}

static void WriteTestFile(const char *path, const char *text) {
    FILE *file = fopen(path, "wb");
    CHECK(file != NULL);
    if (file == NULL) return;
    fputs(text, file);
    fclose(file);
}

// Closing the game by force, at any moment, must not lose the times. The tests
// save in build/, never in the folder of the player.
static void TestSaveFiles(void) {
    static Profile profile, loaded;
    char folder[512], settings[600], first[600], second[600], previous[640];
    snprintf(folder, sizeof(folder), "%s", GetSaveFolder());
    snprintf(settings, sizeof(settings), "%s/gabriel.save", folder);
    snprintf(first, sizeof(first), "%s/scores/%s.save", folder, GetLevel(0)->key);
    snprintf(second, sizeof(second), "%s/scores/%s.save", folder, GetLevel(1)->key);
    snprintf(previous, sizeof(previous), "%s.old", first);
    const char *const files[3] = { settings, first, second };
    for (int i = 0; i < COUNT_OF(files); i++) {       // Start like a new player.
        remove(files[i]);
        remove(TextFormat("%s.old", files[i]));
        remove(TextFormat("%s.new", files[i]));
    }

    ResetProfile(&profile);
    AddRecord(&profile, 0, MODEL_ASSISTED, MakeRecord("First", AIRCRAFT_CESSNA, 90.0f));
    CHECK(SaveScores(&profile, 0) && !FileExists(second) && !FileExists(settings));
    AddRecord(&profile, 0, MODEL_ASSISTED, MakeRecord("Second", AIRCRAFT_CESSNA, 80.0f));
    KeepAircraftTime(&profile, 0, MODEL_ASSISTED, AIRCRAFT_F16, 95.0f);       // Without a name yet.
    CHECK(SaveScores(&profile, 0) && !SaveScores(&profile, -1) && !SaveScores(&profile, GetLevelCount()));
    LoadProfile(&loaded);
    CHECK(strcmp(loaded.records[0][MODEL_ASSISTED][0].name, "Second") == 0);
    CHECK(fabsf(GetAircraftTime(&loaded, 0, MODEL_ASSISTED, AIRCRAFT_F16) - 95.0f) < 0.01f && fabsf(GetAircraftTime(&loaded, 0, MODEL_ASSISTED, AIRCRAFT_CESSNA) - 80.0f) < 0.01f);
    WriteTestFile(first, "GABRIEL 2\ntime fli");        // Damaged: the previous save takes over.
    LoadProfile(&loaded);
    CHECK(strcmp(loaded.records[0][MODEL_ASSISTED][0].name, "First") == 0);
    remove(first);                                      // Missing: the same.
    LoadProfile(&loaded);
    CHECK(strcmp(loaded.records[0][MODEL_ASSISTED][0].name, "First") == 0);
    remove(previous);
    LoadProfile(&loaded);                               // Nothing left: a new player.
    CHECK(loaded.records[0][MODEL_ASSISTED][0].time <= 0.0f && fabsf(loaded.settings.uiScale - 1.0f) < 0.001f);

    // Earlier versions kept the times next to the settings. They move to their own files.
    WriteTestFile(settings, TextFormat("GABRIEL 2\nmusicVolume 0.25\nflown %s 7 2\ntime %s assisted f16 55.5 20260101 Before\n", GetLevel(1)->key, GetLevel(1)->key));
    LoadProfile(&loaded);
    CHECK(loaded.logbook[1].flights == 7 && strcmp(loaded.records[1][MODEL_ASSISTED][0].name, "Before") == 0);
    CHECK(SaveProfile(&loaded) && FileExists(second) && !FileExists(first));
    CHECK(SaveProfile(&loaded));                        // Twice, so that the .old file has no times either.
    LoadProfile(&loaded);
    CHECK(loaded.logbook[1].wins == 2 && loaded.records[1][MODEL_ASSISTED][0].aircraft == AIRCRAFT_F16 && loaded.records[1][MODEL_ASSISTED][1].time <= 0.0f);
    CHECK(fabsf(loaded.settings.musicVolume - 0.25f) < 0.001f);

    // Broken settings leave the times alone, and a file only counts for its own mission.
    WriteTestFile(settings, "nothing");
    WriteTestFile(first, TextFormat("GABRIEL 2\ntime %s assisted f16 1.0 20260101 Cheat\n", GetLevel(1)->key));
    LoadProfile(&loaded);
    CHECK(strcmp(loaded.records[1][MODEL_ASSISTED][0].name, "Before") == 0 && loaded.records[0][MODEL_ASSISTED][0].time <= 0.0f);
}

// The title always shows 30 missions, up to the last one played.
static void TestProgress(void) {
    CHECK(GetFirstShown(0, 75) == 0 && GetFirstShown(28, 75) == 0 && GetFirstShown(29, 75) == 0);
    CHECK(GetFirstShown(30, 75) == 1 && GetFirstShown(49, 75) == 20 && GetFirstShown(74, 75) == 45 && GetFirstShown(5, 12) == 0);
}

// A ring only counts for the one who flies through it. To pass beside it and
// then turn behind it is not enough.
static void TestRings(void) {
    static World world;
    Flight flight;
    Mission mission;
    int level = FindLevel("flight-training");
    CHECK(level >= 0 && StartMission(&mission, &world, &flight, level, AIRCRAFT_CESSNA, true));
    CHECK(GetLevel(level)->tasks[0].type == TASK_RING);
    Vector3 ring = mission.targets[0], normal = GetRingNormal(&GetLevel(level)->tasks[0]), side = { -normal.z, 0.0f, normal.x };
    float radius = GetLevel(level)->tasks[0].radius;
    const float along[3] = { -1.0f, 1.0f, 1.2f };       // Before it and to one side, past it on the same side, and right behind it.
    const float aside[3] = { 3.0f, 3.0f, 0.0f };
    mission.state = MISSION_RUNNING;
    for (int i = 0; i < 3; i++) {
        flight.position = Vector3Add(ring, Vector3Add(Vector3Scale(normal, along[i] * radius), Vector3Scale(side, aside[i] * radius)));
        flight.velocity = Vector3Scale(normal, 40.0f);
        StepMission(&mission, &world, &flight, (PilotInput){ .throttleSet = -1.0f });
        CHECK(mission.current == 0);
    }
    flight.position = Vector3Subtract(ring, Vector3Scale(normal, 5.0f));       // Back through the middle.
    StepMission(&mission, &world, &flight, (PilotInput){ .throttleSet = -1.0f });
    CHECK(mission.current == 1 && mission.penalty <= 0.0f);
    FreeWorld(&world);
}

static void TestNames(void) {
    char name[64] = "   Maria  \t\x7f  ";
    CleanName(name);
    CHECK(strcmp(name, "Maria") == 0);
    snprintf(name, sizeof(name), "A very very long name");
    CleanName(name);
    CHECK(strlen(name) <= NAME_LENGTH);
}

// Holding delete must act like holding a letter: once, a pause, then faster and faster.
static void TestKeyRepeat(void) {
    const float rates[3] = { 1.0f / 30.0f, 1.0f / 60.0f, 1.0f / 144.0f };
    int totals[3];
    for (int r = 0; r < 3; r++) {
        KeyRepeat repeat = { 0 };
        float dt = rates[r];
        int early = 0, second = 0, third = 0;
        for (float t = 0.0f; t < 2.4f; t += dt) {
            int count = StepKeyRepeat(&repeat, true, dt);
            if (t < 0.37f) early += count;
            else if (t < 1.4f) second += count;
            else third += count;
        }
        CHECK(early == 1);
        CHECK(second >= 8 && third > second);
        totals[r] = early + second + third;
        CHECK(StepKeyRepeat(&repeat, false, dt) == 0);
        CHECK(StepKeyRepeat(&repeat, true, dt) == 1);       // A new press acts at once.
    }
    CHECK(abs(totals[0] - totals[2]) <= 3);
}

// --- Data ------------------------------------------------------------------

static bool IsInsideMap(const LevelDef *level, float x, float z) {
    const float limit = TERRAIN_HALF_SIZE * 1.5f;       // The sea goes on past the terrain.
    return fabsf(x + GetLevelPathOffset(level, z)) < limit && fabsf(z) < limit;
}

// Title Case, as AI.md explains: short articles, conjunctions and prepositions
// stay small, except at the start and at the end of a sentence. A unit after a
// number keeps its own letters, such as 900 km/h.
static bool IsTitleCase(const char *text) {
    static const char *const small[] = { "a", "an", "the", "and", "but", "or", "nor", "as", "at", "by", "for", "in", "of", "on", "to" };
    bool starts = true, unit = false;
    while (*text != '\0') {
        size_t length = strcspn(text, " "), letters = strcspn(text, " .,:?!");
        const char *next = text + length;
        while (*next == ' ') next++;
        bool ends = *next == '\0' || strchr(".:?!", text[length - 1]) != NULL, isSmall = false;
        for (int i = 0; i < COUNT_OF(small); i++) {
            if (strlen(small[i]) != letters) continue;
            bool same = true;
            for (size_t k = 0; k < letters; k++) same = same && (text[k] | 32) == small[i][k];
            isSmall = isSmall || same;
        }
        bool lower = *text >= 'a' && *text <= 'z', upper = *text >= 'A' && *text <= 'Z';
        if (isSmall && !starts && !ends ? upper : lower && !unit) return false;
        starts = ends;
        unit = !ends && text[length - 1] >= '0' && text[length - 1] <= '9';
        text = next;
    }
    return true;
}

// The descriptions of the aircraft and of their pieces are normal prose. Each
// sentence starts with a capital letter or a number, and only names have more.
static bool IsProse(const char *text) {
    bool starts = true;
    for (const char *c = text; *c != '\0'; c++) {
        if (starts && *c >= 'a' && *c <= 'z') return false;
        if (*c != ' ') starts = false;
        if (strchr(".?!", *c) != NULL && c[1] == ' ') starts = true;
    }
    return !IsTitleCase(text) && strlen(text) > 0 && strchr(".?!", text[strlen(text) - 1]) != NULL;
}

static void TestTexts(void) {
    CHECK(IsTitleCase("Line Up With the Runway, Slow Down and Stop on It.") && IsTitleCase("Land and Stop") && IsTitleCase("Quick: The F-16"));
    CHECK(!IsTitleCase("Land and stop") && !IsTitleCase("Out Of Time") && !IsTitleCase("Up. the End") && !IsTitleCase("Stop on it."));
    CHECK(IsProse("It turns. Then it lands.") && !IsProse("It Turns. Then It Lands.") && !IsProse("It turns. then it lands.") && !IsProse("It turns"));
    CHECK(IsTitleCase("At 900 km/h or 20 mm Wide") && !IsTitleCase("At 900 km/h or so Wide"));
    for (int i = 0; i < GetLevelCount(); i++) {
        CHECK(IsTitleCase(GetLevel(i)->name) && IsTitleCase(GetLevel(i)->briefing) && IsTitleCase(GetLevelKindName(GetLevel(i)->kind)));
        Mission mission = { .level = GetLevel(i), .taskCount = GetTaskCount(GetLevel(i)) };
        for (; mission.current <= mission.taskCount; mission.current++) CHECK(IsTitleCase(GetTaskText(&mission)));
    }
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        const AircraftSpec *spec = GetAircraft((AircraftId)i);
        CHECK(IsTitleCase(spec->name) && IsTitleCase(spec->role) && IsProse(spec->summary));
    }
    for (int i = 0; i < MAP_COUNT; i++) CHECK(IsTitleCase(GetMapName((MapId)i)));
    for (int i = 0; i < FOLLOW_MODE_COUNT; i++) CHECK(IsTitleCase(GetCameraName((FollowMode)i)));
    for (int i = CRASH_NONE + 1; i <= CRASH_SLIDING; i++) CHECK(IsTitleCase(GetCrashText((CrashReason)i)));
}

static void TestCatalogs(void) {
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        const AircraftSpec *spec = GetAircraft((AircraftId)i);
        CHECK(FindAircraft(spec->key) == (AircraftId)i);
        CHECK(spec->mass > 0.0f && spec->maxSpeed > spec->cruiseSpeed && strchr(spec->key, ' ') == NULL);
    }
    CHECK(FindAircraft("unknown") == AIRCRAFT_COUNT && FindLevel("unknown") == -1);
    // The lists follow the order of the enum: family by family, and from the lightest to the heaviest.
    // Only the Cessna goes before a lighter one, because everybody starts with it.
    for (int i = 1; i < AIRCRAFT_COUNT; i++) {
        const AircraftSpec *last = GetAircraft((AircraftId)(i - 1)), *next = GetAircraft((AircraftId)i);
        CHECK(next->family == last->family || next->family == last->family + 1);
        CHECK(next->family != last->family || next->mass > last->mass || i - 1 == AIRCRAFT_CESSNA);
    }
    for (int i = 0; i < FAMILY_COUNT; i++) CHECK(strlen(GetFamilyName((AircraftFamily)i)) > 0);
    for (int i = 0; i < GetLevelCount(); i++) {
        const LevelDef *level = GetLevel(i);
        int before = failures;
        CHECK(GetTaskCount(level) > 0 && level->name != NULL && level->briefing != NULL);
        CHECK(level->difficulty >= 1 && level->difficulty <= 5 && level->medals[0] > 0.0f);
        CHECK(level->timeLimit <= 0.0f || level->timeLimit > level->medals[2]);
        CHECK(IsInsideMap(level, level->startX, level->startZ));
        for (int k = 0; k < GetTaskCount(level); k++) {
            const Task *task = &level->tasks[k];
            CHECK(IsInsideMap(level, task->x, task->z));
            CHECK(task->type == TASK_LAND || (task->radius > 0.0f && task->height > 0.0f));
        }
        CHECK((level->allowed & ALLOW(level->recommended)) != 0U);
        CHECK(level->medals[0] < level->medals[1] && level->medals[1] < level->medals[2]);
        CHECK(level->key != NULL && strlen(level->key) < 32 && FindLevel(level->key) == i);
        CHECK(level->key[0] != '\0' && strspn(level->key, "abcdefghijklmnopqrstuvwxyz0123456789-") == strlen(level->key));     // It names a file.
        for (int k = 0; k < i; k++) CHECK(strcmp(GetLevel(k)->name, level->name) != 0 && strcmp(GetLevel(k)->key, level->key) != 0);
        if (failures > before) printf("  in the mission \"%s\"\n", level->key != NULL ? level->key : "without a key");
    }
}

// --- Physics ---------------------------------------------------------------

static void TestFlight(void) {
    static World world;
    CHECK(InitWorld(&world, MAP_VALLEY, TIME_NOON, (Weather){ 0 }, NULL, 0));
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        for (int assisted = 0; assisted < 2; assisted++) {
            Flight flight;
            const AircraftSpec *spec = GetAircraft((AircraftId)i);
            StartFlight(&flight, &world, (AircraftId)i, (Vector3){ 0.0f, 900.0f, 0.0f }, 0.0f, spec->cruiseSpeed, false, assisted == 1);
            // Random stick movements must never produce impossible numbers.
            Rng rng = { (uint32_t)(i * 7 + assisted) };
            PilotInput input = { .throttleSet = -1.0f };
            for (int s = 0; s < 120 * 40 && flight.crash == CRASH_NONE; s++) {
                if (s % 60 == 0) input = (PilotInput){ .pitch = RngRange(&rng, -1, 1), .roll = RngRange(&rng, -1, 1), .yaw = RngRange(&rng, -1, 1), .throttleChange = RngRange(&rng, -1, 1), .throttleSet = -1.0f };
                StepFlight(&flight, &world, input, FLIGHT_STEP);
                bool sane = isfinite(flight.position.x + flight.position.y + flight.position.z) && Vector3Length(flight.velocity) < 1500.0f && fabsf(QuaternionLength(flight.attitude) - 1.0f) < 0.01f;
                if (!sane) { CHECK(sane); break; }
            }
        }
        // Hands off, an assisted aircraft holds its attitude.
        Flight calm;
        const AircraftSpec *spec = GetAircraft((AircraftId)i);
        StartFlight(&calm, &world, (AircraftId)i, (Vector3){ 0.0f, 900.0f, 0.0f }, 0.0f, spec->cruiseSpeed, false, true);
        for (int s = 0; s < 120 * 20; s++) StepFlight(&calm, &world, (PilotInput){ .throttleSet = -1.0f }, FLIGHT_STEP);
        CHECK(calm.crash == CRASH_NONE && fabsf(calm.bank) < 0.1f && fabsf(calm.position.y - 900.0f) < 160.0f);
    }
    FreeWorld(&world);
}

static bool IsNear(float value, float expected, float share) { return fabsf(value - expected) <= fabsf(expected) * share; }

// The formulas, against tables and against what they must give in the simple cases.
static void TestPhysics(void) {
    static const struct { float altitude, temperature, pressure, density; } standard[] = {      // ISO 2533.
        { 0.0f, 288.15f, 101325.0f, 1.2250f }, { 5000.0f, 255.65f, 54020.0f, 0.7361f }, { 11000.0f, 216.65f, 22632.0f, 0.3639f }, { 20000.0f, 216.65f, 5475.0f, 0.08803f }, { 32000.0f, 228.65f, 868.0f, 0.01322f },
    };
    for (int i = 0; i < COUNT_OF(standard); i++) {
        Air air = GetAir(standard[i].altitude);
        CHECK(IsNear(air.temperature, standard[i].temperature, 0.002f) && IsNear(air.pressure, standard[i].pressure, 0.004f) && IsNear(air.density, standard[i].density, 0.004f));
        CHECK(IsNear(air.soundSpeed, sqrtf(1.4f * 287.05f * air.temperature), 0.001f));
    }
    // At rest, the momentum theory: v = sqrt(T / 2 rho A). With speed, each value has to solve the equation of Glauert.
    float weight = 35000.0f, area = PI * 5.5f * 5.5f, hover = sqrtf(weight / (2.0f * SEA_LEVEL_DENSITY * area));
    CHECK(IsNear(GetRotorInflow(weight, SEA_LEVEL_DENSITY, area, 0.0f, 0.0f), hover, 0.001f));
    float down = GetRotorInflow(weight, SEA_LEVEL_DENSITY, area, 3.0f, 40.0f);
    CHECK(IsNear(down * hypotf(40.0f, 3.0f + down), hover * hover, 0.01f));
    CHECK(IsNear(GetRotorCushion(5.0f, 5.0f), 16.0f / 15.0f, 0.001f) && GetRotorCushion(50.0f, 5.0f) < 1.001f);
    CHECK(IsNear(GetGroundEffect(1.0f, 10.0f), 0.719f, 0.001f) && GetGroundEffect(30.0f, 10.0f) > 0.99f);
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        const AircraftSpec *spec = GetAircraft((AircraftId)i);
        int before = failures;
        if (spec->engine == ENGINE_PISTON) {
            // The propeller never gives more power than it gets, and it pulls less as it goes faster.
            float last = GetPropellerThrust(spec, spec->power, SEA_LEVEL_DENSITY, 0.0f);
            CHECK(IsNear(last, spec->thrustStatic, 0.01f));
            for (float speed = 10.0f; speed < 200.0f; speed += 10.0f) {
                float thrust = GetPropellerThrust(spec, spec->power, SEA_LEVEL_DENSITY, speed);
                CHECK(thrust < last && thrust * speed < spec->power);
                last = thrust;
            }
            CHECK(GetPistonPower(spec, 9000.0f) < GetPistonPower(spec, 0.0f));
        } else if (spec->engine == ENGINE_JET) {
            CHECK(IsNear(GetJetThrust(spec, GetAir(0.0f), 0.0f), spec->thrustStatic, 0.03f));
            CHECK(GetJetThrust(spec, GetAir(11000.0f), 0.8f) < 0.6f * spec->thrustStatic);
        }
        if (spec->wingArea > 0.0f && spec->engine != ENGINE_AIRSHIP) {
            CHECK(GetWaveDrag(spec, spec->machCrit * 0.8f) < 0.001f && GetWaveDrag(spec, 1.1f) > 0.001f);
            Vector3 inertia = GetInertia(spec);        // No solid body can have one that is larger than the other two together.
            CHECK(inertia.x > 0.0f && inertia.z > 0.0f && inertia.y > fmaxf(inertia.x, inertia.z) && inertia.y < inertia.x + inertia.z);
        }
        if (failures > before) printf("  in the physics of %s\n", spec->name);
    }
}

// Level flight at full power. Returns how much the speed changes in the last two seconds.
static float GetSpeedGain(const World *world, AircraftId id, float altitude, float speed) {
    Flight flight;
    float before = 0.0f;
    StartFlight(&flight, world, id, (Vector3){ 0.0f, altitude, 0.0f }, 0.0f, speed, false, true);
    flight.throttle = flight.power = 1.0f;
    flight.velocity = (Vector3){ 0.0f, 0.0f, -speed };
    for (int s = 0; s < 120 * 6; s++) {
        float path = ((altitude - flight.position.y) * 0.02f - flight.velocity.y * 0.06f) * 30.0f / fmaxf(flight.airspeed, 1.0f);
        StepFlight(&flight, world, (PilotInput){ .throttleSet = 1.0f, .pitch = ClampF(path, -1.0f, 1.0f) }, FLIGHT_STEP);
        if (s == 120 * 4) before = flight.airspeed;
    }
    return flight.airspeed - before;
}

// Each aircraft against the numbers that the game shows and what is published about the real one.
static void TestPerformance(void) {
    static World world;
    // The height where each one reaches the top speed that the game shows for it.
    static const float heights[AIRCRAFT_COUNT] = {
        [AIRCRAFT_CESSNA] = 300.0f, [AIRCRAFT_EXTRA] = 300.0f, [AIRCRAFT_FOKKER] = 300.0f, [AIRCRAFT_SPITFIRE] = 7500.0f, [AIRCRAFT_F16] = 12000.0f, [AIRCRAFT_TYPHOON] = 12000.0f,
        [AIRCRAFT_TOMCAT] = 12000.0f, [AIRCRAFT_BERKUT] = 11000.0f, [AIRCRAFT_SR71] = 24500.0f, [AIRCRAFT_B2] = 5000.0f, [AIRCRAFT_FALCON] = 6000.0f, [AIRCRAFT_A320] = 9000.0f,
        [AIRCRAFT_CONCORDE] = 17000.0f, [AIRCRAFT_TU144] = 17000.0f, [AIRCRAFT_BELUGA] = 7000.0f, [AIRCRAFT_JUMBO] = 10000.0f, [AIRCRAFT_MRIYA] = 9000.0f,
        [AIRCRAFT_H145] = 400.0f, [AIRCRAFT_APACHE] = 400.0f, [AIRCRAFT_MI26] = 400.0f, [AIRCRAFT_HINDENBURG] = 400.0f,
    };
    CHECK(InitWorld(&world, MAP_ISLANDS, TIME_NOON, (Weather){ 0 }, NULL, 0));
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        int before = failures;
        float top = GetTopSpeed(GetAircraft((AircraftId)i));
        CHECK(GetSpeedGain(&world, (AircraftId)i, heights[i], top * 0.93f) > 0.0f);
        CHECK(GetSpeedGain(&world, (AircraftId)i, heights[i], top * 1.07f) < 0.0f);
        if (failures > before) printf("  in the top speed of %s\n", GetAircraft((AircraftId)i)->name);
    }
    Flight flight;
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        const AircraftSpec *spec = GetAircraft((AircraftId)i);
        int before = failures;
        if (IsHelicopter((AircraftId)i)) {
            // Without the engine, the air that comes up keeps the rotor turning, and it goes down as fast as a real one.
            StartFlight(&flight, &world, (AircraftId)i, (Vector3){ 0.0f, 2000.0f, 0.0f }, 0.0f, 32.0f, false, true);
            flight.engineFailed = true;
            float lowest = 2.0f, start = 0.0f;
            for (int s = 0; s < 120 * 60; s++) {
                StepFlight(&flight, &world, (PilotInput){ .throttleSet = 32.0f / spec->maxSpeed }, FLIGHT_STEP);
                if (s == 120 * 30) start = flight.position.y;
                if (s >= 120 * 30) lowest = fminf(lowest, flight.rotorSpeed);
            }
            float sink = (start - flight.position.y) / 30.0f;
            CHECK(flight.crash == CRASH_NONE && lowest > 0.80f && sink > 6.0f && sink < 18.0f);
        } else if (spec->engine != ENGINE_AIRSHIP) {
            // Without the engine nothing adds energy, whatever the stick does in calm air.
            Rng rng = { (uint32_t)(i + 5) };
            PilotInput input = { .throttleSet = 0.0f };
            StartFlight(&flight, &world, (AircraftId)i, (Vector3){ 0.0f, 3000.0f, 0.0f }, 0.0f, spec->cruiseSpeed, false, false);
            flight.engineFailed = true;
            flight.throttle = flight.power = 0.0f;
            float energy = 1.0e9f, rise = 0.0f;
            for (int s = 0; s < 120 * 20 && flight.position.y > 500.0f; s++) {
                if (s % 60 == 0) input = (PilotInput){ .pitch = RngRange(&rng, -0.5f, 1), .roll = RngRange(&rng, -1, 1), .yaw = RngRange(&rng, -1, 1), .throttleSet = 0.0f };
                StepFlight(&flight, &world, input, FLIGHT_STEP);
                float now = GRAVITY * flight.position.y + 0.5f * Vector3LengthSqr(flight.velocity);
                rise = fmaxf(rise, now - energy);
                energy = now;
            }
            CHECK(rise < 0.002f * spec->cruiseSpeed * spec->cruiseSpeed * 0.5f);
            // A steady turn: the rate comes from the bank and the speed.
            StartFlight(&flight, &world, (AircraftId)i, (Vector3){ 0.0f, 2000.0f, 0.0f }, 0.0f, spec->cruiseSpeed, false, true);
            for (int s = 0; s < 120 * 12; s++) StepFlight(&flight, &world, (PilotInput){ .roll = 0.6f, .throttleSet = 0.7f }, FLIGHT_STEP);
            float course = atan2f(flight.velocity.x, -flight.velocity.z), bank = flight.bank, speed = flight.airspeed;
            for (int s = 0; s < 120; s++) StepFlight(&flight, &world, (PilotInput){ .roll = 0.6f, .throttleSet = 0.7f }, FLIGHT_STEP);
            CHECK(IsNear(WrapAngle(atan2f(flight.velocity.x, -flight.velocity.z) - course), GRAVITY * tanf(bank) / speed, 0.12f));
        }
        if (failures > before) printf("  in the flight of %s\n", spec->name);
    }
    // The ships of this family needed some four or five times their length to turn (NACA, report 333).
    StartFlight(&flight, &world, AIRCRAFT_HINDENBURG, (Vector3){ 0.0f, 400.0f, 0.0f }, 0.0f, 30.0f, false, true);
    for (int s = 0; s < 120 * 90; s++) StepFlight(&flight, &world, (PilotInput){ .roll = 1.0f, .throttleSet = 0.9f }, FLIGHT_STEP);
    float course = atan2f(flight.velocity.x, -flight.velocity.z);
    for (int s = 0; s < 120 * 10; s++) StepFlight(&flight, &world, (PilotInput){ .roll = 1.0f, .throttleSet = 0.9f }, FLIGHT_STEP);
    float radius = GetGroundSpeed(&flight) * 10.0f / fabsf(WrapAngle(atan2f(flight.velocity.x, -flight.velocity.z) - course));
    CHECK(radius > 3.5f * flight.spec->length && radius < 5.5f * flight.spec->length);
    FreeWorld(&world);
}

// Fewer things float than fly. An airship without speed or hands stays where it is.
static void TestAirship(void) {
    static World world;
    CHECK(InitWorld(&world, MAP_ISLANDS, TIME_NOON, (Weather){ 0 }, NULL, 0));
    Flight flight;
    StartFlight(&flight, &world, AIRCRAFT_HINDENBURG, (Vector3){ 0.0f, 400.0f, 3000.0f }, 0.0f, 0.0f, false, false);
    flight.power = 0.0f;
    for (int s = 0; s < 120 * 30; s++) StepFlight(&flight, &world, (PilotInput){ .throttleSet = 0.0f }, FLIGHT_STEP);
    CHECK(flight.crash == CRASH_NONE && fabsf(flight.position.y - 400.0f) < 25.0f && fabsf(flight.bank) < 0.1f);
    FreeWorld(&world);
}

// Water puts out the fire below it. Anything else falls with a parachute, and a new try starts without it.
static void TestLoads(void) {
    static World world;
    const WorldObject fires[2] = { { .type = OBJECT_FIRE, .x = 500.0f, .z = 500.0f }, { .type = OBJECT_FIRE, .x = -900.0f, .z = 500.0f } };
    CHECK(InitWorld(&world, MAP_VALLEY, TIME_NOON, (Weather){ 0 }, fires, 2));
    int first = world.objectCount - 2, count = world.objectCount;
    CHECK(first >= 0 && world.objects[first].type == OBJECT_FIRE);
    Vector3 above = Vector3Add(world.objects[first].position, (Vector3){ 20.0f, 60.0f, 0.0f });
    DropLoad(&world, above, (Vector3){ 60.0f, 0.0f, 0.0f });
    CHECK(world.objects[first].over && !world.objects[first + 1].over && world.objectCount == count);
    DropLoad(&world, (Vector3){ 0.0f, 300.0f, -3000.0f }, (Vector3){ 0.0f, 0.0f, -60.0f });
    CHECK(world.objectCount == count + 1);
    const WorldObject *parcel = &world.objects[count];
    float fastest = 0.0f;
    for (int s = 0; s < 120 * 90; s++) {
        UpdateWorld(&world, FLIGHT_STEP);
        fastest = fminf(fastest, parcel->velocity.y);
    }
    CHECK(parcel->type == OBJECT_PARCEL && parcel->motion == MOTION_NONE && fastest < -5.0f && fastest > -10.0f);
    CHECK(fabsf(parcel->position.y - fmaxf(GetTerrainHeight(&world, parcel->position.x, parcel->position.z), world.waterLevel)) < 0.5f);
    ResetObjects(&world);
    CHECK(world.objectCount == count && !world.objects[first].over);
    for (int i = 0; i < MAX_WORLD_OBJECTS + 5; i++) DropLoad(&world, (Vector3){ 0.0f, 300.0f, -3000.0f }, (Vector3){ 0 });
    CHECK(world.objectCount == MAX_WORLD_OBJECTS);
    FreeWorld(&world);
}

// A computer shows its keys, a phone its touch controls, and a gamepad works on both.
static void TestDevices(void) {
    const DeviceUse none = { 0 }, finger = { .finger = true, .mouse = true }, pad = { .pad = true }, key = { .key = true }, mouse = { .mouse = true };
    CHECK(ChooseDevice(DEVICE_KEYBOARD, false, false, finger) == DEVICE_KEYBOARD);      // A computer with a touch screen.
    CHECK(ChooseDevice(DEVICE_KEYBOARD, false, true, pad) == DEVICE_GAMEPAD && ChooseDevice(DEVICE_GAMEPAD, false, true, none) == DEVICE_GAMEPAD);
    CHECK(ChooseDevice(DEVICE_GAMEPAD, false, true, mouse) == DEVICE_KEYBOARD && ChooseDevice(DEVICE_GAMEPAD, false, false, none) == DEVICE_KEYBOARD);
    CHECK(ChooseDevice(DEVICE_GAMEPAD, true, true, finger) == DEVICE_TOUCH && ChooseDevice(DEVICE_TOUCH, true, true, pad) == DEVICE_GAMEPAD);
    CHECK(ChooseDevice(DEVICE_GAMEPAD, true, false, none) == DEVICE_TOUCH && ChooseDevice(DEVICE_TOUCH, true, false, none) == DEVICE_TOUCH);
    for (int device = DEVICE_KEYBOARD; device <= DEVICE_TOUCH; device++) {
        CHECK(!ShowsTouchControls(false, (InputDevice)device) && ShowsControlHints(false, (InputDevice)device));
        CHECK(ShowsTouchControls(true, (InputDevice)device) != ShowsControlHints(true, (InputDevice)device));
    }
    CHECK(ShowsTouchControls(true, ChooseDevice(DEVICE_TOUCH, true, false, key)));      // Volume keys or a small keyboard.
    // In the air, a gamepad connected to a phone hides the touch controls, also when a finger brushes the screen.
    CHECK(ChooseFlightDevice(DEVICE_TOUCH, true, false, false, 0.0f, DEVICE_TOUCH) == DEVICE_TOUCH);
    CHECK(ChooseFlightDevice(DEVICE_TOUCH, true, true, true, 0.0f, DEVICE_TOUCH) == DEVICE_GAMEPAD);
    CHECK(ChooseFlightDevice(DEVICE_GAMEPAD, true, true, false, 0.2f, DEVICE_TOUCH) == DEVICE_GAMEPAD);
    // It gives way when it leaves, or when a finger insists.
    CHECK(ChooseFlightDevice(DEVICE_GAMEPAD, true, false, false, 0.0f, DEVICE_TOUCH) == DEVICE_TOUCH);
    CHECK(ChooseFlightDevice(DEVICE_GAMEPAD, true, true, false, FINGER_HOLD + 0.1f, DEVICE_TOUCH) == DEVICE_TOUCH);
    CHECK(ChooseFlightDevice(DEVICE_GAMEPAD, false, false, false, 0.0f, DEVICE_KEYBOARD) == DEVICE_KEYBOARD);
}

// Where the autopilot puts the stick is exactly what makes the turn that it wants.
static void TestCurves(void) {
    for (int i = -20; i <= 20; i++) {
        float wanted = (float)i / 20.0f;
        CHECK(fabsf(CurveStick(UncurveStick(wanted)) - wanted) < 0.001f);
    }
    CHECK(CurveStick(0.1f) == 0.0f && CurveStick(1.0f) == 1.0f && CurveStick(-1.0f) == -1.0f);
    KeyAxes axes = { 0 };
    HeldKeys keys = { .right = true, .gear = true };
    PilotInput first = PressKeys(&axes, &keys, 1.0f / 60.0f), second = PressKeys(&axes, &keys, 1.0f / 60.0f);
    CHECK(first.roll > 0.0f && second.roll > first.roll && first.toggleGear && !second.toggleGear);
}

// GEAR and FLAPS act once for each press, with any number of steps in a frame.
static void TestPresses(void) {
    static World world;
    CHECK(InitWorld(&world, MAP_VALLEY, TIME_NOON, (Weather){ 0 }, NULL, 0));
    for (int steps = 0; steps < 4; steps++) {
        Flight flight;
        StartFlight(&flight, &world, AIRCRAFT_SPITFIRE, (Vector3){ 0.0f, 900.0f, 0.0f }, 0.0f, 90.0f, false, false);      // The assisted mode moves them by itself.
        bool gear = flight.gearDown, flaps = flight.flapsDown;
        PressLatch latch = { 0 };
        for (int frame = 0; frame < 6; frame++) {
            PilotInput pilot = { .throttleSet = -1.0f, .toggleGear = frame == 0, .toggleFlaps = frame == 0 };
            HoldPresses(&latch, &pilot);
            // The press falls in a frame with 0, 1, 2 or 3 steps.
            for (int i = 0; i < (frame == 0 ? steps : 1); i++) {
                TakePresses(&latch, &pilot);
                StepFlight(&flight, &world, pilot, FLIGHT_STEP);
            }
        }
        CHECK(flight.gearDown != gear && flight.flapsDown != flaps);
    }
    FreeWorld(&world);
}

static void TestTouch(void) {
    static World world;
    Profile profile;
    ResetProfile(&profile);
    CHECK(InitWorld(&world, MAP_VALLEY, TIME_NOON, (Weather){ 0 }, NULL, 0));
    Flight flight;
    StartFlight(&flight, &world, AIRCRAFT_SPITFIRE, (Vector3){ 0.0f, 900.0f, 0.0f }, 0.0f, 100.0f, false, true);
    for (int swap = 0; swap < 2; swap++) {
        profile.settings.swapTouchSides = swap == 1;
        ResetTouch();
        Vector2 size = GetCanvasSize();
        float stickX = swap ? size.x - 128.0f : 128.0f, sliderX = swap ? 50.0f : size.x - 50.0f;
        // Two thumbs at once: stick to the right, throttle at the top.
        Finger fingers[2] = { { 4, { stickX, size.y - 124.0f } }, { 9, { sliderX, size.y - 60.0f } } };
        UpdateTouch(fingers, 2, &profile.settings, &flight, Vector2Zero());
        fingers[0].position.x += 80.0f;
        fingers[1].position.y = size.y - 250.0f;
        TouchState state = UpdateTouch(fingers, 2, &profile.settings, &flight, Vector2Zero());
        CHECK(state.pilot.roll > 0.8f && fabsf(state.pilot.pitch) < 0.1f && state.pilot.throttleSet > 0.95f);
        // Lifting the thumbs centers the stick and leaves the throttle alone.
        state = UpdateTouch(NULL, 0, &profile.settings, &flight, Vector2Zero());
        CHECK(fabsf(state.pilot.roll) < 0.001f && state.pilot.throttleSet < 0.0f);
    }
    FreeWorld(&world);
}

// Runs a device whose frames take `work` seconds on a screen with this period.
static Pace RunPace(float period, float work, int frames) {
    Pace pace = { .period = period, .margin = 0.004f, .images = 1 };
    for (int i = 0; i < frames; i++) {
        float ready = GetPaceDelay(&pace) + work, images = ceilf(ready / period - 0.001f);
        LearnPace(&pace, work, images * period);
    }
    return pace;
}

static void TestPace(void) {
    // A fast device reads the controls just before drawing, and is never late.
    Pace fast = RunPace(1.0f / 60.0f, 0.005f, 600);
    CHECK(!fast.parallel && fast.images == 1 && fast.late == 0);
    CHECK(GetPaceDelay(&fast) > 0.006f && GetPaceDelay(&fast) + 0.005f < fast.period);
    // One that needs almost all the time does not wait.
    Pace full = RunPace(1.0f / 60.0f, 0.0155f, 600);
    CHECK(!full.parallel && GetPaceDelay(&full) <= 0.0f);
    // On a phone with 120 images per second, 60 even ones are better than an uneven rhythm.
    Pace half = RunPace(1.0f / 120.0f, 0.012f, 600);
    CHECK(half.images == 2 && !half.parallel && half.late == 0);
    // Too slow for 60: the processor and the graphics card work at the same time.
    CHECK(RunPace(1.0f / 60.0f, 0.025f, 100).parallel);
    // The game counts whole images, and real time after a pause.
    CHECK(fabsf(GetSteadyTime(0.0150f, 1.0f / 60.0f) - 1.0f / 60.0f) < 1.0e-6f && fabsf(GetSteadyTime(0.0350f, 1.0f / 60.0f) - 2.0f / 60.0f) < 1.0e-6f);
    CHECK(GetSteadyTime(0.5f, 1.0f / 60.0f) == 0.5f);
    // In a browser, images on time leave room for a better one, one late in five asks for less work, and a pause says nothing.
    float goal = 1.0f / 60.0f, limitOfWork = goal * 0.80f, late = 0.0f;
    for (int i = 0; i < 300; i++) late = LearnLate(late, goal, goal);
    CHECK(GetLateWork(late, goal) < limitOfWork * 0.38f && LearnLate(late, 2.0f, goal) == late);
    for (int i = 0; i < 300; i++) late = LearnLate(late, i % 5 == 0 ? goal * 2.0f : goal, goal);
    CHECK(GetLateWork(late, goal) > limitOfWork);
}

static void TestFrameLimits(void) {
    // Half the images of the screen: the one in between passes, also before the pace is steady.
    Pace half = { .period = 1.0f / 60.0f, .images = 2, .least = 2 };
    CHECK(GetPaceDelay(&half) > half.period && GetPaceDelay(&half) < half.period * 2.0f);
    half.parallel = true;
    CHECK(GetPaceDelay(&half) > half.period);
    CHECK(GetEvenImages(1.0f / 60.0f, 0) == 1 && GetEvenImages(1.0f / 60.0f, 60) == 1 && GetEvenImages(1.0f / 60.0f, 30) == 2);
    CHECK(GetEvenImages(1.0f / 144.0f, 144) == 1 && GetEvenImages(1.0f / 144.0f, 60) == 0 && GetEvenImages(1.0f / 240.0f, 60) == 4);
    CHECK(GetEvenImages(1.0f / 60.0f, 1000) == 0 && GetEvenImages(1.0f / 1000.0f, 1000) == 1 && GetEvenImages(1.0f / 1000.0f, 500) == 2);
    // A limit of the player holds, even when the device could show more.
    Pace pace = { .period = 1.0f / 120.0f, .margin = 0.004f, .images = 2, .least = 2 };
    for (int i = 0; i < 600; i++) LearnPace(&pace, 0.002f, 2.0f / 120.0f);
    CHECK(pace.images == 2);
    int rates[MAX_OPTIONS], lines[MAX_OPTIONS], count = ListFrameRates(60, false, rates);
    CHECK(count <= MAX_OPTIONS && rates[0] == 0 && rates[count - 1] == MAX_FRAME_RATE);
    count = ListFrameRates(120, true, rates);
    CHECK(rates[count - 1] == 120);
    count = ListLines(1080, lines);
    CHECK(count > 3 && count <= MAX_OPTIONS && lines[0] == 0 && lines[1] < 1080);
    CHECK(FindOption(lines, count, 720) > 0 && FindOption(lines, count, 7) == 0);
}

// The quality that a device of this speed gets: `ultra` is what its best image takes, in seconds.
static int GetBalance(float ultra, float period) {
    static const float cost[QUALITY_COUNT] = { 0.35f, 0.5f, 0.7f, 1.0f };
    float seconds[QUALITY_COUNT] = { 0 };
    int quality = 0, tries = 0;
    while (!ChooseQuality(seconds, period, &quality) && tries++ < 10) seconds[quality] = ultra * cost[quality];
    CHECK(tries < 5);
    return quality;
}

static void TestBalance(void) {
    CHECK(GetBalance(0.002f, 1.0f / 60.0f) == QUALITY_ULTRA && GetBalance(0.002f, 1.0f / 144.0f) == QUALITY_ULTRA);
    CHECK(GetBalance(0.100f, 1.0f / 60.0f) == QUALITY_LOW);
    // A slow device never has to draw more than the cheapest image to find out.
    float slow[QUALITY_COUNT] = { [QUALITY_LOW] = 2.0f };
    int found = QUALITY_ULTRA;
    CHECK(ChooseQuality(slow, 1.0f / 60.0f, &found) && found == QUALITY_LOW);
    // Half of the width and the height are a quarter of the pixels. The image comes back when that saves nothing.
    CHECK(DidPixelsHelp(0.040f, 1.0f, 0.015f, 0.5f) && !DidPixelsHelp(0.040f, 1.0f, 0.039f, 0.5f) && !DidPixelsHelp(0.040f, 1.0f, 0.045f, 0.8f));
    int last = QUALITY_ULTRA;
    for (float ultra = 0.001f; ultra < 0.1f; ultra *= 1.1f) {
        int now = GetBalance(ultra, 1.0f / 60.0f);
        CHECK(now <= last && GetBalance(ultra, 1.0f / 120.0f) <= now);
        // A faster screen is no reason to give a device a poor image that it does not need.
        CHECK(now == QUALITY_LOW || GetBalance(ultra, 1.0f / 120.0f) > QUALITY_LOW);
        last = now;
    }
}

// The ground must change its detail little by little, never at once.
static void TestGroundDetail(void) {
    float before = -1.0f;
    for (float distance = 0.0f; distance < 20000.0f; distance += 1.0f) {
        int level = 0;
        float slide = GetGroundDetail(distance, 1.0f, &level), total = (float)level + slide;
        CHECK(slide >= 0.0f && slide <= 1.0f);
        CHECK(before < 0.0f || fabsf(total - before) < 0.05f);
        before = total;
    }
}

static int workSum;
static void CountToTen(void) { for (int i = 1; i <= 10; i++) workSum += i; }

static void TestWorker(void) {
    StartWork(CountToTen);
    FinishWork();
    CHECK(IsWorkDone() && workSum == 55);
    StartWork(CountToTen);          // A second job waits for the first one.
    StartWork(CountToTen);
    FinishWork();
    CHECK(IsWorkDone() && workSum == 165);
}

static float GetLoudness(int seconds) {
    static float samples[AUDIO_RATE * 2];
    double sum = 0.0;
    for (int k = 0; k < seconds; k++) {
        MixAudio(samples, AUDIO_RATE);
        for (int i = 0; i < AUDIO_RATE * 2; i++) sum += (double)samples[i] * (double)samples[i];
    }
    return (float)sqrt(sum / (double)(seconds * AUDIO_RATE * 2));
}

// The music is a background: the engine must stand well above it with the usual volumes.
// A phone draws the aircraft too, so each one has a limit.
static void TestModels(void) {
    StartAircraftModels();
    FinishWork();
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        const AircraftModel *model = GetAircraftModel((AircraftId)i);
        int triangles = CountAircraftTriangles((AircraftId)i);
        CHECK(triangles > 10000 && triangles <= 40000);
        CHECK(model->partCount > 0 && model->partCount < MAX_MODEL_PARTS - 1);
        bool finite = true;
        for (int v = 0; v < model->body.vertexCount * 3; v++) finite = finite && isfinite(model->body.vertices[v]) && isfinite(model->body.normals[v]);
        CHECK(finite);
    }
}

// Only the historical edition has two airships. They share the shape, and the flag adds its own.
static void TestFlagOf1936(void) {
    int triangles[2];
    for (int shown = 0; shown < 2; shown++) {
        ShowFlagOf1936(shown == 1);
        CHECK(IsFlagOf1936Shown() == (shown == 1 && HasFlagOf1936()));
        triangles[shown] = CountAircraftTriangles(AIRCRAFT_HINDENBURG);
        CHECK(triangles[shown] > 10000 && triangles[shown] <= 40000);
        const KitDef *def = GetKitDef(AIRCRAFT_HINDENBURG);
        int changed = 0;
        for (int k = 0; k < def->pieceCount; k++) {
            const PieceDef *piece = &def->pieces[k];
            CHECK(IsTitleCase(GetPieceNote(piece)) && IsProse(GetPieceStory(piece)) && strlen(GetPieceStory(piece)) > 60);
            changed += GetPieceNote(piece) != piece->note && GetPieceStory(piece) != piece->story;
        }
        CHECK(changed == (HasFlagOf1936() && shown == 0 ? 1 : 0));
        static Kit kit;
        BuildKit(&kit, AIRCRAFT_HINDENBURG);
        CHECK(kit.triangleCount > triangles[shown] / 2 && kit.triangleCount <= 130000);
        FreeKit(&kit);
    }
    CHECK(HasFlagOf1936() ? triangles[1] > triangles[0] : triangles[1] == triangles[0]);
}

// Every aircraft comes apart into the pieces of its list, and each one has a story.
static void TestKits(void) {
    static Kit kit;
    for (int i = 0; i < AIRCRAFT_COUNT; i++) {
        const KitDef *def = GetKitDef((AircraftId)i);
        int before = failures;
        CHECK(IsTitleCase(def->maker) && IsProse(def->story) && strlen(def->firstFlight) == 4);
        CHECK(def->pieceCount >= 10 && def->pieceCount <= MAX_KIT_PIECES);
        for (int k = 0; k < def->ruleCount; k++) CHECK(def->rules[k].piece >= -1 && def->rules[k].piece < def->pieceCount);
        BuildKit(&kit, (AircraftId)i);
        CHECK(kit.triangleCount > CountAircraftTriangles((AircraftId)i) / 2 && kit.triangleCount <= 130000);
        for (int k = 0; k < def->pieceCount; k++) {
            const PieceDef *piece = &def->pieces[k];
            int halves = 0;
            CHECK(IsTitleCase(piece->name) && IsTitleCase(piece->note) && IsProse(piece->story) && strlen(piece->story) > 60);
            for (int j = 0; j < k; j++) CHECK(strcmp(def->pieces[j].name, piece->name) != 0);
            for (int j = 0; j < kit.partCount; j++) halves += kit.parts[j].piece == k;
            CHECK(halves == (piece->pair ? 2 : 1));
            CHECK(GetPieceProgress(def, k, 0.0f) == 0.0f && GetPieceProgress(def, k, 1.0f) == 1.0f);
            if (failures > before) { printf("  in the piece \"%s\" of %s\n", piece->name, GetAircraft((AircraftId)i)->name); before = failures; }
        }
        for (int k = 0; k < kit.partCount; k++) {
            const KitPart *part = &kit.parts[k];
            bool real = part->pointCount >= 3 && part->radius > 0.0f;
            for (int j = 0; j < part->pointCount * 3; j++) real = real && isfinite(part->points[j]);
            CHECK(real);
            // Whole, nothing has moved. In pieces, a line through a triangle of a piece touches that piece from one side at least.
            Matrix rest = GetPartTransform(&kit, k, 0.0f), away = GetPartTransform(&kit, k, 1.0f);
            CHECK(fabsf(rest.m12) + fabsf(rest.m13) + fabsf(rest.m14) < 0.001f);
            bool touched = false;
            for (int j = 0; j + 2 < part->pointCount && !touched; j += 3 * (1 + part->pointCount / 300)) {
                const float *p = &part->points[j * 3];
                Vector3 a = { p[0], p[1], p[2] }, b = { p[3], p[4], p[5] }, c = { p[6], p[7], p[8] };
                Vector3 middle = Vector3Transform(Vector3Scale(Vector3Add(a, Vector3Add(b, c)), 1.0f / 3.0f), away);
                for (int s = 0; s < 6 && !touched; s++) {
                    Vector3 way = { s / 2 == 0 ? (float)(s % 2 * 2 - 1) : 0.02f, s / 2 == 1 ? (float)(s % 2 * 2 - 1) : 0.03f, s / 2 == 2 ? (float)(s % 2 * 2 - 1) : 0.01f };
                    int found = FindKitPart(&kit, (Ray){ Vector3Subtract(middle, Vector3Scale(way, 100.0f)), Vector3Normalize(way) }, 1.0f);
                    touched = found == k;
                }
            }
            CHECK(touched);
            if (failures > before) { printf("  in a part of the piece \"%s\" of %s\n", def->pieces[part->piece].name, GetAircraft((AircraftId)i)->name); before = failures; }
        }
        CHECK(FindKitPart(&kit, (Ray){ { 0.0f, 500.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, 1.0f) == -1);
        FreeKit(&kit);
    }
}

static void TestMusicLevel(void) {
    Profile fresh;
    ResetProfile(&fresh);
    const Settings *s = &fresh.settings;
    SetWeatherAudio(0.0f, 0.0f);
    SetFlightAudio(NULL, false);
    SetAudioVolumes(s->musicVolume * s->musicVolume, 0.0f, 0.0f);
    PlayMusic(MUSIC_FLIGHT);
    GetLoudness(6);
    float music = GetLoudness(10);
    PlayMusic(MUSIC_NONE);
    GetLoudness(6);
    Flight flight = { .id = AIRCRAFT_CESSNA, .spec = GetAircraft(AIRCRAFT_CESSNA), .power = 0.7f, .airspeed = 50.0f, .gLoad = 1.0f, .heightAboveGround = 500.0f };
    SetAudioVolumes(0.0f, 0.0f, s->engineVolume * s->engineVolume);
    SetFlightAudio(&flight, false);
    GetLoudness(2);
    float engine = GetLoudness(3);
    CHECK(music > 0.001f && engine > music * 2.0f);
    SetFlightAudio(NULL, false);
}

// The name and the result screens may last a few seconds, so their music cannot
// wait. Before, it took five seconds to be heard after a mission.
static void TestEndMusic(MusicId id) {
    SetWeatherAudio(0.0f, 0.0f);
    SetFlightAudio(NULL, false);
    SetAudioVolumes(0.5f, 0.0f, 0.0f);
    PlayMusic(MUSIC_FLIGHT);
    GetLoudness(8);
    PlayMusic(id);
    GetLoudness(1);
    float early = GetLoudness(1);
    GetLoudness(8);
    CHECK(early > GetLoudness(6) * 0.5f);
}

static void TestAudio(void) {
    static float samples[AUDIO_RATE * 2];
    SetAudioVolumes(1.0f, 1.0f, 1.0f);
    PlayMusic(MUSIC_FLIGHT);
    for (int i = 0; i < SOUND_COUNT; i++) {
        PlaySoundEffect((SoundId)i);
        MixAudio(samples, AUDIO_RATE);
        float peak = 0.0f;
        for (int s = 0; s < AUDIO_RATE * 2; s++) peak = fmaxf(peak, isfinite(samples[s]) ? fabsf(samples[s]) : 99.0f);
        CHECK(peak > 0.0f && peak <= 1.0f);
    }
}

// --- Missions --------------------------------------------------------------

// What the hands of the autopilot did last, and for how long.
typedef struct Hands {
    HeldKeys keys;
    HeldPad pad;
    Finger thumb;
    int kept[TAP_COUNT], steps;
    bool braking, human;
} Hands;

// Nobody could repeat a tap of 8 ms, a stick that jumps, or a third thumb.
static void WatchHands(Hands *hands, const Demo *demo, const Settings *settings) {
    const HeldKeys *k = &demo->keys, *b = &hands->keys;
    bool now[TAP_COUNT] = { k->left, k->right, k->climb, k->dive, k->faster, k->slower, k->brake || demo->pad.brake || demo->braking };
    bool before[TAP_COUNT] = { b->left, b->right, b->climb, b->dive, b->faster, b->slower, b->brake || hands->pad.brake || hands->braking };
    const int shortest = (int)(0.08f / FLIGHT_STEP);
    for (int i = 0; i < TAP_COUNT; i++) {
        if (now[i] == before[i]) { hands->kept[i]++; continue; }
        if (hands->kept[i] < shortest && hands->steps > shortest) hands->human = false;
        hands->kept[i] = 1;
    }
    const float reach = 10.0f * FLIGHT_STEP;        // From the middle to the edge in a tenth of a second.
    if (Vector2Distance(demo->pad.stick, hands->pad.stick) > reach) hands->human = false;
    if (demo->fingerCount > 2) hands->human = false;
    if (demo->fingerCount > 0 && hands->thumb.id != 0 && Vector2Distance(demo->fingers[0].position, hands->thumb.position) > reach * GetStickRadius(settings)) hands->human = false;
    hands->keys = demo->keys;
    hands->pad = demo->pad;
    hands->braking = demo->braking;
    if (demo->fingerCount > 0) hands->thumb = demo->fingers[0];
    hands->steps++;
}

// The flight to watch must win without a penalty, whatever the player holds, and
// the real flight must repeat the rehearsal. The recommended aircraft also wins
// the gold medal. The others may be too slow for it.
static void FlyDemo(World *world, int index, AircraftId aircraft, InputDevice device, float sensitivity, bool showTimes) {
    static const char *const names[3] = { "keyboard", "gamepad", "touch" };
    const LevelDef *level = GetLevel(index);
    Profile fresh;
    ResetProfile(&fresh);
    fresh.settings.sensitivity = sensitivity;
    Settings settings = GetDemoSettings(&fresh.settings);
    Flight flight;
    Mission mission = { .level = level, .levelIndex = index };
    Demo demo;
    const char *name = GetAircraft(aircraft)->name;
    bool perfect = RehearseDemo(&demo, device, &settings, &mission, world, &flight, aircraft);
    mission.state = MISSION_RUNNING;
    Hands hands = { .human = true };
    while (mission.state == MISSION_RUNNING && mission.time < 600.0f) {
        PilotInput pilot = StepDemo(&demo, &settings, &mission, world, &flight);
        WatchHands(&hands, &demo, &settings);
        StepMission(&mission, world, &flight, pilot);
    }
    if (!hands.human) {
        printf("FAILED %s with %s: no person could repeat the flight with %s\n", level->key, name, names[device]);
        failures++;
    }
    bool gold = perfect && GetMedal(level, GetMissionTime(&mission)) == 0;
    if (mission.state != MISSION_WON || mission.penalty > 0.0f || (aircraft == level->recommended && !gold)) {
        printf("FAILED %s with %s: the flight to watch with %s %s after %.1f s, with %.0f s of penalties\n", level->key, name, names[device], mission.state == MISSION_WON ? "ended" : "was lost", (double)GetMissionTime(&mission), (double)mission.penalty);
        failures++;
    } else if (showTimes) {
        printf("%-19s to watch with %-8s %6.1f s\n", name, names[device], (double)GetMissionTime(&mission));
    }
}

static void FlyMission(int index, bool showTimes) {
    static World world;
    const LevelDef *level = GetLevel(index);
    // Every flight starts like a new try in the game, in the same world. Making it again would take most of the time.
    Flight flight;
    Mission mission;
    CHECK(StartMission(&mission, &world, &flight, index, level->recommended, true));
    for (int id = 0; id < AIRCRAFT_COUNT; id++) {
        if ((level->allowed & ALLOW(id)) == 0U) continue;
        const char *name = GetAircraft((AircraftId)id)->name;
        Autopilot pilot = { 0 };
        RestartMission(&mission, &world, &flight, (AircraftId)id, true);
        for (int i = 0; i < mission.taskCount; i++) {
            if (level->tasks[i].type != TASK_LAND || mission.targetObjects[i] >= 0) continue;
            printf("FAILED %s: there is nothing to land on for task %d\n", level->key, i + 1);
            failures++;
        }
        mission.state = MISSION_RUNNING;
        for (int s = 0; s < 120 * 900 && mission.state == MISSION_RUNNING; s++) StepMission(&mission, &world, &flight, FlyAutopilot(&pilot, &mission, &world, &flight));
        if (mission.state != MISSION_WON) {
            printf("FAILED %s with %s: %s (%d of %d)\n", level->key, name, mission.result != NULL ? mission.result : "out of time", mission.current, mission.taskCount);
            failures++;
        } else if (showTimes) {
            printf("%-16s %6.1f s\n", name, (double)GetMissionTime(&mission));
        }
    }
    for (int id = 0; id < AIRCRAFT_COUNT; id++) {
        if ((level->allowed & ALLOW(id)) == 0U) continue;
        for (int device = DEVICE_KEYBOARD; device <= DEVICE_TOUCH; device++) FlyDemo(&world, index, (AircraftId)id, (InputDevice)device, 1.0f, showTimes);
    }
    FlyDemo(&world, index, level->recommended, DEVICE_KEYBOARD, 1.5f, false);       // Each key turns more, and a tap has the same shortest time.
    FreeWorld(&world);
}

int main(int argc, char **argv) {
    if (argc == 4 && strcmp(argv[1], "part") == 0) {
        // Neighbors have a similar length, so each part takes one of every few.
        int part = atoi(argv[2]), parts = atoi(argv[3]);
        CHECK(part >= 1 && part <= parts);
        for (int i = part - 1; i >= 0 && parts > 0 && i < GetLevelCount(); i += parts) FlyMission(i, false);
        printf("missions, part %d of %d: %d failures\n", part, parts, failures);
    } else if (argc == 3 && strcmp(argv[1], "fly") == 0) {
        int index = FindLevel(argv[2]);
        if (index < 0) { printf("No mission has the key \"%s\"\n", argv[2]); return 1; }
        FlyMission(index, true);
    } else {
        TestProfile();
        TestSaveFiles();
        TestNames();
        TestRings();
        TestProgress();
        TestKeyRepeat();
        TestCatalogs();
        TestTexts();
        TestFlight();
        TestPhysics();
        TestPerformance();
        TestAirship();
        TestLoads();
        TestDevices();
        TestPresses();
        TestCurves();
        TestTouch();
        TestAudio();
        TestMusicLevel();
        for (int id = MUSIC_FINISH; id < MUSIC_COUNT; id++) TestEndMusic((MusicId)id);
        TestPace();
        TestFrameLimits();
        TestBalance();
        TestGroundDetail();
        TestWorker();
        TestModels();
        TestKits();
        TestFlagOf1936();
        printf("units: %d failures\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
