#include "audio.h"

#include <math.h>
#include <string.h>

#include "music.h"

#define VOICES 12
#define TWO_PI (2.0f * PI)
#define SAMPLE_TIME (1.0f / (float)AUDIO_RATE)

// --- State shared with the audio thread ------------------------------------
// The game writes plain values and the audio thread smooths them, so a late
// update is never audible.

typedef struct FlightSound {
    volatile int engine;            // EngineKind, or -1 for silence.
    volatile float speed, pitch;    // How fast the engine turns, and its size.
    volatile float power, wind, stall, roll, muffle, rush;
    volatile int blades;
} FlightSound;

typedef struct Voice { SoundId id; float time; bool active; float phase, phase2, filter; } Voice;

static AudioStream stream;
static bool started;
static FlightSound target = { .engine = -1 };
static volatile float rainTarget, windTarget;
static volatile float musicVolume = 0.7f, effectsVolume = 0.8f, engineVolume = 0.7f;
static volatile int wantedMusic;
static volatile bool isPaused;
static volatile unsigned queueHead;
static volatile int queue[16];
static unsigned queueTail;
static Voice voices[VOICES];
static uint32_t noiseState = 77U;

static float Noise(void) {
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return (float)(noiseState & 0xffffU) / 32768.0f - 1.0f;
}

static float Advance(float *phase, float frequency) {
    *phase += frequency * SAMPLE_TIME;
    if (*phase >= 1.0f) *phase -= floorf(*phase);
    return *phase;
}

static float LowPass(float *state, float input, float cutoff) {
    float k = 1.0f - expf(-TWO_PI * cutoff * SAMPLE_TIME);
    *state += (input - *state) * k;
    return *state;
}

// --- Aircraft --------------------------------------------------------------

