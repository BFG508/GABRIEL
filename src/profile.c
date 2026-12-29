#include "profile.h"

#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pace.h"
#include "platform.h"

#define FILE_NAME "gabriel.save"
#define SCORES_FOLDER "scores"
#define PATH_LENGTH 560
#define FORMAT "GABRIEL 2"
#define SUM_KEY "sum "

// Every setting is one row, so that reading, writing and limits stay together.
typedef enum FieldType { FIELD_FLOAT, FIELD_INT, FIELD_BOOL } FieldType;
typedef struct Field { const char *key; FieldType type; size_t offset; float low, high; } Field;

#define FIELD(name, type, low, high) { #name, type, offsetof(Settings, name), low, high }
static const Field fields[] = {
    FIELD(musicVolume, FIELD_FLOAT, 0.0f, 1.0f), FIELD(effectsVolume, FIELD_FLOAT, 0.0f, 1.0f), FIELD(engineVolume, FIELD_FLOAT, 0.0f, 1.0f),
    FIELD(quality, FIELD_INT, -1.0f, 3.0f), FIELD(realistic, FIELD_BOOL, 0.0f, 1.0f), FIELD(invertPitch, FIELD_BOOL, 0.0f, 1.0f),
    FIELD(showHelp, FIELD_BOOL, 0.0f, 1.0f), FIELD(reduceMotion, FIELD_BOOL, 0.0f, 1.0f), FIELD(windowed, FIELD_BOOL, 0.0f, 1.0f), FIELD(units, FIELD_INT, 0.0f, 1.0f),
    FIELD(flagOf1936, FIELD_BOOL, 0.0f, 1.0f),
    FIELD(uiScale, FIELD_FLOAT, 0.8f, 1.3f), FIELD(sensitivity, FIELD_FLOAT, 0.5f, 1.5f), FIELD(camera, FIELD_INT, 0.0f, 2.0f),
    FIELD(touchSteering, FIELD_INT, 0.0f, 1.0f), FIELD(swapTouchSides, FIELD_BOOL, 0.0f, 1.0f), FIELD(touchSize, FIELD_FLOAT, 0.8f, 1.4f),
    FIELD(touchOpacity, FIELD_FLOAT, 0.3f, 1.0f), FIELD(frameRate, FIELD_INT, 0.0f, MAX_FRAME_RATE), FIELD(resolution, FIELD_INT, 0.0f, 8640.0f),
    FIELD(windowSize, FIELD_INT, 0.0f, 8640.0f), FIELD(balanced, FIELD_INT, -1.0f, 3.0f), FIELD(balancedFor, FIELD_INT, 0.0f, 999999.0f),
};

void ResetProfile(Profile *profile) {
    *profile = (Profile){ 0 };
    profile->settings = (Settings){
        .musicVolume = 0.6f, .effectsVolume = 0.8f, .engineVolume = 0.7f, .quality = -1, .balanced = -1, .showHelp = true, .flagOf1936 = true,
        .uiScale = 1.0f, .sensitivity = 1.0f, .touchSize = 1.0f, .touchOpacity = 0.7f,
    };
}

void CleanName(char *name) {
    int out = 0;
    for (int i = 0; name[i] != '\0' && out < NAME_LENGTH; i++) {
        if (name[i] < ' ' || name[i] > '~') continue;
        if (name[i] == ' ' && out == 0) continue;
        name[out++] = name[i];
    }
    while (out > 0 && name[out - 1] == ' ') out--;
    name[out] = '\0';
}

// --- Records ---------------------------------------------------------------

static const char *const modelKeys[FLIGHT_MODEL_COUNT] = { "assisted", "realistic" };

FlightModel GetFlightModel(const Settings *settings) { return settings->realistic ? MODEL_REALISTIC : MODEL_ASSISTED; }

static bool IsTable(int level, FlightModel model) { return level >= 0 && level < GetLevelCount() && (int)model >= 0 && model < FLIGHT_MODEL_COUNT; }

int GetRecordRank(const Profile *profile, int level, FlightModel model, float time) {
    if (!IsTable(level, model) || !(time > 0.0f)) return -1;
    for (int i = 0; i < RECORDS_PER_LEVEL; i++) {
        float other = profile->records[level][model][i].time;
        if (other <= 0.0f || time < other) return i;
    }
    return -1;
}

void KeepAircraftTime(Profile *profile, int level, FlightModel model, AircraftId aircraft, float time) {
    if (!IsTable(level, model) || (int)aircraft < 0 || aircraft >= AIRCRAFT_COUNT || !(time > 0.0f)) return;
    float *best = &profile->bests[level][model][aircraft];
    if (*best <= 0.0f || time < *best) *best = time;
}

