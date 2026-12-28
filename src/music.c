#include "music.h"

#include <math.h>
#include <stddef.h>

// While you choose and fly there is no beat and no tune to follow: a circle of
// long chords that melt into each other, a deep note under them, air, and a bell
// now and then. The end of a mission is the opposite, a tune with a rhythm: a
// fanfare for the one who writes a name, a dance for the score, and a slow march
// for a mission that was lost.
// Notes are MIDI numbers.

#define SAMPLE_TIME (1.0f / (float)AUDIO_RATE)
#define TWO_PI (2.0f * PI)
#define BELLS 6
#define NOTES 4

typedef struct Chord { int notes[NOTES], root; } Chord;

// A tune is made of tracks, and each track is a list of notes, one after another.
typedef enum Instrument { PLAY_BRASS, PLAY_HORN, PLAY_MALLET, PLAY_PLUCK, PLAY_BASS, PLAY_TIMPANI, PLAY_KICK, PLAY_CLAP, PLAY_SNARE, PLAY_HAT, PLAY_CYMBAL } Instrument;
typedef struct Note { unsigned char pitch, length; } Note;      // Pitch 0 is a rest. The length is in sixteenths.
typedef struct Track { Instrument instrument; const Note *notes; int count; float level, pan; } Track;

typedef struct Piece {
    const Chord *chords;
    int count;
    float seconds;                          // How long each chord stays.
    float pad, deep, air, bell;             // Mix levels.
    float brightness;                       // Of the chords, in Hz.
    float bellGap;                          // Average seconds between two bells.
    float entry;                            // Seconds until it is heard in full.
    float melt;                             // Seconds that one chord takes to become the next one.
    const Track *tracks;
    int trackCount;
    float pace;                             // Quarter notes per minute.
} Piece;

// "First Light": the menus. Wide chords in D.
static const Chord menuChords[] = { { { 50, 57, 61, 64 }, 38 }, { { 47, 54, 57, 62 }, 35 }, { { 43, 50, 59, 66 }, 31 }, { { 45, 52, 59, 62 }, 33 }, { { 50, 57, 64, 66 }, 38 }, { { 40, 52, 59, 67 }, 28 } };
// "High Air": the flight. Open and still, so that the engine tells the story.
static const Chord flightChords[] = { { { 45, 52, 59, 64 }, 33 }, { { 41, 52, 57, 60 }, 29 }, { { 48, 55, 59, 64 }, 36 }, { { 43, 50, 57, 62 }, 31 } };

// "Empty Runway": a mission that did not go well. In D minor, everything goes
// down: the trumpet, the horn, and the deep note, step by step from D to A.
static const Chord lostChords[] = {
    { { 50, 57, 62, 65 }, 38 }, { { 48, 57, 60, 64 }, 36 }, { { 50, 53, 58, 65 }, 34 }, { { 49, 52, 57, 64 }, 33 }, { { 50, 55, 58, 62 }, 31 }, { { 50, 53, 57, 62 }, 29 }, { { 52, 55, 58, 62 }, 28 }, { { 49, 52, 57, 64 }, 33 },
};
static const Note lostTrumpet[] = {
    { 74, 6 }, { 74, 2 }, { 77, 4 }, { 76, 4 },   { 76, 6 }, { 74, 2 }, { 72, 8 },   { 74, 6 }, { 72, 2 }, { 70, 8 },   { 69, 12 }, { 0, 4 },
    { 70, 6 }, { 70, 2 }, { 74, 4 }, { 72, 4 },   { 69, 6 }, { 67, 2 }, { 65, 8 },   { 67, 6 }, { 65, 2 }, { 64, 4 }, { 62, 4 },   { 61, 12 }, { 0, 4 },
};
static const Note lostHorn[] = {
    { 65, 8 }, { 62, 8 },   { 64, 8 }, { 60, 8 },   { 62, 8 }, { 58, 8 },   { 57, 8 }, { 61, 8 },   { 62, 8 }, { 58, 8 },   { 62, 8 }, { 57, 8 },   { 58, 8 }, { 55, 8 },   { 57, 8 }, { 55, 4 }, { 52, 4 },
};
static const Note lostTimpani[] = {
    { 38, 6 }, { 38, 2 }, { 38, 8 },   { 45, 6 }, { 45, 2 }, { 45, 8 },   { 38, 6 }, { 38, 2 }, { 38, 8 },   { 45, 6 }, { 45, 2 }, { 45, 4 }, { 45, 2 }, { 45, 2 },
    { 38, 6 }, { 38, 2 }, { 38, 8 },   { 38, 6 }, { 38, 2 }, { 38, 8 },   { 40, 6 }, { 40, 2 }, { 40, 8 },   { 45, 6 }, { 45, 2 }, { 45, 4 }, { 45, 2 }, { 45, 2 },
};
static const Note lostCymbal[] = { { 1, 128 } };
static const Track lostTracks[] = {
    { PLAY_BRASS, lostTrumpet, COUNT_OF(lostTrumpet), 0.115f, -0.15f }, { PLAY_HORN, lostHorn, COUNT_OF(lostHorn), 0.130f, 0.25f },
    { PLAY_TIMPANI, lostTimpani, COUNT_OF(lostTimpani), 0.190f, 0.00f }, { PLAY_CYMBAL, lostCymbal, COUNT_OF(lostCymbal), 0.045f, -0.20f },
};

