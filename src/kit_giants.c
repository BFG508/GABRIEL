// The pieces of the 747, the BelugaXL and the An-225, and their stories.
#include <math.h>
#include <stddef.h>

#include "kit_rules.h"

static const Turbine largeFan = { .fanRadius = 0.96f, .coreRadius = 0.40f, .turbineRadius = 0.55f, .fan = 0.55f, .compressor = 0.95f, .burner = 0.32f, .turbine = 0.72f, .tail = 0.35f,
                                  .fanStages = 1, .compressorStages = 5, .turbineStages = 3, .fanBlades = 24, .plain = true, .casing = { 164, 168, 172, 255 } };

// The engine inside a nacelle that AddTurbofan() built with this center and size.
static void AddLargeFan(MeshBuilder *b, float x, float y, float z, float scale, bool one) {
    Turbine engine = largeFan;
    if (one) { engine.compressorStages = 4; engine.turbineStages = 2; }     // One of six.
    Place(b, x, y, z - 1.05f * scale, scale);
    AddTurbine(b, &engine);
}

static void AddFloor(MeshBuilder *b, float y, float zFrom, float zTo, float width) {
    b->transform = MatrixIdentity();
    SetPaint(b, (Color){ 88, 94, 104, 255 }, 0.15f);
    AddBox(b, (Vector3){ 0, y, (zFrom + zTo) * 0.5f }, (Vector3){ width, 0.08f, zTo - zFrom });
}

// --- Boeing 747 ------------------------------------------------------------

enum { JUMBO_CABIN, JUMBO_RADOME, JUMBO_RADAR, JUMBO_FRONT, JUMBO_LOUNGE, JUMBO_AILERONS, JUMBO_FLAPS, JUMBO_WINGS, JUMBO_NACELLES, JUMBO_ENGINES, JUMBO_FIN, JUMBO_TAILPLANE, JUMBO_TAIL, JUMBO_APU, JUMBO_GEAR, JUMBO_SEATS, JUMBO_COUNT };

static const PieceDef jumboPieces[JUMBO_COUNT] = {
    [JUMBO_CABIN] = { .name = "Fuselage", .note = "6.5 Meters Wide",
        .story = "It was the first aircraft with two aisles. The first flight of the Wright brothers was 37 meters long, and it would fit inside this cabin. In 1991 one 747 took 1,088 people out of Ethiopia in a single trip." },
    [JUMBO_RADOME] = { .name = "Radome", .note = "The Nose That Opens", .side = SIDE_BACK, .away = { 0, 0, -11.0f },
        .story = "On the cargo version, the whole nose below the cockpit swings up, and loads as long as the aircraft go in from the front. On this one only the cover of the radar opens." },
    [JUMBO_RADAR] = { .name = "Weather Radar", .note = "It Looks for Rain", .away = { 0, 0, -7.0f },
        .story = "The antenna scans the sky from side to side, and the storms appear on a screen between the pilots. Over the Atlantic at night, that is often the only way to see them." },
    [JUMBO_FRONT] = { .name = "Nose Section", .note = "The Cockpit Is on the Upper Deck", .side = SIDE_BACK, .away = { 0, 0, -5.0f },
        .story = "Boeing thought that supersonic airliners would soon take the passengers, and the 747 would carry cargo. For that reason the cockpit went up, to leave the nose free for a door. And so the hump was born." },
    [JUMBO_LOUNGE] = { .name = "Upper Deck", .note = "A Lounge in the Sky", .away = { 0, 9.5f, -2.0f },
        .story = "The first airlines did not know what to do with the space behind the cockpit. They put sofas, a bar and even a piano. A spiral staircase led to it. Later they counted the seats that would fit, and the party was over." },
    [JUMBO_AILERONS] = { .name = "Ailerons", .note = "The Outer Ones Rest in Cruise", .away = { 12.0f, 0, 6.0f }, .pair = true,
        .story = "At high speed they would twist the wing instead of rolling the aircraft. So they stay locked when the flaps are up, and a smaller pair near the engines does the work." },
    [JUMBO_FLAPS] = { .name = "Flaps", .note = "Three Slots in Each One", .away = { 9.5f, 0, 6.0f }, .pair = true,
        .story = "They come out in three steps, one behind the other, and the wing grows by a fifth. Without them, 270 tonnes could not land on the runways that already existed." },
    [JUMBO_WINGS] = { .name = "Wings", .note = "511 Square Meters", .away = { 9.5f, 0, 0 }, .pair = true,
        .story = "They lean back more than those of other airliners, and for this reason the 747 was also one of the fastest. In the test of strength, the tips bent about eight meters before something broke." },
    [JUMBO_NACELLES] = { .name = "Nacelles", .note = "Four, Below the Wings", .metal = true, .away = { 9.5f, -5.0f, -5.0f }, .pair = true,
        .story = "They hang in front of the wing, and their weight calms it when the air shakes it. Some 747s flew with a fifth one near the body, which carried a spare engine to another airport." },
    [JUMBO_ENGINES] = { .name = "Engines", .note = "Pratt & Whitney JT9D, 230 kN", .metal = true, .away = { 9.5f, -5.0f, -15.5f }, .pair = true,
        .story = "The 747 needed a new kind of engine, with a fan so large that most of the air goes around the core. In 1982 volcanic ash stopped all four over Java. The crew glided for 13 minutes and started them again." },
    [JUMBO_FIN] = { .name = "Fin and Rudder", .note = "As Tall as a House of Six Floors", .away = { 0, 7.0f, 6.5f },
        .story = "The tip is over 19 meters above the ground. The factory at Everett had to be so high for it that it became the largest building in the world by volume, and people said that clouds formed inside." },
    [JUMBO_TAILPLANE] = { .name = "Tailplane", .note = "As Wide as a Small Airliner", .away = { 5.5f, 0, 9.0f }, .pair = true,
        .story = "Its 22 meters would be enough for the wings of a business jet. The later 747-400 also keeps more than ten tonnes of fuel in it, for the longest routes." },
    [JUMBO_TAIL] = { .name = "Rear Fuselage", .note = "Behind the Last Rows", .away = { 0, 0, 7.0f },
        .story = "NASA used two 747s to carry the space shuttle on the back. The struts for it had a sign with a joke for the workers: attach the orbiter here, with the black side down." },
    [JUMBO_APU] = { .name = "Auxiliary Engine", .note = "A Turbine in the Tip", .metal = true, .away = { 0, -4.6f, 13.0f },
        .story = "It gives the electricity and the fresh air of the cabin while the aircraft waits at the gate. Its exhaust leaves through the hole at the very end of the tail." },
    [JUMBO_GEAR] = { .name = "Landing Gear", .note = "18 Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -9.0f, 0 },
        .story = "Four legs share the weight, so the ground carries no more than under a smaller airliner. The two of the middle also steer in tight turns. It can land with only two of them, one on each side." },
    [JUMBO_SEATS] = { .name = "Cabin Seats", .note = "Up to Ten in Each Row", .side = SIDE_LEVEL, .away = { 0, -4.6f, 0 },
        .story = "With so many seats, each ticket cost much less, and millions of people crossed an ocean for the first time. Iberia gave its 747s the names of writers. This one honors Tirso de Molina." },
};