float GetAircraftTime(const Profile *profile, int level, FlightModel model, AircraftId aircraft) {
    return IsTable(level, model) && (int)aircraft >= 0 && aircraft < AIRCRAFT_COUNT ? profile->bests[level][model][aircraft] : 0.0f;
}

int AddRecord(Profile *profile, int level, FlightModel model, Record record) {
    KeepAircraftTime(profile, level, model, record.aircraft, record.time);
    int rank = GetRecordRank(profile, level, model, record.time);
    if (rank < 0) return -1;
    Record *rows = profile->records[level][model];
    memmove(&rows[rank + 1], &rows[rank], sizeof(Record) * (size_t)(RECORDS_PER_LEVEL - 1 - rank));
    CleanName(record.name);
    if (record.name[0] == '\0') snprintf(record.name, sizeof(record.name), "Pilot");
    rows[rank] = record;
    return rank;
}

float GetBestTime(const Profile *profile, int level, FlightModel model) { return IsTable(level, model) ? profile->records[level][model][0].time : 0.0f; }

float GetBestOfBoth(const Profile *profile, int level) {
    float assisted = GetBestTime(profile, level, MODEL_ASSISTED), realistic = GetBestTime(profile, level, MODEL_REALISTIC);
    if (assisted <= 0.0f || realistic <= 0.0f) return fmaxf(assisted, realistic);
    return fminf(assisted, realistic);
}

int CountMissionsWon(const Profile *profile) {
    int count = 0;
    for (int i = 0; i < GetLevelCount(); i++) if (profile->logbook[i].wins > 0 || GetBestOfBoth(profile, i) > 0.0f) count++;
    return count;
}

int GetToday(void) {
    time_t now = time(NULL);
    const struct tm *local = localtime(&now);
    return local != NULL ? (local->tm_year + 1900) * 10000 + (local->tm_mon + 1) * 100 + local->tm_mday : 0;
}

// --- Text format -----------------------------------------------------------

static void WriteField(Settings *settings, const Field *field, float value) {
    if (!isfinite(value)) return;
    value = ClampF(value, field->low, field->high);
    char *address = (char *)settings + field->offset;
    if (field->type == FIELD_FLOAT) memcpy(address, &value, sizeof(value));
    if (field->type == FIELD_INT) { int number = (int)roundf(value); memcpy(address, &number, sizeof(number)); }
    if (field->type == FIELD_BOOL) { bool flag = value > 0.5f; memcpy(address, &flag, sizeof(flag)); }
}

static float ReadField(const Settings *settings, const Field *field) {
    const char *address = (const char *)settings + field->offset;
    float value = 0.0f;
    int number = 0;
    bool flag = false;
    if (field->type == FIELD_FLOAT) memcpy(&value, address, sizeof(value));
    if (field->type == FIELD_INT) { memcpy(&number, address, sizeof(number)); value = (float)number; }
    if (field->type == FIELD_BOOL) { memcpy(&flag, address, sizeof(flag)); value = flag ? 1.0f : 0.0f; }
    return value;
}

static void ParseRecord(Profile *profile, const char *line) {
    char level[32], model[16], aircraft[32];
    float time = 0.0f;
    int date = 0, used = 0;
    if (sscanf(line, "time %31s %15s %31s %f %d %n", level, model, aircraft, &time, &date, &used) < 5 || used == 0) return;
    AircraftId id = FindAircraft(aircraft);
    if (id == AIRCRAFT_COUNT || !isfinite(time) || time <= 0.0f || time > 36000.0f) return;
    if (date < 20000101 || date > 99991231) date = 0;
    for (int m = 0; m < FLIGHT_MODEL_COUNT; m++) {
        if (strcmp(model, modelKeys[m]) != 0) continue;
        Record record = { .aircraft = id, .time = time, .date = date };
        snprintf(record.name, sizeof(record.name), "%.*s", NAME_LENGTH, line + used);
        AddRecord(profile, FindLevel(level), (FlightModel)m, record);
    }
}

static void ParseAircraftTime(Profile *profile, const char *line) {
    char level[32], model[16], aircraft[32];
    float time = 0.0f;
    if (sscanf(line, "best %31s %15s %31s %f", level, model, aircraft, &time) != 4 || !isfinite(time) || time > 36000.0f) return;
    for (int m = 0; m < FLIGHT_MODEL_COUNT; m++) {
        if (strcmp(model, modelKeys[m]) == 0) KeepAircraftTime(profile, FindLevel(level), (FlightModel)m, FindAircraft(aircraft), time);
    }
}