// "Wheels Down": the end of a mission. Trumpets and drums in C for eight bars,
// and then eight quiet ones, because writing a name may take a while.
static const Chord finishChords[] = {
    { { 48, 55, 60, 64 }, 36 }, { { 48, 53, 57, 60 }, 29 }, { { 48, 52, 55, 60 }, 28 }, { { 47, 50, 55, 59 }, 31 }, { { 45, 52, 57, 60 }, 33 }, { { 48, 53, 57, 60 }, 29 }, { { 50, 55, 59, 62 }, 31 }, { { 48, 55, 60, 64 }, 36 },
    { { 48, 53, 57, 60 }, 29 }, { { 47, 50, 55, 59 }, 31 }, { { 47, 52, 55, 59 }, 28 }, { { 45, 52, 57, 60 }, 33 }, { { 48, 53, 57, 60 }, 29 }, { { 47, 50, 55, 59 }, 31 }, { { 48, 55, 60, 64 }, 36 }, { { 47, 50, 55, 59 }, 31 },
};
static const Note finishTrumpet[] = {
    { 72, 6 }, { 67, 2 }, { 72, 2 }, { 74, 2 }, { 76, 4 },   { 77, 6 }, { 76, 2 }, { 77, 4 }, { 81, 4 },   { 79, 8 }, { 76, 4 }, { 72, 4 },   { 74, 10 }, { 67, 2 }, { 69, 2 }, { 71, 2 },
    { 72, 6 }, { 71, 2 }, { 72, 2 }, { 74, 2 }, { 76, 4 },   { 77, 6 }, { 79, 2 }, { 81, 4 }, { 84, 4 },   { 83, 6 }, { 81, 2 }, { 79, 4 }, { 74, 4 },   { 84, 12 }, { 0, 4 },
    { 0, 96 }, { 0, 16 }, { 67, 4 }, { 67, 2 }, { 67, 2 }, { 71, 4 }, { 74, 4 },
};
static const Note finishSecond[] = {
    { 64, 6 }, { 64, 2 }, { 67, 2 }, { 67, 2 }, { 72, 4 },   { 72, 6 }, { 72, 2 }, { 72, 4 }, { 77, 4 },   { 76, 8 }, { 72, 4 }, { 67, 4 },   { 71, 10 }, { 62, 2 }, { 65, 2 }, { 67, 2 },
    { 69, 6 }, { 67, 2 }, { 69, 2 }, { 71, 2 }, { 72, 4 },   { 72, 6 }, { 72, 2 }, { 77, 4 }, { 81, 4 },   { 79, 6 }, { 74, 2 }, { 71, 4 }, { 71, 4 },   { 76, 12 }, { 0, 4 },
    { 0, 96 }, { 0, 16 }, { 59, 4 }, { 59, 2 }, { 59, 2 }, { 67, 4 }, { 71, 4 },
};
static const Note finishHorn[] = {
    { 48, 16 }, { 53, 16 }, { 52, 16 }, { 55, 16 }, { 57, 16 }, { 53, 16 }, { 55, 16 }, { 60, 12 }, { 0, 4 },
    { 65, 12 }, { 69, 4 }, { 67, 16 }, { 64, 12 }, { 67, 4 }, { 69, 16 }, { 69, 12 }, { 72, 4 }, { 71, 16 }, { 67, 28 }, { 0, 4 },
};
static const Note finishMallet[] = {
    { 0, 128 },
    { 65, 2 }, { 69, 2 }, { 72, 2 }, { 77, 2 }, { 81, 2 }, { 77, 2 }, { 72, 2 }, { 69, 2 },   { 67, 2 }, { 71, 2 }, { 74, 2 }, { 79, 2 }, { 83, 2 }, { 79, 2 }, { 74, 2 }, { 71, 2 },
    { 64, 2 }, { 67, 2 }, { 71, 2 }, { 76, 2 }, { 79, 2 }, { 76, 2 }, { 71, 2 }, { 67, 2 },   { 69, 2 }, { 72, 2 }, { 76, 2 }, { 81, 2 }, { 84, 2 }, { 81, 2 }, { 76, 2 }, { 72, 2 },
    { 65, 2 }, { 69, 2 }, { 72, 2 }, { 77, 2 }, { 81, 2 }, { 77, 2 }, { 72, 2 }, { 69, 2 },   { 67, 2 }, { 71, 2 }, { 74, 2 }, { 79, 2 }, { 83, 2 }, { 79, 2 }, { 74, 2 }, { 71, 2 },
    { 72, 2 }, { 76, 2 }, { 79, 2 }, { 84, 2 }, { 88, 2 }, { 84, 2 }, { 79, 2 }, { 76, 2 },   { 74, 2 }, { 79, 2 }, { 83, 2 }, { 86, 10 },
};
static const Note finishTimpani[] = {
    { 36, 6 }, { 36, 2 }, { 36, 8 },   { 41, 6 }, { 41, 2 }, { 41, 8 },   { 36, 6 }, { 36, 2 }, { 36, 8 },   { 43, 8 }, { 43, 2 }, { 43, 2 }, { 43, 1 }, { 43, 1 }, { 43, 1 }, { 43, 1 },
    { 45, 6 }, { 45, 2 }, { 45, 8 },   { 41, 6 }, { 41, 2 }, { 41, 8 },   { 43, 4 }, { 43, 4 }, { 43, 2 }, { 43, 2 }, { 43, 1 }, { 43, 1 }, { 43, 1 }, { 43, 1 },   { 36, 6 }, { 36, 2 }, { 36, 8 },
    { 0, 96 }, { 0, 16 }, { 43, 4 }, { 43, 4 }, { 43, 1 }, { 43, 1 }, { 43, 1 }, { 43, 1 }, { 43, 1 }, { 43, 1 }, { 43, 1 }, { 43, 1 },
};
#define MARCH { 1, 4 }, { 1, 1 }, { 1, 1 }, { 1, 2 }, { 1, 4 }, { 1, 2 }, { 1, 2 }
static const Note finishSnare[] = { MARCH, MARCH, MARCH, MARCH, MARCH, MARCH, MARCH, { 1, 4 }, { 0, 12 }, { 0, 112 }, MARCH };
static const Note finishCymbal[] = { { 1, 64 }, { 1, 48 }, { 1, 16 }, { 0, 128 } };
static const Track finishTracks[] = {
    { PLAY_BRASS, finishTrumpet, COUNT_OF(finishTrumpet), 0.150f, -0.20f }, { PLAY_BRASS, finishSecond, COUNT_OF(finishSecond), 0.105f, 0.30f }, { PLAY_HORN, finishHorn, COUNT_OF(finishHorn), 0.120f, 0.10f },
    { PLAY_MALLET, finishMallet, COUNT_OF(finishMallet), 0.130f, -0.35f }, { PLAY_TIMPANI, finishTimpani, COUNT_OF(finishTimpani), 0.170f, 0.15f }, { PLAY_SNARE, finishSnare, COUNT_OF(finishSnare), 0.080f, 0.20f },
    { PLAY_CYMBAL, finishCymbal, COUNT_OF(finishCymbal), 0.075f, -0.25f },
};