static const KitRule jumboRules[] = {
    { JUMBO_AILERONS, KIND(AILERON), ANY }, { JUMBO_FLAPS, KIND(FLAP), ANY }, { JUMBO_TAILPLANE, KIND(ELEVATOR), ANY }, { JUMBO_FIN, KIND(RUDDER), ANY }, { JUMBO_GEAR, KIND(GEAR), ANY },
    { JUMBO_NACELLES, HULL(2), ANY }, { JUMBO_ENGINES, HULL(3), ANY }, { JUMBO_RADOME, HULL(0) | KIND(OTHER), 0, 9, -9, 9, -99, -31.2f }, { JUMBO_FRONT, HULL(0) | KIND(OTHER) | KIND(COCKPIT) | KIND(SEAT), 0, 4, -9, 9, -99, -20.0f },
    { JUMBO_TAILPLANE, KIND(WING) | KIND(OTHER), 1.3f, 20, 1.2f, 4, 26, 99 }, { JUMBO_FIN, KIND(WING), 0, 0.9f, 2.4f, 99, 20, 99 }, { JUMBO_FIN, KIND(OTHER), 0, 0.9f, 3.6f, 99, 20, 99 }, { JUMBO_TAIL, HULL(0) | KIND(OTHER), 0, 9, -9, 9, 19.5f, 99 },
    { JUMBO_NACELLES, KIND(OTHER), 10.2f, 13.4f, -9, -1.55f, -9, -3.4f }, { JUMBO_NACELLES, KIND(OTHER), 19.3f, 22.5f, -9, -0.45f, -2.0f, 4.2f }, { JUMBO_NACELLES, KIND(WING), 11.45f, 12.05f, -9, -1.12f, -9, 3 }, { JUMBO_NACELLES, KIND(WING), 20.6f, 21.2f, -9, -0.12f, -2, 9 },
    { JUMBO_WINGS, KIND(WING) | KIND(OTHER), 3.5f, 99, -9, 3, -14, 20 }, { JUMBO_WINGS, KIND(WING), 2.4f, 99, -9, 3, -14, 20 },
};