static void ParseLine(Profile *profile, const char *line) {
    char key[32], other[32];
    float value = 0.0f;
    int flights = 0, wins = 0;
    if (strncmp(line, "time ", 5) == 0) {
        ParseRecord(profile, line);
    } else if (strncmp(line, "best ", 5) == 0) {
        ParseAircraftTime(profile, line);
    } else if (strncmp(line, "pilot ", 6) == 0) {
        char name[NAME_LENGTH + 1];
        snprintf(name, sizeof(name), "%.*s", NAME_LENGTH, line + 6);
        CleanName(name);
        memcpy(profile->lastName, name, sizeof(name));
    } else if (sscanf(line, "last %31s %31s", key, other) == 2) {
        int level = FindLevel(key);
        AircraftId id = FindAircraft(other);
        if (level >= 0) profile->lastLevel = level;
        if (id != AIRCRAFT_COUNT) profile->lastAircraft = id;
    } else if (sscanf(line, "flown %31s %d %d", key, &flights, &wins) == 3) {
        int level = FindLevel(key);
        if (level >= 0 && wins >= 0 && flights >= wins && flights < 1000000) profile->logbook[level] = (Logbook){ flights, wins };
    } else if (sscanf(line, "%31s %f", key, &value) == 2) {
        for (int i = 0; i < COUNT_OF(fields); i++) {
            if (strcmp(fields[i].key, key) == 0) WriteField(&profile->settings, &fields[i], value);
        }
    }
}

void ParseProfile(Profile *profile, const char *text) {
    char line[160];
    while (*text != '\0') {
        size_t length = strcspn(text, "\r\n");
        size_t copied = length < sizeof(line) - 1 ? length : sizeof(line) - 1;
        memcpy(line, text, copied);
        line[copied] = '\0';
        ParseLine(profile, line);
        text += length;
        while (*text == '\r' || *text == '\n') text++;
    }
}

// FNV-1a: tells a complete file from a cut or altered one.
static uint32_t GetSum(const char *text, size_t length) {
    uint32_t sum = 2166136261U;
    for (size_t i = 0; i < length; i++) {
        if (text[i] == '\r') continue;
        sum = (sum ^ (uint32_t)(unsigned char)text[i]) * 16777619U;
    }
    return sum;
}

bool IsProfileIntact(const char *text) {
    if (strncmp(text, FORMAT, strlen(FORMAT)) != 0) return false;
    const char *last = NULL;
    for (const char *at = strstr(text, "\n" SUM_KEY); at != NULL; at = strstr(at + 1, "\n" SUM_KEY)) last = at + 1;
    if (last == NULL) return false;
    return strtoul(last + strlen(SUM_KEY), NULL, 16) == (unsigned long)GetSum(text, (size_t)(last - text));
}

typedef struct Writer { char *text; int capacity, used; } Writer;

static void Append(Writer *writer, const char *format, ...) {
    if (writer->used >= writer->capacity) return;
    va_list arguments;
    va_start(arguments, format);
    writer->used += vsnprintf(writer->text + writer->used, (size_t)(writer->capacity - writer->used), format, arguments);
    va_end(arguments);
}

static int Finish(Writer *writer) {
    if (writer->used < writer->capacity) Append(writer, SUM_KEY "%08x\n", (unsigned)GetSum(writer->text, (size_t)writer->used));
    return writer->used < writer->capacity ? writer->used : -1;
}

int WriteSettings(const Profile *profile, char *text, int capacity) {
    Writer writer = { text, capacity, 0 };
    Append(&writer, "%s\n", FORMAT);
    for (int i = 0; i < COUNT_OF(fields); i++) Append(&writer, "%s %g\n", fields[i].key, (double)ReadField(&profile->settings, &fields[i]));
    Append(&writer, "pilot %s\nlast %s %s\n", profile->lastName, GetLevel(profile->lastLevel)->key, GetAircraft(profile->lastAircraft)->key);
    return Finish(&writer);
}

int WriteScores(const Profile *profile, int level, char *text, int capacity) {
    Writer writer = { text, capacity, 0 };
    const char *key = GetLevel(level)->key;
    Append(&writer, "%s\nflown %s %d %d\n", FORMAT, key, profile->logbook[level].flights, profile->logbook[level].wins);
    for (int m = 0; m < FLIGHT_MODEL_COUNT; m++) {
        for (int k = 0; k < RECORDS_PER_LEVEL && profile->records[level][m][k].time > 0.0f; k++) {
            const Record *record = &profile->records[level][m][k];
            Append(&writer, "time %s %s %s %.3f %d %s\n", key, modelKeys[m], GetAircraft(record->aircraft)->key, (double)record->time, record->date, record->name);
        }
        for (int a = 0; a < AIRCRAFT_COUNT; a++) {
            float best = profile->bests[level][m][a];
            if (best > 0.0f) Append(&writer, "best %s %s %s %.3f\n", key, modelKeys[m], GetAircraft((AircraftId)a)->key, (double)best);
        }
    }
    return Finish(&writer);
}