// "Drinks at the Aeroclub": the score. A cheerful dance in G that moves the feet.
static const Chord scoreChords[] = {
    { { 50, 55, 59, 62 }, 31 }, { { 50, 54, 57, 62 }, 26 }, { { 52, 55, 59, 64 }, 28 }, { { 48, 55, 60, 64 }, 36 }, { { 50, 55, 59, 62 }, 31 }, { { 50, 54, 57, 62 }, 26 }, { { 48, 55, 60, 64 }, 36 }, { { 50, 54, 57, 62 }, 26 },
    { { 48, 55, 60, 64 }, 36 }, { { 50, 54, 57, 62 }, 26 }, { { 50, 54, 59, 62 }, 35 }, { { 52, 55, 59, 64 }, 28 }, { { 48, 55, 60, 64 }, 36 }, { { 50, 54, 57, 62 }, 26 }, { { 50, 55, 59, 62 }, 31 }, { { 50, 54, 57, 62 }, 26 },
};
static const Note scoreLead[] = {
    { 71, 2 }, { 74, 2 }, { 79, 2 }, { 74, 2 }, { 83, 4 }, { 81, 2 }, { 79, 2 },   { 81, 4 }, { 78, 2 }, { 74, 4 }, { 76, 2 }, { 78, 4 },
    { 79, 2 }, { 76, 2 }, { 79, 2 }, { 83, 4 }, { 81, 2 }, { 79, 4 },   { 76, 2 }, { 79, 2 }, { 84, 4 }, { 83, 2 }, { 81, 2 }, { 79, 4 },
    { 74, 2 }, { 79, 2 }, { 83, 2 }, { 86, 4 }, { 83, 2 }, { 81, 2 }, { 79, 2 },   { 78, 2 }, { 81, 2 }, { 86, 4 }, { 84, 2 }, { 83, 2 }, { 81, 4 },
    { 79, 2 }, { 81, 2 }, { 83, 2 }, { 84, 2 }, { 86, 4 }, { 84, 2 }, { 83, 2 },   { 81, 4 }, { 83, 2 }, { 81, 2 }, { 78, 4 }, { 74, 4 },
    { 0, 112 }, { 74, 2 }, { 76, 2 }, { 78, 2 }, { 79, 2 }, { 81, 2 }, { 83, 2 }, { 84, 2 }, { 86, 2 },
};
static const Note scoreBrass[] = {      // Answers in the second half.
    { 0, 128 },
    { 76, 6 }, { 79, 6 }, { 76, 4 },   { 78, 6 }, { 81, 6 }, { 78, 4 },   { 78, 6 }, { 83, 6 }, { 81, 4 },   { 79, 12 }, { 0, 4 },
    { 76, 6 }, { 79, 6 }, { 84, 4 },   { 83, 6 }, { 81, 6 }, { 78, 4 },   { 79, 12 }, { 0, 4 },   { 0, 16 },
};
#define ARPEGGIO(a, b, c, d) { a, 1 }, { b, 1 }, { c, 1 }, { d, 1 }, { c, 1 }, { b, 1 }, { c, 1 }, { d, 1 }, { a, 1 }, { b, 1 }, { c, 1 }, { d, 1 }, { c, 1 }, { b, 1 }, { c, 1 }, { b, 1 }
static const Note scorePluck[] = {
    ARPEGGIO(67, 71, 74, 79), ARPEGGIO(66, 69, 74, 78), ARPEGGIO(64, 67, 71, 76), ARPEGGIO(64, 67, 72, 76), ARPEGGIO(67, 71, 74, 79), ARPEGGIO(66, 69, 74, 78), ARPEGGIO(64, 67, 72, 76), ARPEGGIO(66, 69, 74, 78),
    ARPEGGIO(64, 67, 72, 76), ARPEGGIO(66, 69, 74, 78), ARPEGGIO(66, 71, 74, 78), ARPEGGIO(67, 71, 76, 79), ARPEGGIO(64, 67, 72, 76), ARPEGGIO(66, 69, 74, 78), ARPEGGIO(67, 71, 74, 79), ARPEGGIO(66, 69, 74, 78),
};
#define BOUNCE(low) { low, 3 }, { low, 3 }, { (low) + 12, 2 }, { low, 3 }, { low, 1 }, { (low) + 12, 2 }, { (low) + 7, 2 }
static const Note scoreBass[] = {
    BOUNCE(43), BOUNCE(38), BOUNCE(40), BOUNCE(36), BOUNCE(43), BOUNCE(38), BOUNCE(36), BOUNCE(38), BOUNCE(36), BOUNCE(38), BOUNCE(47), BOUNCE(40), BOUNCE(36), BOUNCE(38), BOUNCE(43), BOUNCE(38),
};
static const Note scoreKick[] = { { 1, 4 } }, scoreClap[] = { { 0, 4 }, { 1, 4 } }, scoreHat[] = { { 0, 2 }, { 1, 1 }, { 1, 1 } }, scoreCymbal[] = { { 1, 128 } };
static const Track scoreTracks[] = {
    { PLAY_MALLET, scoreLead, COUNT_OF(scoreLead), 0.200f, 0.10f }, { PLAY_BRASS, scoreBrass, COUNT_OF(scoreBrass), 0.095f, -0.25f }, { PLAY_PLUCK, scorePluck, COUNT_OF(scorePluck), 0.062f, 0.45f },
    { PLAY_BASS, scoreBass, COUNT_OF(scoreBass), 0.155f, 0.00f }, { PLAY_KICK, scoreKick, COUNT_OF(scoreKick), 0.230f, 0.00f }, { PLAY_CLAP, scoreClap, COUNT_OF(scoreClap), 0.130f, -0.10f },
    { PLAY_HAT, scoreHat, COUNT_OF(scoreHat), 0.055f, 0.35f }, { PLAY_CYMBAL, scoreCymbal, COUNT_OF(scoreCymbal), 0.055f, -0.30f },
};

