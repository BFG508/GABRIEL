#include "music.h"

#include <math.h>

// There is no beat and no tune to follow. A piece is a circle of long chords that
// melt into each other, a deep note under them, air, and a bell now and then.
// Notes are MIDI numbers.

#define SAMPLE_TIME (1.0f / (float)AUDIO_RATE)
#define TWO_PI (2.0f * PI)
#define BELLS 6
#define NOTES 4

typedef struct Chord { int notes[NOTES], root; } Chord;

typedef struct Piece {
    const Chord *chords;
    int count;
    float seconds;                          // How long each chord stays.
    float pad, deep, air, bell;             // Mix levels.
    float brightness;                       // Of the chords, in Hz.
    float bellGap;                          // Average seconds between two bells.
    float entry;                            // Seconds until it is heard in full.
} Piece;

// "First Light": the menus. Wide chords in D.
static const Chord menuChords[] = { { { 50, 57, 61, 64 }, 38 }, { { 47, 54, 57, 62 }, 35 }, { { 43, 50, 59, 66 }, 31 }, { { 45, 52, 59, 62 }, 33 }, { { 50, 57, 64, 66 }, 38 }, { { 40, 52, 59, 67 }, 28 } };
// "High Air": the flight. Open and still, so that the engine tells the story.
static const Chord flightChords[] = { { { 45, 52, 59, 64 }, 33 }, { { 41, 52, 57, 60 }, 29 }, { { 48, 55, 59, 64 }, 36 }, { { 43, 50, 57, 62 }, 31 } };
// "Safe Landing": the results. Warm and settled, in G.
static const Chord resultChords[] = { { { 43, 55, 59, 66 }, 31 }, { { 48, 55, 59, 64 }, 36 }, { { 52, 55, 62, 66 }, 28 }, { { 50, 54, 57, 64 }, 26 } };

static const Piece pieces[MUSIC_COUNT] = {
    [MUSIC_NONE] = { .entry = 3.6f },
    [MUSIC_MENU] = { menuChords, COUNT_OF(menuChords), 9.0f, 0.105f, 0.120f, 0.030f, 0.050f, 620.0f, 2.8f, 3.5f },
    [MUSIC_FLIGHT] = { flightChords, COUNT_OF(flightChords), 13.0f, 0.044f, 0.040f, 0.010f, 0.022f, 480.0f, 7.0f, 3.5f },
    // The player may spend only a few seconds in these screens, so this one comes in at once.
    [MUSIC_RESULTS] = { resultChords, COUNT_OF(resultChords), 6.0f, 0.130f, 0.120f, 0.022f, 0.075f, 900.0f, 1.2f, 0.8f },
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

static bool ChangePiece(MusicId wanted) {
    if (wanted == current) {
        if (current == MUSIC_NONE) return false;
        fade = fminf(fade + SAMPLE_TIME / pieces[current].entry, 1.0f);
        return true;
    }
    fade -= SAMPLE_TIME / fminf(pieces[wanted].entry * 0.5f, 1.8f);
    if (fade > 0.0f && current != MUSIC_NONE) return true;
    current = wanted;
    fade = 0.0f;
    chordIndex = 0;
    layers[0].level = layers[1].level = 0.0f;
    for (int i = 0; i < BELLS; i++) bells[i].level = 0.0f;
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
        layer->level = ClampF(layer->level + (k == newest ? 1.0f : -1.0f) * SAMPLE_TIME / 4.5f, 0.0f, 1.0f);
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

    bellWait -= SAMPLE_TIME;
    if (bellWait <= 0.0f) StartBell(piece);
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