static float MixFlight(void) {
    static float gain, speed, pitch = 1.0f, power, wind, stall, roll, muffle, rush;
    static float cycle, prop, whine, whine2, horn, slap;
    static float low1, low2, low3, wind1, wind2, tire, out1, rush1, rush2;
    static int engine = ENGINE_PISTON;
    const float ease = 0.0004f;
    bool silent = target.engine < 0 || target.engine != engine;
    gain += ((silent ? 0.0f : 1.0f) - gain) * ease * 2.0f;
    if (silent && gain < 0.002f && target.engine >= 0) {        // Switch engines only while nothing sounds.
        engine = target.engine;
        speed = target.speed;
        pitch = target.pitch;
    }
    if (gain < 0.0005f) return 0.0f;
    speed += (target.speed - speed) * ease;
    pitch += (target.pitch - pitch) * ease;
    power += (target.power - power) * ease;
    wind += (target.wind - wind) * ease;
    stall += (target.stall - stall) * ease * 4.0f;
    roll += (target.roll - roll) * ease * 3.0f;
    rush += (target.rush - rush) * ease * 1.5f;
    muffle += (target.muffle - muffle) * ease * 3.0f;

    float noise = Noise(), sound = 0.0f;
    if (engine == ENGINE_PISTON) {
        // Each cylinder fires with a slightly different strength.
        static const float strengths[6] = { 1.0f, 0.86f, 0.95f, 0.80f, 1.04f, 0.90f };
        float turn = Advance(&cycle, (7.0f + 14.0f * speed) * pitch) * 6.0f;
        int cylinder = (int)turn % 6;
        float t = turn - floorf(turn);
        float pulse = strengths[cylinder] * (expf(-t * 7.0f) * sinf(t * 17.0f) + 0.25f * expf(-t * 18.0f) * noise);
        float blade = Advance(&prop, (14.0f + 28.0f * speed) * pitch * (float)target.blades * 0.5f);
        float chop = sinf(blade * TWO_PI) + 0.45f * sinf(blade * 2.0f * TWO_PI) + 0.2f * sinf(blade * 3.0f * TWO_PI);
        sound = pulse * (0.45f + 0.45f * power) + chop * (0.05f + 0.13f * speed) + LowPass(&low1, noise, 700.0f) * 0.30f * speed * (0.8f + 0.2f * chop);
    } else if (engine == ENGINE_JET) {
        float rumble = LowPass(&low1, noise, 140.0f + 260.0f * power) * 2.6f;
        float roar = LowPass(&low2, noise, 900.0f + 1500.0f * power);
        float burner = SmoothStep(0.78f, 1.0f, power);
        float crackle = LowPass(&low3, noise * fabsf(noise), 420.0f) * burner * 2.6f;
        float a = sinf(Advance(&whine, (900.0f + 1900.0f * speed) * pitch) * TWO_PI), b = sinf(Advance(&whine2, (1370.0f + 2850.0f * speed) * pitch) * TWO_PI);
        sound = rumble * (0.35f + 0.75f * power) + roar * (0.14f + 0.40f * power) + crackle + (a * 0.028f + b * 0.016f) * (1.0f - 0.5f * power);
        sound *= 1.0f - 0.52f * power;          // Jets are loud, but the music must survive.
    } else {
        // The slap of every blade opens a filter over wide noise.
        float beat = Advance(&slap, (13.0f + 8.0f * speed) * pitch);
        float hit = expf(-beat * 6.0f);
        float thump = sinf(beat * TWO_PI * 2.5f) * expf(-beat * 5.0f);
        float air = LowPass(&low1, noise, 260.0f + 1500.0f * hit);
        float a = sinf(Advance(&whine, (1500.0f + 700.0f * speed) * pitch) * TWO_PI), tail = Advance(&prop, 92.0f * pitch);
        sound = thump * (0.34f + 0.30f * power) * speed + air * (0.20f + 0.85f * hit) * speed + a * 0.022f + (tail * 2.0f - 1.0f) * 0.022f + LowPass(&low2, noise, 180.0f) * 0.6f * power;
    }
    LowPass(&out1, sound, 400.0f + 9000.0f * (1.0f - muffle));
    sound = Lerp(sound, out1 * 1.15f, Saturate(muffle * 1.5f));

    float hiss = LowPass(&wind1, noise, 300.0f + 1800.0f * wind);
    float body = hiss - LowPass(&wind2, hiss, 120.0f);
    sound += body * wind * 1.1f;
    sound += LowPass(&tire, noise, 90.0f) * roll * 2.4f;
    // The ground throws the noise back when it flies past.
    float echo = LowPass(&rush1, noise, 850.0f);
    sound += (echo - LowPass(&rush2, echo, 160.0f)) * rush * 0.9f;
    if (stall > 0.01f) {
        float reed = Advance(&horn, 412.0f);
        sound += ((reed < 0.32f ? 1.0f : -0.45f) * 0.10f + sinf(reed * TWO_PI * 3.0f) * 0.04f) * stall;
    }
    return sound * gain;
}

// --- Weather ---------------------------------------------------------------

static void MixWeather(float out[2]) {
    static float rain, wind, wander, wanderGoal, drops[2], body[2], gusts[2], deep[2];
    static int wait;
    rain += (rainTarget - rain) * 0.00008f;
    wind += (windTarget - wind) * 0.00008f;
    if (rain < 0.001f && wind < 0.001f) return;
    if (--wait <= 0) {                      // Gusts come and go without a pattern.
        wanderGoal = 0.5f + 0.5f * Noise();
        wait = AUDIO_RATE / 2 + (int)((0.5f + 0.5f * Noise()) * 2.0f * (float)AUDIO_RATE);
    }
    wander += (wanderGoal - wander) * 0.00003f;
    for (int side = 0; side < 2; side++) {
        float noise = Noise(), low = LowPass(&body[side], noise, 1300.0f);
        float drop = noise > 0.9994f ? 1.0f : 0.0f;
        out[side] += ((noise - low) * 0.030f + low * 0.055f + LowPass(&drops[side], drop, 3200.0f) * 0.9f) * rain;
        float air = LowPass(&gusts[side], noise, 180.0f + 900.0f * wander * wander);
        out[side] += (air - LowPass(&deep[side], air, 70.0f)) * wind * (0.10f + 0.50f * wander);
    }
}