#define BAR(pace) (240.0f / (pace))
static const Piece pieces[MUSIC_COUNT] = {
    [MUSIC_NONE] = { .entry = 3.6f },
    [MUSIC_MENU] = { menuChords, COUNT_OF(menuChords), 9.0f, 0.105f, 0.120f, 0.030f, 0.050f, 620.0f, 2.8f, 3.5f, 4.5f, NULL, 0, 0.0f },
    [MUSIC_FLIGHT] = { flightChords, COUNT_OF(flightChords), 13.0f, 0.044f, 0.040f, 0.010f, 0.022f, 480.0f, 7.0f, 3.5f, 4.5f, NULL, 0, 0.0f },
    // The player may spend only a few seconds in the next screens, so their music comes in at once.
    [MUSIC_FINISH] = { finishChords, COUNT_OF(finishChords), BAR(108.0f), 0.050f, 0.060f, 0.004f, 0.0f, 900.0f, 1.0f, 0.12f, 0.35f, finishTracks, COUNT_OF(finishTracks), 108.0f },
    [MUSIC_SCORE] = { scoreChords, COUNT_OF(scoreChords), BAR(122.0f), 0.046f, 0.030f, 0.003f, 0.0f, 1100.0f, 1.0f, 0.12f, 0.20f, scoreTracks, COUNT_OF(scoreTracks), 122.0f },
    [MUSIC_LOST] = { lostChords, COUNT_OF(lostChords), BAR(66.0f), 0.075f, 0.110f, 0.008f, 0.0f, 620.0f, 1.0f, 0.12f, 0.60f, lostTracks, COUNT_OF(lostTracks), 66.0f },
};