// --- Files -----------------------------------------------------------------

static void GetSettingsPath(char *path, size_t size) { snprintf(path, size, "%s/%s", GetSaveFolder(), FILE_NAME); }

static void GetScoresPath(char *path, size_t size, int level) { snprintf(path, size, "%s/%s/%s.save", GetSaveFolder(), SCORES_FOLDER, GetLevel(level)->key); }

static bool ReadFileInto(const char *path, const char *ending, char *text) {
    char name[PATH_LENGTH + 8];
    snprintf(name, sizeof(name), "%s%s", path, ending);
    FILE *file = fopen(name, "rb");
    if (file == NULL) return false;
    size_t length = fread(text, 1, PROFILE_CAPACITY - 1, file);
    fclose(file);
    text[length] = '\0';
    return length > 0;
}

// In order: the save, a finished one that was never renamed, and the previous
// one. If none is complete, the lines of the save that still make sense.
static bool ReadSave(const char *path, char *text) {
    static const char *const endings[3] = { "", ".new", ".old" };
    for (int i = 0; i < COUNT_OF(endings); i++) if (ReadFileInto(path, endings[i], text) && IsProfileIntact(text)) return true;
    return ReadFileInto(path, "", text);
}

// The save is never open for writing, so closing the game by force cannot damage it.
static bool ReplaceSave(const char *path, const char *text, int length) {
    char fresh[PATH_LENGTH + 8], previous[PATH_LENGTH + 8];
    snprintf(fresh, sizeof(fresh), "%s.new", path);
    snprintf(previous, sizeof(previous), "%s.old", path);
    FILE *file = length > 0 ? fopen(fresh, "wb") : NULL;
    if (file == NULL) return false;
    bool written = fwrite(text, 1, (size_t)length, file) == (size_t)length;
    written = fclose(file) == 0 && written;
    if (!written) return false;
    remove(previous);
    rename(path, previous);
    return rename(fresh, path) == 0 && KeepSave(path);
}

void LoadProfile(Profile *profile) {
    static char text[PROFILE_CAPACITY];
    static Profile scores;
    char path[PATH_LENGTH];
    ResetProfile(profile);
    GetSettingsPath(path, sizeof(path));
    if (ReadSave(path, text)) ParseProfile(profile, text);      // Saves of earlier versions have the times here.
    for (int i = 0; i < GetLevelCount(); i++) {
        GetScoresPath(path, sizeof(path), i);
        if (!ReadSave(path, text)) continue;
        // A file only counts for its own mission, whatever it says inside.
        ResetProfile(&scores);
        ParseProfile(&scores, text);
        profile->logbook[i] = scores.logbook[i];
        memcpy(profile->records[i], scores.records[i], sizeof(scores.records[i]));
        memcpy(profile->bests[i], scores.bests[i], sizeof(scores.bests[i]));
    }
}

bool SaveScores(const Profile *profile, int level) {
    static char text[PROFILE_CAPACITY];
    char path[PATH_LENGTH];
    if (level < 0 || level >= GetLevelCount()) return false;
    snprintf(path, sizeof(path), "%s/%s", GetSaveFolder(), SCORES_FOLDER);
    if (!DirectoryExists(path)) MakeDirectory(path);
    GetScoresPath(path, sizeof(path), level);
    return ReplaceSave(path, text, WriteScores(profile, level, text, PROFILE_CAPACITY));
}

bool SaveProfile(const Profile *profile) {
    static char text[PROFILE_CAPACITY];
    char path[PATH_LENGTH];
    // The times of an earlier version move to their own files before the old one is replaced.
    for (int i = 0; i < GetLevelCount(); i++) {
        if (profile->logbook[i].flights <= 0 && GetBestOfBoth(profile, i) <= 0.0f) continue;
        GetScoresPath(path, sizeof(path), i);
        if (!FileExists(path) && !SaveScores(profile, i)) return false;
    }
    GetSettingsPath(path, sizeof(path));
    return ReplaceSave(path, text, WriteSettings(profile, text, PROFILE_CAPACITY));
}