// --- Room ------------------------------------------------------------------
// A soft echo that gives the bells and the crashes a place to sound in.

#define COMBS 4
#define ROOM_SIZE 1700

static void MixRoom(const float in[2], float out[2]) {
    static const int combs[COMBS] = { 1557, 1617, 1491, 1422 }, passes[2] = { 225, 556 };
    static float lines[2][COMBS][ROOM_SIZE], tones[2][COMBS], spread[2][2][ROOM_SIZE];
    static int at[2][COMBS], spreadAt[2][2];
    for (int side = 0; side < 2; side++) {
        float sum = 0.0f;
        for (int c = 0; c < COMBS; c++) {
            int length = combs[c] + side * 23, *i = &at[side][c];
            float value = lines[side][c][*i];
            tones[side][c] += (value - tones[side][c]) * 0.55f;
            lines[side][c][*i] = in[side] + tones[side][c] * 0.87f + 1.0e-9f;
            *i = (*i + 1) % length;
            sum += value;
        }
        for (int p = 0; p < 2; p++) {
            int length = passes[p] + side * 23, *i = &spreadAt[side][p];
            float value = spread[side][p][*i];
            spread[side][p][*i] = sum + value * 0.5f;
            sum = value - sum * 0.5f;
            *i = (*i + 1) % length;
        }
        out[side] += sum * 0.22f;
    }
}

// --- One-shot sounds -------------------------------------------------------

static float Tone(float frequency, float time, float decay) { return sinf(TWO_PI * frequency * time) * expf(-time * decay); }

static float Bell(float frequency, float time, float decay) {
    return Tone(frequency, time, decay) + 0.35f * Tone(frequency * 2.76f, time, decay * 1.9f) + 0.18f * Tone(frequency * 5.4f, time, decay * 3.2f);
}

static float Attack(float time, float length) { return time < length ? time / length : 1.0f; }