typedef struct Layer { float phase[NOTES][2], step[NOTES], level; } Layer;
typedef struct Bell { float phase, step, age, level, pan; } Bell;

static MusicId current;
static float fade, chordTime, sway;
static int chordIndex;
static Layer layers[2];                     // The chord that sounds and the one that leaves.
static int newest;
static float padFilter[2][2], airFilter[2][2];
static float deepPhase, deepStep, deepWanted;
static Bell bells[BELLS];
static int nextBell;
static float bellWait;
static uint32_t randomState = 991U;

#define MAX_TRACKS 8
#define PLAYERS 24
typedef struct Player { Instrument instrument; float phase[2], step, age, seconds, level, pan, body, spark, bodyFade, sparkFade, filter[2]; } Player;
static Player players[PLAYERS];
static int nextPlayer, trackNote[MAX_TRACKS], trackWait[MAX_TRACKS];
static float tickTime;                      // Until the next sixteenth.

static float NoteStep(int note) { return 440.0f * powf(2.0f, (float)(note - 69) / 12.0f) * SAMPLE_TIME; }
static float WrapPhase(float phase) { return phase >= 1.0f ? phase - 1.0f : phase; }

static float Random(void) {
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return (float)(randomState & 0xffffU) / 65536.0f;
}

// A sawtooth without the harsh ringing of a naive one.
static float Saw(float phase, float step) {
    float value = 2.0f * phase - 1.0f;
    if (phase < step) { float t = phase / step; value -= t + t - t * t - 1.0f; }
    else if (phase > 1.0f - step) { float t = (phase - 1.0f) / step; value -= t * t + t + t + 1.0f; }
    return value;
}