static void AddJumboMachines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine apu = { .fanRadius = 0.2f, .coreRadius = 0.24f, .turbineRadius = 0.22f, .fan = 0.06f, .compressor = 0.34f, .burner = 0.26f, .turbine = 0.24f, .tail = 0.55f,
                                 .fanStages = 0, .compressorStages = 3, .turbineStages = 2, .fanBlades = 0, .plain = true, .casing = { 150, 156, 150, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        AddLargeFan(&pieces[JUMBO_ENGINES], 11.75f * (float)side, -3.15f, -6.4f, 1.16f, false);
        AddLargeFan(&pieces[JUMBO_ENGINES], 20.9f * (float)side, -1.95f, 1.0f, 1.16f, false);
    }
    Place(&pieces[JUMBO_APU], 0, 2.02f, 34.6f, 1.5f);
    AddTurbine(&pieces[JUMBO_APU], &apu);
    Place(&pieces[JUMBO_RADAR], 0, -0.80f, -31.9f, 1.0f);
    AddRadar(&pieces[JUMBO_RADAR], 0.46f, 0.80f);
    MeshBuilder *seats = &pieces[JUMBO_SEATS], *lounge = &pieces[JUMBO_LOUNGE];
    for (int row = 0; row < 36; row++) {
        float z = -18.6f + 0.98f * (float)row + (row > 11 ? 0.9f : 0.0f) + (row > 23 ? 0.9f : 0.0f);
        Color color = row < 12 ? (Color){ 150, 44, 40, 255 } : row < 24 ? (Color){ 196, 118, 40, 255 } : (Color){ 58, 92, 142, 255 };
        for (int block = -1; block <= 1; block++) {
            Place(seats, 2.12f * (float)block, 0.10f, z, 1.0f);
            AddSeatRow(seats, block == 0 ? 4 : 3, block == 0 ? 1.92f : 1.44f, color, true);
        }
    }
    AddFloor(seats, 0.06f, -19.4f, 19.0f, 6.0f);
    // Sofas along the walls, small round tables, a bar, and the staircase.
    AddFloor(lounge, 2.72f, -23.0f, -14.0f, 3.9f);
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 6; i++) {
            Place(lounge, 1.42f * (float)side, 2.76f, -21.6f + 1.05f * (float)i, 1.0f);
            lounge->transform = MatrixMultiply(MatrixRotateY(90.0f * DEG2RAD * (float)-side), lounge->transform);
            AddSeatRow(lounge, 1, 0.98f, (Color){ 176, 84, 46, 255 }, false);
        }
        lounge->transform = MatrixIdentity();
        SetPaint(lounge, (Color){ 116, 74, 44, 255 }, 0.5f);
        for (int i = 0; i < 3; i++) {
            Vector3 at = { 0.52f * (float)side, 3.32f, -21.0f + 2.1f * (float)i };
            AddTube(lounge, (Vector3){ at.x, 2.76f, at.z }, at, 0.04f, 0.04f, 8, false);
            AddTube(lounge, at, (Vector3){ at.x, at.y + 0.04f, at.z }, 0.30f, 0.30f, 20, true);
        }
    }
    SetPaint(lounge, (Color){ 116, 74, 44, 255 }, 0.5f);
    AddBox(lounge, (Vector3){ -0.95f, 3.25f, -14.6f }, (Vector3){ 1.5f, 1.0f, 0.5f });
    SetPaint(lounge, (Color){ 206, 172, 92, 255 }, 0.8f);
    AddBox(lounge, (Vector3){ -0.95f, 3.77f, -14.6f }, (Vector3){ 1.6f, 0.05f, 0.6f });
    for (int i = 0; i < 14; i++) {
        float a = (float)i / 14.0f * 2.0f * PI, y = 0.30f + 2.4f * (float)i / 14.0f;
        SetPaint(lounge, (Color){ 150, 44, 40, 255 }, 0.2f);
        lounge->transform = MatrixMultiply(MatrixRotateY(a), MatrixTranslate(1.0f, y, -14.9f));
        AddBox(lounge, (Vector3){ 0.46f, 0, 0 }, (Vector3){ 0.80f, 0.05f, 0.34f });
        SetPaint(lounge, (Color){ 206, 172, 92, 255 }, 0.8f);
        AddTube(lounge, (Vector3){ 0.84f, 0, 0 }, (Vector3){ 0.84f, 0.90f, 0 }, 0.018f, 0.018f, 6, true);
    }
    lounge->transform = MatrixIdentity();
    AddTube(lounge, (Vector3){ 1.0f, 0.1f, -14.9f }, (Vector3){ 1.0f, 3.7f, -14.9f }, 0.07f, 0.07f, 12, true);
}

const KitDef jumboKit = { .maker = "Boeing, United States", .firstFlight = "1969",
    .story = "About 50,000 people designed and built it in less than 30 months, before the first computers for drawing. They called themselves the Incredibles. Boeing made 1,574 until the start of 2023, and this one flew for Iberia.",
    .pieces = jumboPieces, .pieceCount = JUMBO_COUNT, .rules = jumboRules, .ruleCount = COUNT_OF(jumboRules), .cuts = { -31.2f, -20.0f, 19.5f }, .cutCount = 3, .frameGap = 2.4f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddJumboMachines };

// --- BelugaXL --------------------------------------------------------------

enum { BELUGA_BODY, BELUGA_DOOR, BELUGA_HOLD, BELUGA_COCKPIT, BELUGA_WINGLETS, BELUGA_AILERONS, BELUGA_FLAPS, BELUGA_WINGS, BELUGA_NACELLES, BELUGA_ENGINES, BELUGA_PLATES, BELUGA_FIN, BELUGA_TAILPLANE, BELUGA_TAIL, BELUGA_GEAR, BELUGA_CARGO, BELUGA_COUNT };

static const PieceDef belugaPieces[BELUGA_COUNT] = {
    [BELUGA_BODY] = { .name = "Lower Fuselage", .note = "The Body of an A330",
        .story = "Below the line of the eyes, this is a normal airliner of long range. Airbus cut the roof off six of them and began again from there. The floor of the hold runs where the passengers would sit." },
    [BELUGA_DOOR] = { .name = "Cargo Door", .note = "The Forehead of the Whale", .side = SIDE_BACK, .away = { 0, 7.5f, -7.5f },
        .story = "It opens upward and leaves a hole for a whole wing. The cockpit sits below it, so nobody has to disconnect a cable. On the first Guppy that Airbus used, the entire nose swung to one side with the pilots inside." },
    [BELUGA_HOLD] = { .name = "Cargo Hold", .note = "8.8 Meters Across", .away = { 0, 10.5f, 0 },
        .story = "It is one of the widest cargo holds that have ever flown. It has no pressure, so nobody can stay there during the flight, and what travels inside must stand the cold." },
    [BELUGA_COCKPIT] = { .name = "Cockpit Section", .note = "Lower Than on an Airliner", .side = SIDE_BACK, .away = { 0, 0, -6.5f },
        .story = "Three people fly it: two pilots and a loadmaster. The staff of Airbus voted for its paint in 2017. More than 20,000 took part, and the smile won with 40 percent." },
    [BELUGA_WINGLETS] = { .name = "Winglets", .note = "They Save Fuel", .away = { 14.0f, 3.0f, 1.5f }, .pair = true,
        .story = "The air below the wing wants to go around the tip to the upper side, and makes a whirl that pulls the aircraft back. These tips make the whirl weaker." },
    [BELUGA_AILERONS] = { .name = "Ailerons", .note = "Two on Each Wing", .away = { 11.5f, 0, 5.5f }, .pair = true,
        .story = "The side wind pushes hard on so much body. On landing, the pilot lowers one wing against it and straightens the nose with the rudder at the last moment." },
    [BELUGA_FLAPS] = { .name = "Flaps", .note = "For the Short Runway of Broughton", .away = { 9.0f, 0, 5.5f }, .pair = true,
        .story = "The wings of Airbus are born in Wales, at a factory with a runway of about 1,700 meters. The BelugaXL has to land there, load two wings and leave again for France or Germany." },
    [BELUGA_WINGS] = { .name = "Wings", .note = "Those of an A330, From Above", .away = { 9.0f, 0, 0 }, .pair = true,
        .story = "They were made for more than 230 tonnes, much more than a Beluga ever weighs. Here volume is what counts: the hold gets full long before the aircraft gets heavy." },
    [BELUGA_NACELLES] = { .name = "Nacelles", .note = "Doors for the Fan", .metal = true, .away = { 9.0f, -5.0f, -5.0f }, .pair = true,
        .story = "Inside each one, small doors close behind the fan after landing and send its air forward. The outer cover slides back at the same time and lets it out." },
    [BELUGA_ENGINES] = { .name = "Trent 700 Engines", .note = "Two Rolls-Royce, 316 kN Each", .metal = true, .away = { 9.0f, -5.0f, -15.0f }, .pair = true,
        .story = "Three shafts turn one inside the other, each one at its best speed. Most engines have only two. The names of this family come from rivers of Britain: Trent, Tay, Avon, Spey." },
    [BELUGA_PLATES] = { .name = "End Plates", .note = "Extra Fins on the Tailplane", .away = { 8.5f, 0, 7.0f }, .pair = true,
        .story = "The huge head hides the fin from the wind, and the aircraft would wander from side to side. These two plates, in clean air, keep it straight like the feathers of an arrow." },
    [BELUGA_FIN] = { .name = "Fin and Rudder", .note = "Larger Than on the A330", .away = { 0, 6.5f, 7.0f },
        .story = "If an engine stops during takeoff, the other one pushes the nose to one side with all of its strength, and the wind on the head may help it. The fin has to win against both." },
    [BELUGA_TAILPLANE] = { .name = "Tailplane", .note = "Wider, to Reach Clean Air", .away = { 5.5f, 0, 8.5f }, .pair = true,
        .story = "The air that leaves the roof falls on the tail and shakes it. Airbus lengthened the tailplane so that a larger part of it works outside of that river of dirty air." },
    [BELUGA_TAIL] = { .name = "Rear Fuselage", .note = "Where Both Bodies Meet", .away = { 0, 0, 6.0f },
        .story = "The round roof must join the narrow tail without the air letting go of it. Nearly all of the work in the wind tunnel was for this part, and it still costs more fuel than on an airliner." },
    [BELUGA_GEAR] = { .name = "Landing Gear", .note = "Ten Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -8.0f, 0 },
        .story = "The main wheels are those of the A330. The nose leg hangs lower than on an airliner, so that the floor of the hold stays level. A load as long as this one could not slide in on a slope." },
    [BELUGA_CARGO] = { .name = "Two Wings of an A350", .note = "The Usual Cargo", .metal = true, .away = { 0, 19.0f, 0 },
        .story = "The earlier Beluga could take only one of them on each trip, and this is why Airbus made the XL. Without these flights, the wings would need ships and trucks for more than a week." },
};