static float PlayVoice(Voice *voice) {
    float t = voice->time, sound = 0.0f, length = 0.3f;
    voice->time += SAMPLE_TIME;
    switch (voice->id) {
        case SOUND_MOVE: length = 0.08f; sound = Tone(1150.0f, t, 70.0f) * 0.16f; break;
        case SOUND_CONFIRM: length = 0.45f; sound = (Bell(784.0f, t, 14.0f) + (t > 0.06f ? Bell(1174.7f, t - 0.06f, 12.0f) : 0.0f)) * 0.15f; break;
        case SOUND_BACK: length = 0.35f; sound = (Bell(659.3f, t, 18.0f) + (t > 0.06f ? Bell(493.9f, t - 0.06f, 16.0f) : 0.0f)) * 0.13f; break;
        case SOUND_TYPE: length = 0.06f; sound = (Tone(1700.0f, t, 110.0f) + Noise() * expf(-t * 260.0f) * 0.6f) * 0.12f; break;
        case SOUND_ERASE: length = 0.07f; sound = (Tone(820.0f, t, 90.0f) + Noise() * expf(-t * 200.0f) * 0.5f) * 0.12f; break;
        case SOUND_RING:
            length = 1.3f;
            sound = (Bell(1046.5f, t, 5.0f) + (t > 0.05f ? Bell(1318.5f, t - 0.05f, 5.0f) : 0.0f) + (t > 0.10f ? Bell(1568.0f, t - 0.10f, 4.5f) : 0.0f)) * 0.15f;
            sound += LowPass(&voice->filter, Noise(), 700.0f + 3600.0f * expf(-t * 7.0f)) * Attack(t, 0.03f) * expf(-t * 8.0f) * 0.55f;       // The air inside the ring.
            break;
        case SOUND_CHECKPOINT: length = 0.9f; sound = (Bell(880.0f, t, 7.0f) + (t > 0.09f ? Bell(1318.5f, t - 0.09f, 6.0f) : 0.0f)) * 0.16f; break;
        case SOUND_CLIP: length = 0.7f; sound = (Bell(233.0f, t, 8.0f) + Bell(311.0f, t, 9.0f)) * 0.22f + LowPass(&voice->filter, Noise(), 2600.0f) * expf(-t * 22.0f) * 0.4f; break;
        case SOUND_WIN: {
            static const float notes[7] = { 523.3f, 659.3f, 784.0f, 1046.5f, 1318.5f, 1568.0f, 2093.0f };
            length = 3.2f;
            for (int i = 0; i < 7; i++) {
                float s = t - 0.11f * (float)i;
                if (s > 0.0f) sound += Bell(notes[i], s, 2.4f) * 0.10f;
            }
        } break;
        case SOUND_LOSE: {
            static const float notes[4] = { 392.0f, 349.2f, 311.1f, 233.1f };
            length = 2.6f;
            for (int i = 0; i < 4; i++) {
                float s = t - 0.20f * (float)i;
                if (s > 0.0f) sound += (Tone(notes[i], s, 3.0f) + 0.4f * Tone(notes[i] * 0.5f, s, 2.5f)) * Attack(s, 0.02f) * 0.13f;
            }
        } break;
        case SOUND_CRASH: {
            length = 3.0f;
            float boom = sinf(TWO_PI * Advance(&voice->phase, 34.0f + 90.0f * expf(-t * 9.0f))) * expf(-t * 2.6f);
            float debris = LowPass(&voice->filter, Noise(), 500.0f + 5000.0f * expf(-t * 5.0f)) * expf(-t * 2.4f);
            float metal = (Tone(417.0f, t, 6.0f) + Tone(633.0f, t, 7.0f) + Tone(911.0f, t, 9.0f)) * 0.10f;
            sound = boom * 0.75f + debris * 1.1f + metal;
        } break;
        case SOUND_SPLASH: length = 2.2f; sound = LowPass(&voice->filter, Noise(), 700.0f + 4200.0f * expf(-t * 3.0f)) * expf(-t * 2.4f) * Attack(t, 0.02f) * 1.2f; break;
        case SOUND_TOUCHDOWN: {
            length = 0.55f;
            float chirp = sinf(TWO_PI * Advance(&voice->phase, 760.0f - 500.0f * t)) * expf(-t * 13.0f) * 0.10f;
            sound = chirp + LowPass(&voice->filter, Noise(), 2300.0f) * expf(-t * 11.0f) * 0.45f + Tone(62.0f, t, 14.0f) * 0.5f;
        } break;
        case SOUND_SWITCH: {
            length = 1.0f;
            float motor = Advance(&voice->phase, 118.0f + 30.0f * Attack(t, 0.25f)) * 2.0f - 1.0f;
            float shape = Attack(t, 0.06f) * (t > 0.85f ? Saturate((1.0f - t) / 0.15f) : 1.0f);
            sound = LowPass(&voice->filter, motor, 900.0f) * 0.12f * shape + (t < 0.03f ? Noise() * 0.12f : 0.0f);
        } break;
        case SOUND_WARNING: length = 0.42f; sound = (fmodf(t, 0.21f) < 0.11f ? 1.0f : 0.0f) * (Tone(1480.0f, t, 0.5f) + 0.3f * Tone(2960.0f, t, 0.5f)) * 0.10f; break;
        case SOUND_BURNER: {
            length = 1.4f;
            float thump = sinf(TWO_PI * Advance(&voice->phase, 38.0f + 60.0f * expf(-t * 14.0f))) * expf(-t * 5.0f);
            sound = thump * 0.6f + LowPass(&voice->filter, Noise(), 260.0f + 1500.0f * expf(-t * 4.0f)) * expf(-t * 3.0f) * 0.9f;
        } break;
        case SOUND_DEPART: length = 1.1f; sound = LowPass(&voice->filter, Noise(), 250.0f + 2300.0f * sinf(PI * Saturate(t / 1.1f))) * sinf(PI * Saturate(t / 1.1f)) * 0.30f; break;
        case SOUND_COUNT: default: break;
    }
    if (voice->time >= length) voice->active = false;
    return sound * Saturate((length - t) * 200.0f);     // Never ends with a click.
}