static void StartChord(const Piece *piece) {
    const Chord *chord = &piece->chords[chordIndex % piece->count];
    newest = 1 - newest;
    for (int i = 0; i < NOTES; i++) layers[newest].step[i] = NoteStep(chord->notes[i]);
    deepWanted = NoteStep(chord->root);
    chordTime = 0.0f;
}

static void StartBell(const Piece *piece) {
    const Chord *chord = &piece->chords[chordIndex % piece->count];
    int note = chord->notes[(int)(Random() * (float)NOTES)] + (Random() < 0.35f ? 24 : 12);
    bells[nextBell] = (Bell){ .step = NoteStep(note), .level = piece->bell * (0.45f + 0.55f * Random()), .pan = Random() * 1.6f - 0.8f };
    nextBell = (nextBell + 1) % BELLS;
    bellWait = piece->bellGap * (0.4f + 1.2f * Random());
}

// --- Tunes -----------------------------------------------------------------

// How long the body and the attack of each instrument take to fade, in seconds. The body of a held one waits for the end of its note.
static const struct { float body, spark; bool held; } sounds[] = {
    [PLAY_BRASS] = { 0.09f, 0.16f, true }, [PLAY_HORN] = { 0.22f, 0.40f, true }, [PLAY_MALLET] = { 0.42f, 0.05f, false }, [PLAY_PLUCK] = { 0.13f, 0.03f, false }, [PLAY_BASS] = { 0.05f, 0.10f, true },
    [PLAY_TIMPANI] = { 0.38f, 0.03f, false }, [PLAY_KICK] = { 0.11f, 0.018f, false }, [PLAY_CLAP] = { 0.075f, 0.010f, false }, [PLAY_SNARE] = { 0.055f, 0.03f, false }, [PLAY_HAT] = { 0.022f, 0.01f, false }, [PLAY_CYMBAL] = { 0.75f, 0.10f, false },
};

static void StartNote(const Track *track, Note note, float sixteenth) {
    players[nextPlayer] = (Player){
        .instrument = track->instrument, .step = NoteStep(note.pitch), .seconds = (float)note.length * sixteenth * 0.92f, .pan = track->pan, .body = 1.0f, .spark = 1.0f,
        .level = track->level * (0.92f + 0.08f * Random()), .bodyFade = expf(-SAMPLE_TIME / sounds[track->instrument].body), .sparkFade = expf(-SAMPLE_TIME / sounds[track->instrument].spark),
    };
    nextPlayer = (nextPlayer + 1) % PLAYERS;
}

static void StartTicks(const Piece *piece) {
    float sixteenth = 15.0f / piece->pace;
    tickTime -= SAMPLE_TIME;
    if (tickTime > 0.0f) return;
    tickTime += sixteenth;
    for (int i = 0; i < piece->trackCount; i++) {
        const Track *track = &piece->tracks[i];
        if (--trackWait[i] > 0) continue;
        Note note = track->notes[trackNote[i]];
        trackNote[i] = (trackNote[i] + 1) % track->count;
        trackWait[i] = note.length;
        if (note.pitch > 0) StartNote(track, note, sixteenth);
    }
}