static const KitRule belugaRules[] = {
    { BELUGA_AILERONS, KIND(AILERON), ANY }, { BELUGA_FLAPS, KIND(FLAP), ANY }, { BELUGA_TAILPLANE, KIND(ELEVATOR), ANY }, { BELUGA_FIN, KIND(RUDDER), ANY }, { BELUGA_GEAR, KIND(GEAR), ANY },
    { BELUGA_NACELLES, HULL(3), ANY }, { BELUGA_ENGINES, HULL(4), ANY }, { BELUGA_DOOR, HULL(1), 0, 9, -9, 19, -99, -21.2f }, { BELUGA_COCKPIT, HULL(0) | KIND(COCKPIT) | KIND(SEAT), 0, 9, -9, 9, -99, -25.0f }, { BELUGA_TAIL, HULL(0) | HULL(1), 0, 9, -9, 19, 13.6f, 99 }, { BELUGA_HOLD, HULL(1), ANY },
    { BELUGA_DOOR, KIND(OTHER), 0, 9, 0.35f, 19, -99, -21.2f }, { BELUGA_COCKPIT, KIND(OTHER), 0, 3, -9, 0.35f, -99, -25.0f }, { BELUGA_PLATES, KIND(WING) | KIND(OTHER), 10.35f, 11.2f, -2, 9, 26, 99 }, { BELUGA_TAILPLANE, KIND(WING) | KIND(OTHER), 1.2f, 20, 0.6f, 3, 21, 99 },
    { BELUGA_FIN, KIND(WING), 0, 0.9f, 4, 99, 14, 99 }, { BELUGA_FIN, KIND(OTHER), 0, 0.9f, 5.2f, 99, 14, 99 }, { BELUGA_TAIL, KIND(WING) | KIND(OTHER), 0, 4.6f, -9, 9, 13.6f, 99 }, { BELUGA_HOLD, KIND(OTHER), 0, 4.8f, 1.8f, 19, -21.2f, 13.6f }, { BELUGA_HOLD, KIND(WING), 0, 1, 5, 19, -21.2f, 13.6f },
    { BELUGA_WINGLETS, KIND(WING) | KIND(OTHER), 29.2f, 99, -1, 9, 0, 99 }, { BELUGA_NACELLES, KIND(OTHER), 7.8f, 11.1f, -9, -2.75f, -11, -3.6f }, { BELUGA_NACELLES, KIND(WING), 9.18f, 9.72f, -9, -2.25f, -11, 3 },
    { BELUGA_WINGS, KIND(WING) | KIND(OTHER), 2.9f, 99, -9, 3, -12, 16 }, { BELUGA_WINGS, KIND(WING), 2.2f, 99, -9, 3, -12, 16 },
};

static void AddBelugaMachines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    for (int side = -1; side <= 1; side += 2) AddLargeFan(&pieces[BELUGA_ENGINES], 9.45f * (float)side, -4.05f, -7.3f, 1.24f, false);
    // A pair of wings that stand on their front edge, in a cradle.
    MeshBuilder *b = &pieces[BELUGA_CARGO];
    b->transform = MatrixIdentity();
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        Wing wing = { { s * 0.95f, -0.10f, -18.6f }, { s * 0.95f, 0.70f, 10.4f }, 6.6f, 1.6f, 0.085f, { s, 0, 0 }, 0.0f, 0.0f };
        // Here the span goes along the hold and the chord goes up, so AddWing() cannot do it.
        SetPaint(b, (Color){ 132, 150, 116, 255 }, 0.3f);
        enum { STEPS = 14, ROUND = 12 };
        for (int i = 0; i < STEPS; i++) {
            for (int k = 0; k < ROUND; k++) {
                Vector3 p[4];
                for (int c = 0; c < 4; c++) {
                    float t = (float)(i + (c == 1 || c == 2)) / (float)STEPS, u = (float)(k + (c > 1)) / (float)ROUND;
                    float chord = Lerp(wing.rootChord, wing.tipChord, powf(t, 0.85f)), thick = chord * 0.055f * sinf(PI * powf(u, 0.6f));
                    p[c] = (Vector3){ thick, Lerp(wing.root.y, wing.tip.y, t) + chord * u, Lerp(wing.root.z, wing.tip.z, t) };
                }
                for (int face = -1; face <= 1; face += 2) {
                    Vector3 q[4];
                    for (int c = 0; c < 4; c++) q[c] = (Vector3){ wing.root.x + p[c].x * (float)face, p[c].y, p[c].z };
                    AddQuad(b, q[0], q[1], q[2], q[3], (Vector3){ (float)face, 0, 0 });
                }
            }
        }
        SetPaint(b, (Color){ 214, 150, 40, 255 }, 0.4f);
        for (int i = 0; i < 6; i++) {
            float z = -17.4f + 5.0f * (float)i;
            AddBox(b, (Vector3){ s * 0.95f, -0.45f, z }, (Vector3){ 1.3f, 0.70f, 0.35f });
            AddBox(b, (Vector3){ s * 1.62f, 0.55f, z }, (Vector3){ 0.14f, 2.0f, 0.30f });
        }
    }
    AddBox(b, (Vector3){ 0, -0.86f, -4.6f }, (Vector3){ 4.4f, 0.16f, 28.0f });
}