// How much of each sound reaches the room. Clicks and warnings stay dry, to be clear.
static float GetRoomShare(SoundId id) {
    switch (id) {
        case SOUND_RING: case SOUND_CHECKPOINT: case SOUND_WIN: case SOUND_LOSE: return 0.35f;
        case SOUND_CRASH: case SOUND_SPLASH: case SOUND_CLIP: case SOUND_BURNER: case SOUND_DEPART: return 0.22f;
        case SOUND_CONFIRM: case SOUND_BACK: return 0.15f;
        default: return 0.0f;
    }
}

static void StartQueuedVoices(void) {
    while (queueTail != queueHead) {
        SoundId id = (SoundId)queue[queueTail & 15U];
        queueTail++;
        int best = 0;
        for (int i = 0; i < VOICES; i++) {
            if (!voices[i].active) { best = i; break; }
            if (voices[i].time > voices[best].time) best = i;
        }
        voices[best] = (Voice){ .id = id, .active = true };
    }
}

// --- Mixer -----------------------------------------------------------------

static float Limit(float x) {
    // Soft knee: quiet sounds stay untouched and loud ones never clip.
    float a = fabsf(x);
    if (a < 0.6f) return x;
    float soft = 0.6f + 0.4f * (1.0f - expf(-(a - 0.6f) / 0.4f));
    return x < 0.0f ? -soft : soft;
}

void MixAudio(float *output, int frames) {
    static float master, musicGain, effectsGain, engineGain, loudness;
    StartQueuedVoices();
    for (int i = 0; i < frames; i++) {
        master += ((isPaused ? 0.0f : 1.0f) - master) * 0.0008f;
        if (isPaused && master < 0.0005f) { output[i * 2] = output[i * 2 + 1] = 0.0f; continue; }
        musicGain += (musicVolume - musicGain) * 0.0005f;
        effectsGain += (effectsVolume - effectsGain) * 0.0005f;
        engineGain += (engineVolume - engineGain) * 0.0005f;
        float music[2] = { 0.0f, 0.0f }, musicRoom[2] = { 0.0f, 0.0f }, weather[2] = { 0.0f, 0.0f };
        MixMusic((MusicId)wantedMusic, music, musicRoom);
        MixWeather(weather);
        float effects = 0.0f, effectsRoom = 0.0f;
        for (int v = 0; v < VOICES; v++) {
            if (!voices[v].active) continue;
            float sound = PlayVoice(&voices[v]);
            effects += sound;
            effectsRoom += sound * GetRoomShare(voices[v].id);
        }
        float aircraft = MixFlight() * engineGain * 0.55f;
        // The music steps back while anything else sounds, and returns slowly.
        float loud = fabsf(effects) * effectsGain + fabsf(aircraft) * 0.7f;
        loudness += (loud - loudness) * (loud > loudness ? 0.004f : 0.00004f);
        float quiet = musicGain / (1.0f + 14.0f * loudness), in[2], room[2] = { 0.0f, 0.0f };
        for (int side = 0; side < 2; side++) in[side] = musicRoom[side] * quiet + effectsRoom * effectsGain;
        MixRoom(in, room);
        for (int side = 0; side < 2; side++) output[i * 2 + side] = Limit((music[side] * quiet + (effects + weather[side]) * effectsGain + aircraft + room[side]) * master);
    }
}