static float PlayNote(Player *p, float noise) {
    p->age += SAMPLE_TIME;
    if (!sounds[p->instrument].held || p->age > p->seconds) p->body *= p->bodyFade;
    p->spark *= p->sparkFade;
    if (p->body < 0.0008f) { p->level = 0.0f; return 0.0f; }
    float value = 0.0f, rise = fminf(p->age * 90.0f, 1.0f);
    switch (p->instrument) {
        case PLAY_BRASS: case PLAY_HORN: {
            // Two waves out of tune through a filter that opens with the breath, and a slow vibrato on long notes.
            float bend = 1.0f + 0.0035f * sinf(p->age * 33.0f) * Saturate(p->age * 2.0f - 0.4f);
            p->phase[0] = WrapPhase(p->phase[0] + p->step * bend * 0.9985f);
            p->phase[1] = WrapPhase(p->phase[1] + p->step * bend * 1.0015f);
            float open = p->step * (p->instrument == PLAY_BRASS ? 34.0f + 44.0f * p->spark : 10.0f + 9.0f * p->spark);
            float k = fminf(open, 0.9f), wave = Saw(p->phase[0], p->step) + Saw(p->phase[1], p->step);
            p->filter[0] += (wave - p->filter[0]) * k;
            p->filter[1] += (p->filter[0] - p->filter[1]) * k;
            value = p->filter[1] * fminf(p->age * (p->instrument == PLAY_BRASS ? 55.0f : 18.0f), 1.0f) * (0.80f + 0.35f * p->spark);
        } break;
        case PLAY_MALLET: case PLAY_PLUCK: {
            p->phase[0] = WrapPhase(p->phase[0] + p->step);
            float angle = p->phase[0] * TWO_PI;
            value = sinf(angle + (p->instrument == PLAY_MALLET ? 1.6f : 2.4f) * p->spark * sinf(angle * 4.0f)) + 0.22f * p->body * sinf(angle * 2.0f);
            value *= rise;
        } break;
        case PLAY_BASS: {
            p->phase[0] = WrapPhase(p->phase[0] + p->step);
            p->filter[0] += (Saw(p->phase[0], p->step) - p->filter[0]) * fminf(p->step * (8.0f + 26.0f * p->spark), 0.9f);
            value = (p->filter[0] + 0.8f * sinf(p->phase[0] * TWO_PI)) * rise;
        } break;
        case PLAY_TIMPANI: {
            p->phase[0] = WrapPhase(p->phase[0] + p->step * (1.0f + 0.10f * p->spark));
            float angle = p->phase[0] * TWO_PI;
            value = (sinf(angle) + 0.45f * p->body * sinf(angle * 1.504f + p->age) + 0.5f * p->spark * noise) * rise;
        } break;
        case PLAY_KICK: {
            p->phase[0] = WrapPhase(p->phase[0] + (48.0f + 150.0f * p->spark) * SAMPLE_TIME);
            value = sinf(p->phase[0] * TWO_PI) + 0.12f * p->spark * noise;
        } break;
        case PLAY_CLAP: case PLAY_SNARE: case PLAY_HAT: case PLAY_CYMBAL: {
            static const float low[4] = { 0.10f, 0.06f, 0.65f, 0.45f }, high[4] = { 0.30f, 0.45f, 1.00f, 0.95f };
            int kind = p->instrument == PLAY_CLAP ? 0 : p->instrument == PLAY_SNARE ? 1 : p->instrument == PLAY_HAT ? 2 : 3;
            p->filter[0] += (noise - p->filter[0]) * high[kind];
            p->filter[1] += (p->filter[0] - p->filter[1]) * low[kind];
            value = (p->filter[0] - p->filter[1]) * (p->instrument == PLAY_CYMBAL ? 0.5f + 0.5f * Saturate(p->age * 30.0f) : 1.0f);
        } break;
        default: break;
    }
    return value * p->body * p->level;
}

static void MixTune(const Piece *piece, float gain, float noise, float near[2], float room[2]) {
    StartTicks(piece);
    for (int i = 0; i < PLAYERS; i++) {
        Player *p = &players[i];
        if (p->level <= 0.0f) continue;
        float tone = PlayNote(p, noise) * gain;
        bool dry = p->instrument == PLAY_KICK || p->instrument == PLAY_BASS;
        for (int side = 0; side < 2; side++) {
            float share = 0.5f + (side == 0 ? -0.5f : 0.5f) * p->pan;
            near[side] += tone * share * 1.3f;
            if (!dry) room[side] += tone * share * 0.55f;
        }
    }
}

static bool ChangePiece(MusicId wanted) {
    if (wanted == current) {
        if (current == MUSIC_NONE) return false;
        fade = fminf(fade + SAMPLE_TIME / pieces[current].entry, 1.0f);
        return true;
    }
    fade -= SAMPLE_TIME / ClampF(pieces[wanted].entry * 0.5f, 0.12f, 1.8f);
    if (fade > 0.0f && current != MUSIC_NONE) return true;
    current = wanted;
    fade = 0.0f;
    chordIndex = 0;
    layers[0].level = layers[1].level = 0.0f;
    for (int i = 0; i < BELLS; i++) bells[i].level = 0.0f;
    for (int i = 0; i < PLAYERS; i++) players[i].level = 0.0f;
    for (int i = 0; i < MAX_TRACKS; i++) trackNote[i] = trackWait[i] = 0;
    tickTime = 0.0f;
    if (current == MUSIC_NONE) return false;
    StartChord(&pieces[current]);
    layers[newest].level = 1.0f;            // The piece fades in as a whole, so its first chord does not wait.
    deepStep = deepWanted;
    bellWait = pieces[current].entry * 0.6f;
    return true;
}