const KitDef belugaKit = { .maker = "Airbus, Europe", .firstFlight = "2018",
    .story = "Airbus builds each part in a different country, and somebody has to carry them. At first it was the Super Guppy, a converted American aircraft, so people joked that every Airbus was delivered by its rival. Six of these fly now.",
    .pieces = belugaPieces, .pieceCount = BELUGA_COUNT, .rules = belugaRules, .ruleCount = COUNT_OF(belugaRules), .cuts = { -25.0f, -21.2f, 13.6f }, .cutCount = 3, .frameGap = 2.2f, .openFrom = -20.0f, .openTo = 13.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddBelugaMachines };

// --- Antonov An-225 --------------------------------------------------------

enum { MRIYA_HULL, MRIYA_NOSE, MRIYA_RADAR, MRIYA_DECK, MRIYA_SPINE, MRIYA_AILERONS, MRIYA_FLAPS, MRIYA_WINGS, MRIYA_NACELLES, MRIYA_ENGINES, MRIYA_FINS, MRIYA_TAILPLANE, MRIYA_TAIL, MRIYA_GEAR, MRIYA_CARGO, MRIYA_COUNT };

static const PieceDef mriyaPieces[MRIYA_COUNT] = {
    [MRIYA_HULL] = { .name = "Fuselage", .note = "84 Meters From Nose to Tail",
        .story = "Its designers took the An-124, already a giant, and made it longer, with one more engine on each side. It could take off with 640 tonnes, as much as eight airliners full of people." },
    [MRIYA_NOSE] = { .name = "Nose Door", .note = "It Swings Up Like a Visor", .side = SIDE_BACK, .away = { 0, 5.0f, -13.0f },
        .story = "To load, the nose opens and the front wheels kneel until the ramp touches the ground. Trucks then drive in. This model has no door at the back, and that saved weight for the space shuttle." },
    [MRIYA_RADAR] = { .name = "Radar", .note = "For the Weather and the Ground", .away = { 0, 0, -10.0f },
        .story = "The two bumps of the nose hold different radars. One looks for storms ahead and the other draws the coast and the rivers, which was useful before satellites told everyone where they were." },
    [MRIYA_DECK] = { .name = "Crew Deck", .note = "Six People and Their Beds", .away = { 0, 12.0f, -4.0f },
        .story = "Two pilots, two flight engineers, a navigator and a radio operator worked above the hold. Behind them there were beds and a kitchen, because one delivery could last for several days." },
    [MRIYA_SPINE] = { .name = "Back Fairing", .note = "Here Rode the Buran", .away = { 0, 8.0f, 2.0f },
        .story = "The Soviet Union built this aircraft to carry its space shuttle, the Buran, on two struts above the wing. In 1989 it took the shuttle to Paris, and at the air show nobody looked at anything else." },
    [MRIYA_AILERONS] = { .name = "Ailerons", .note = "At the End of 88 Meters", .away = { 16.0f, 0, 8.0f }, .pair = true,
        .story = "From the cockpit nobody can see the tips. On narrow taxiways, people walked beside them to check that they did not touch a lamp. A roll begins slowly, and it takes just as long to stop." },
    [MRIYA_FLAPS] = { .name = "Flaps", .note = "They Hold 400 Tonnes at 240 km/h", .away = { 12.5f, 0, 8.0f }, .pair = true,
        .story = "When they slide back and down, the wing takes the shape of a hook and holds the weight of the aircraft at less than half its cruise speed. It needs a runway of three kilometers when it is full." },
    [MRIYA_WINGS] = { .name = "Wings", .note = "A Center Section Added", .away = { 12.5f, 0, 0 }, .pair = true,
        .story = "They are those of the An-124 with a new piece near the body, where the two extra engines hang. They hold over 300 tonnes of fuel and point down, and that makes a high wing more agile." },
    [MRIYA_NACELLES] = { .name = "Nacelles", .note = "Six in a Row", .metal = true, .away = { 12.5f, -6.5f, -7.0f }, .pair = true,
        .story = "Below a high wing the engines are far from the ground, and stones do not get in. The captain had six levers in one hand, and an engineer took care of the dials of the six." },
    [MRIYA_ENGINES] = { .name = "Engines", .note = "Progress D-18T, 230 kN Each", .metal = true, .away = { 12.5f, -6.5f, -21.0f }, .pair = true,
        .story = "They come from Zaporizhzhia, in Ukraine. Together they push with the strength of nearly 140 tonnes. In cruise they drink around 15 tonnes of fuel in an hour." },
    [MRIYA_FINS] = { .name = "Twin Fins", .note = "Away From the Shuttle", .away = { 9.0f, 0, 11.0f }, .pair = true,
        .story = "With a shuttle on the back, a fin in the middle would only receive broken air. So the designers put two at the ends of the tailplane, where the wind arrives clean." },
    [MRIYA_TAILPLANE] = { .name = "Tailplane", .note = "32 Meters, as Wide as an Airliner", .away = { 6.5f, 0, 11.0f }, .pair = true,
        .story = "It is almost as wide as the whole A320, and it also carries the weight of both fins. Before it, the An-124 had a single fin and a tail with a ramp." },
    [MRIYA_TAIL] = { .name = "Rear Fuselage", .note = "It Curves Up", .away = { 0, 0, 7.5f },
        .story = "The aircraft leans back on takeoff, and the curve keeps the tail away from the runway. In 2001 it carried 253 tonnes on one flight, four tanks of war, and broke more than 100 records in a day." },
    [MRIYA_GEAR] = { .name = "Landing Gear", .note = "32 Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -12.0f, 0 },
        .story = "Seven pairs stand in line on each side, and the last ones steer, or the aircraft could not turn on a normal airport. A complete set of tires lasted for about 90 landings." },
    [MRIYA_CARGO] = { .name = "Cargo", .note = "A Hold of 43 Meters", .away = { 0, 21.0f, 0 },
        .story = "It is longer than the first flight of the Wright brothers. A generator of 187 tonnes flew here in 2009, the heaviest single piece ever. In 2020 it brought masks and medicines from China to Europe." },
};