static void FillAudioBuffer(void *buffer, unsigned int frames) { MixAudio((float *)buffer, (int)frames); }

// --- Public functions ------------------------------------------------------

void InitAudio(void) {
    if (started) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;      // The game also runs without a sound card.
    SetAudioStreamBufferSizeDefault(1024);
    stream = LoadAudioStream(AUDIO_RATE, 32, 2);
    SetAudioStreamCallback(stream, FillAudioBuffer);
    PlayAudioStream(stream);
    started = true;
}

void ShutdownAudio(void) {
    if (started) {
        StopAudioStream(stream);
        UnloadAudioStream(stream);
        started = false;
    }
    if (IsAudioDeviceReady()) CloseAudioDevice();
}

void PlaySoundEffect(SoundId id) {
    if (queueHead - queueTail >= 16U) return;
    queue[queueHead & 15U] = (int)id;
    queueHead++;
}

void PlayMusic(MusicId id) { wantedMusic = (int)id; }

void SetAudioVolumes(float music, float effects, float engine) {
    musicVolume = Saturate(music);
    effectsVolume = Saturate(effects);
    engineVolume = Saturate(engine);
}

void SetAudioPaused(bool paused) { isPaused = paused; }

void SetWeatherAudio(float rain, float wind) {
    rainTarget = Saturate(rain);
    windTarget = Saturate(wind);
}

static int CountBlades(AircraftId id) {
    if (id == AIRCRAFT_CESSNA || id == AIRCRAFT_FOKKER) return 2;
    return id == AIRCRAFT_EXTRA ? 3 : 4;
}

// Airliners and the B-2 have no afterburner. The last Tu-144, which is the one here, did without it.
static bool HasBurner(AircraftId id) {
    return id == AIRCRAFT_F16 || id == AIRCRAFT_SR71 || id == AIRCRAFT_TYPHOON || id == AIRCRAFT_TOMCAT || id == AIRCRAFT_BERKUT || id == AIRCRAFT_CONCORDE;
}

void SetFlightAudio(const Flight *flight, bool inCockpit) {
    if (flight == NULL || flight->crash != CRASH_NONE) {
        target.engine = -1;
        return;
    }
    const AircraftSpec *spec = flight->spec;
    bool helicopter = spec->engine == ENGINE_ROTOR;
    float size = ClampF(powf(1500.0f / spec->mass, 0.10f), 0.62f, 1.15f);
    float effort = flight->engineFailed ? 0.0f : fabsf(flight->power);
    target.speed = flight->engineFailed ? 0.12f : (helicopter ? 0.85f + 0.15f * effort : 0.18f + 0.82f * effort);
    target.pitch = size;
    target.power = effort;
    target.wind = Saturate(flight->airspeed / 170.0f) * (0.55f + 0.25f * Saturate(fabsf(flight->sideslip) * 4.0f + (flight->gLoad - 1.0f) * 0.12f)) * (inCockpit ? 0.6f : 1.0f);
    target.stall = helicopter || flight->onGround ? 0.0f : SmoothStep(0.08f, 0.30f, flight->stall);
    target.roll = flight->onGround && !helicopter ? Saturate(GetGroundSpeed(flight) / 50.0f) * 0.5f : 0.0f;
    target.muffle = inCockpit ? 0.72f : 0.0f;
    target.rush = flight->onGround ? 0.0f : Saturate(1.0f - flight->heightAboveGround / 70.0f) * Saturate(flight->airspeed / 140.0f) * (inCockpit ? 0.5f : 1.0f);
    static bool burning;
    bool burns = HasBurner(flight->id) && effort > 0.92f;
    if (burns && !burning && !flight->engineFailed) PlaySoundEffect(SOUND_BURNER);
    burning = burns || (burning && effort > 0.80f);
    target.blades = CountBlades(flight->id);
    target.engine = (int)(spec->engine == ENGINE_AIRSHIP ? ENGINE_PISTON : spec->engine);     // Four diesels, far from the ear.
}