void MixMusic(MusicId wanted, float near[2], float room[2]) {
    if (!ChangePiece(wanted) || current == MUSIC_NONE) return;
    const Piece *piece = &pieces[current];
    chordTime += SAMPLE_TIME;
    if (chordTime >= piece->seconds) {
        chordIndex = (chordIndex + 1) % piece->count;
        StartChord(piece);
    }

    // Chords: two slightly detuned waves per note, one toward each ear.
    sway = WrapPhase(sway + 0.043f * SAMPLE_TIME);
    float breath = sinf(sway * TWO_PI), pad[2] = { 0.0f, 0.0f };
    for (int k = 0; k < 2; k++) {
        Layer *layer = &layers[k];
        layer->level = ClampF(layer->level + (k == newest ? 1.0f : -1.0f) * SAMPLE_TIME / piece->melt, 0.0f, 1.0f);
        if (layer->level <= 0.0f) continue;
        float level = layer->level * (2.0f - layer->level);     // Together they stay equally loud.
        for (int i = 0; i < NOTES; i++) {
            layer->phase[i][0] = WrapPhase(layer->phase[i][0] + layer->step[i] * 0.9982f);
            layer->phase[i][1] = WrapPhase(layer->phase[i][1] + layer->step[i] * 1.0019f);
            pad[0] += Saw(layer->phase[i][0], layer->step[i]) * level;
            pad[1] += Saw(layer->phase[i][1], layer->step[i]) * level;
        }
    }
    float noise = Random() * 2.0f - 1.0f, k = piece->brightness * (1.0f + 0.35f * breath) * TWO_PI * SAMPLE_TIME;
    float gain = fade * fade * (3.0f - 2.0f * fade);
    deepStep += (deepWanted - deepStep) * 0.00002f;
    deepPhase = WrapPhase(deepPhase + deepStep);
    float deep = sinf(deepPhase * TWO_PI) * piece->deep * (0.75f + 0.25f * breath) * gain;
    for (int side = 0; side < 2; side++) {
        padFilter[side][0] += (pad[side] - padFilter[side][0]) * k;
        padFilter[side][1] += (padFilter[side][0] - padFilter[side][1]) * k;
        // Air: noise that opens and closes like wind far away.
        float shape = 0.5f + (side == 0 ? 0.5f : -0.5f) * breath, open = (300.0f + 900.0f * shape) * TWO_PI * SAMPLE_TIME;
        airFilter[side][0] += (noise - airFilter[side][0]) * open;
        airFilter[side][1] += (airFilter[side][0] - airFilter[side][1]) * 0.02f;
        float air = (airFilter[side][0] - airFilter[side][1]) * piece->air * (0.4f + 0.6f * shape);
        float sound = (padFilter[side][1] * piece->pad + air) * gain;
        near[side] += sound * 0.75f + deep;
        room[side] += sound * 0.55f;
    }

    if (piece->trackCount > 0) MixTune(piece, gain, noise, near, room);
    bellWait -= SAMPLE_TIME;
    if (piece->bell > 0.0f && bellWait <= 0.0f) StartBell(piece);
    for (int i = 0; i < BELLS; i++) {
        Bell *b = &bells[i];
        if (b->level <= 0.0f) continue;
        b->phase = WrapPhase(b->phase + b->step);
        b->age += SAMPLE_TIME;
        float envelope = fminf(b->age * 40.0f, 1.0f) * expf(-b->age * 1.5f);
        if (b->age > 5.0f) { b->level = 0.0f; continue; }
        float angle = b->phase * TWO_PI, tone = sinf(angle + 0.8f * expf(-b->age * 3.0f) * sinf(angle * 2.0f)) * envelope * b->level * gain;
        near[0] += tone * (0.5f - 0.5f * b->pan) * 0.5f;
        near[1] += tone * (0.5f + 0.5f * b->pan) * 0.5f;
        room[0] += tone * (0.5f - 0.3f * b->pan);
        room[1] += tone * (0.5f + 0.3f * b->pan);
    }
}