static const KitRule mriyaRules[] = {
    { MRIYA_AILERONS, KIND(AILERON), ANY }, { MRIYA_FLAPS, KIND(FLAP), ANY }, { MRIYA_TAILPLANE, KIND(ELEVATOR), ANY }, { MRIYA_FINS, KIND(RUDDER), ANY }, { MRIYA_GEAR, KIND(GEAR) | HULL(2), ANY },
    { MRIYA_SPINE, HULL(1), ANY }, { MRIYA_NACELLES, HULL(3), ANY }, { MRIYA_ENGINES, HULL(4), ANY }, { MRIYA_NOSE, HULL(0) | KIND(OTHER) | KIND(COCKPIT) | KIND(SEAT), 0, 9, -9, 9, -99, -31.8f }, { MRIYA_TAIL, HULL(0), 0, 9, -9, 9, 20.8f, 99 },
    { MRIYA_FINS, KIND(WING) | KIND(OTHER), 15.7f, 17.2f, -2, 19, 32, 99 }, { MRIYA_TAILPLANE, KIND(WING) | KIND(OTHER), 1.6f, 20, 2, 6, 30, 99 }, { MRIYA_TAIL, KIND(WING) | KIND(OTHER), 0, 4, -9, 9, 20.8f, 99 }, { MRIYA_SPINE, KIND(OTHER), 0, 3.2f, 4.05f, 9, -17, 14 },
    { MRIYA_NACELLES, KIND(OTHER), 8.5f, 11.9f, -9, 2.45f, -13, -5.8f }, { MRIYA_NACELLES, KIND(OTHER), 16.9f, 20.3f, -9, 1.80f, -8, -0.2f }, { MRIYA_NACELLES, KIND(OTHER), 25.7f, 29.1f, -9, 0.85f, -2, 5.6f },
    { MRIYA_NACELLES, KIND(WING), 9.9f, 10.5f, -9, 3.1f, -13, 0 }, { MRIYA_NACELLES, KIND(WING), 18.3f, 18.9f, -9, 2.36f, -8, 6 }, { MRIYA_NACELLES, KIND(WING), 27.1f, 27.7f, -9, 1.43f, -2, 12 },
    { MRIYA_WINGS, KIND(WING) | KIND(OTHER), 3.25f, 99, -2, 6, -16, 24 }, { MRIYA_WINGS, KIND(WING), 2.2f, 99, 1, 6, -16, 24 }, { MRIYA_GEAR, KIND(OTHER) | KIND(WING), 2.6f, 5, -9, -1.6f, -9, 12 },
};

