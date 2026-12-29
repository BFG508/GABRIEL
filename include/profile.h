// What the game remembers between sessions. The settings are in one file, and
// every mission has its own file with its best times:
//   gabriel.save             settings, name of the pilot and last flight
//   scores/the-orbit.save    times and flights of the mission "the-orbit"
#ifndef PROFILE_H
#define PROFILE_H

#include "aircraft.h"
#include "levels.h"

#define NAME_LENGTH 12
#define RECORDS_PER_LEVEL 10
#define PROFILE_CAPACITY (4096 + MAX_LEVELS * 2048)     // Bytes. Earlier versions kept every time in one file.

typedef enum Units { UNITS_METRIC, UNITS_AVIATION } Units;
typedef enum TouchSteering { STEER_STICK, STEER_TILT } TouchSteering;

typedef struct Settings {
    float musicVolume, effectsVolume, engineVolume;     // 0..1
    int quality;                // Quality, or -1 for Balanced.
    int balanced, balancedFor;  // The quality that Balanced found for a device, and which device that was.
    int frameRate;              // Images per second, or 0 to follow the screen.
    int resolution;             // Lines of the scene in full screen, or 0 for all those of the screen.
    int windowSize;             // Lines of the window, or 0 for two thirds of the screen.
    bool realistic;
    bool invertPitch;
    bool showHelp;              // Control hints during the flight.
    bool reduceMotion;          // Screens change without sliding.
    bool windowed;              // Full screen by default.
    bool flagOf1936;            // On the Hindenburg of the historical edition.
    int units;                  // Units
    float uiScale;              // 0.8..1.3
    float sensitivity;          // 0.5..1.5
    int camera;                 // FollowMode
    int touchSteering;          // TouchSteering
    bool swapTouchSides;
    float touchSize;            // 0.8..1.4
    float touchOpacity;         // 0.3..1
} Settings;

// Each mission keeps two tables, because the two flight models are not equally hard.
typedef enum FlightModel { MODEL_ASSISTED, MODEL_REALISTIC, FLIGHT_MODEL_COUNT } FlightModel;

typedef struct Record {
    char name[NAME_LENGTH + 1];
    AircraftId aircraft;
    float time;                 // Seconds. 0 marks an empty row.
    int date;                   // 20261231. 0 when unknown.
} Record;

typedef struct Logbook { int flights, wins; } Logbook;

typedef struct Profile {
    Settings settings;
    char lastName[NAME_LENGTH + 1];
    int lastLevel;              // 0-based
    AircraftId lastAircraft;
    Logbook logbook[MAX_LEVELS];
    Record records[MAX_LEVELS][FLIGHT_MODEL_COUNT][RECORDS_PER_LEVEL];
    float bests[MAX_LEVELS][FLIGHT_MODEL_COUNT][AIRCRAFT_COUNT];    // Seconds with each aircraft, also when the table has ten faster ones. 0 when there is none.
} Profile;

void ResetProfile(Profile *profile);
// Text in and out. Damaged or unknown lines are skipped, never trusted.
void ParseProfile(Profile *profile, const char *text);
int WriteSettings(const Profile *profile, char *text, int capacity);             // -1 when it does not fit.
int WriteScores(const Profile *profile, int level, char *text, int capacity);   // The same.
bool IsProfileIntact(const char *text);                                         // Checks the sum on the last line.
void LoadProfile(Profile *profile);
bool SaveProfile(const Profile *profile);           // The settings, and any scores without a file of their own.
bool SaveScores(const Profile *profile, int level); // The file of one mission.

FlightModel GetFlightModel(const Settings *settings);
// Position the time would take in the table, or -1 when it is too slow.
int GetRecordRank(const Profile *profile, int level, FlightModel model, float time);
int AddRecord(Profile *profile, int level, FlightModel model, Record record);
// Keeps the time if it is the best one of that aircraft. AddRecord() does it too.
void KeepAircraftTime(Profile *profile, int level, FlightModel model, AircraftId aircraft, float time);
float GetAircraftTime(const Profile *profile, int level, FlightModel model, AircraftId aircraft);   // 0 when there is none.
float GetBestTime(const Profile *profile, int level, FlightModel model);        // 0 when there is none.
float GetBestOfBoth(const Profile *profile, int level);
int CountMissionsWon(const Profile *profile);
int GetToday(void);
void CleanName(char *name);     // Keeps only characters that the font can draw.

#endif