static void AddMriyaMachines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    for (int side = -1; side <= 1; side += 2) {
        AddLargeFan(&pieces[MRIYA_ENGINES], 10.2f * (float)side, 0.89f, -9.4f, 1.18f, true);
        AddLargeFan(&pieces[MRIYA_ENGINES], 18.6f * (float)side, 0.15f, -3.6f, 1.18f, true);
        AddLargeFan(&pieces[MRIYA_ENGINES], 27.4f * (float)side, -0.78f, 1.93f, 1.18f, true);
    }
    Place(&pieces[MRIYA_RADAR], 0, -1.55f, -38.2f, 1.0f);
    AddRadar(&pieces[MRIYA_RADAR], 0.60f, 0.90f);
    Place(&pieces[MRIYA_RADAR], 0, 0.35f, -36.4f, 1.0f);
    AddRadar(&pieces[MRIYA_RADAR], 0.50f, 0.80f);
    MeshBuilder *deck = &pieces[MRIYA_DECK], *cargo = &pieces[MRIYA_CARGO];
    AddFloor(deck, 1.40f, -31.4f, -17.0f, 5.2f);
    for (int i = 0; i < 6; i++) {
        deck->transform = MatrixIdentity();
        AddPilotSeat(deck, (Vector3){ i % 2 == 0 ? 0.80f : -0.80f, 2.72f, -30.6f + 1.7f * (float)(i / 2) }, (Color){ 74, 96, 122, 255 }, SEAT_METAL);
    }
    for (int i = 0; i < 6; i++) {       // Beds along the walls.
        float s = i % 2 == 0 ? 1.0f : -1.0f, z = -24.4f + 2.3f * (float)(i / 2);
        SetPaint(deck, (Color){ 170, 174, 180, 255 }, 0.3f);
        AddBox(deck, (Vector3){ s * 1.85f, 1.66f, z }, (Vector3){ 0.80f, 0.44f, 2.0f });
        SetPaint(deck, (Color){ 74, 110, 158, 255 }, 0.1f);
        AddBox(deck, (Vector3){ s * 1.85f, 1.93f, z + 0.15f }, (Vector3){ 0.78f, 0.12f, 1.6f });
        SetPaint(deck, (Color){ 236, 236, 232, 255 }, 0.1f);
        AddBox(deck, (Vector3){ s * 1.85f, 1.95f, z - 0.78f }, (Vector3){ 0.60f, 0.14f, 0.36f });
    }
    // The generator of a power station on its frame, and trucks behind it.
    AddFloor(cargo, -2.85f, -29.0f, 14.0f, 5.4f);
    SetPaint(cargo, (Color){ 214, 150, 40, 255 }, 0.4f);
    AddBox(cargo, (Vector3){ 0, -2.45f, -19.5f }, (Vector3){ 4.4f, 0.7f, 12.0f });
    SetPaint(cargo, (Color){ 74, 104, 138, 255 }, 0.4f);
    AddTube(cargo, (Vector3){ 0, -0.55f, -24.6f }, (Vector3){ 0, -0.55f, -14.4f }, 1.62f, 1.62f, 30, true);
    SetPaint(cargo, (Color){ 52, 76, 104, 255 }, 0.4f);
    for (int i = 0; i < 8; i++) AddTube(cargo, (Vector3){ 0, -0.55f, -24.3f + 1.35f * (float)i }, (Vector3){ 0, -0.55f, -24.1f + 1.35f * (float)i }, 1.72f, 1.72f, 30, true);
    SetPaint(cargo, (Color){ 168, 172, 178, 255 }, 0.7f);
    AddTube(cargo, (Vector3){ 0, -0.55f, -25.6f }, (Vector3){ 0, -0.55f, -13.4f }, 0.36f, 0.36f, 18, true);
    for (int i = 0; i < 3; i++) {
        Place(cargo, 0, -2.80f, -8.6f + 7.4f * (float)i, 1.0f);
        AddTruck(cargo, i == 1 ? (Color){ 226, 226, 222, 255 } : (Color){ 196, 84, 44, 255 }, (Color){ 120, 128, 104, 255 });
    }
}

const KitDef mriyaKit = { .maker = "Antonov, Ukraine", .firstFlight = "1988",
    .story = "Mriya means dream in Ukrainian. Only one ever flew. It rested for seven years when the Soviet Union ended, and then became the truck for whatever did not fit anywhere else. It was destroyed in its hangar near Kyiv in February 2022.",
    .pieces = mriyaPieces, .pieceCount = MRIYA_COUNT, .rules = mriyaRules, .ruleCount = COUNT_OF(mriyaRules), .cuts = { -31.8f, 20.8f }, .cutCount = 2, .frameGap = 2.6f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddMriyaMachines };
