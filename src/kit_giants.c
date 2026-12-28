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
        .story = "It Was the First Aircraft With Two Aisles. The First Flight of the Wright Brothers Was 37 Meters Long, and It Would Fit Inside This Cabin. In 1991 One 747 Took 1,088 People Out of Ethiopia in a Single Trip." },
    [JUMBO_RADOME] = { .name = "Radome", .note = "The Nose That Opens", .side = SIDE_BACK, .away = { 0, 0, -11.0f },
        .story = "On the Cargo Version, the Whole Nose Below the Cockpit Swings Up, and Loads as Long as the Aircraft Go in From the Front. On This One Only the Cover of the Radar Opens." },
    [JUMBO_RADAR] = { .name = "Weather Radar", .note = "It Looks for Rain", .away = { 0, 0, -7.0f },
        .story = "The Antenna Scans the Sky From Side to Side, and the Storms Appear on a Screen Between the Pilots. Over the Atlantic at Night, That Is Often the Only Way to See Them." },
    [JUMBO_FRONT] = { .name = "Nose Section", .note = "The Cockpit Is on the Upper Deck", .side = SIDE_BACK, .away = { 0, 0, -5.0f },
        .story = "Boeing Thought That Supersonic Airliners Would Soon Take the Passengers, and the 747 Would Carry Cargo. For That Reason the Cockpit Went Up, to Leave the Nose Free for a Door. And So the Hump Was Born." },
    [JUMBO_LOUNGE] = { .name = "Upper Deck", .note = "A Lounge in the Sky", .away = { 0, 9.5f, -2.0f },
        .story = "The First Airlines Did Not Know What to Do With the Space Behind the Cockpit. They Put Sofas, a Bar and Even a Piano. A Spiral Staircase Led to It. Later They Counted the Seats That Would Fit, and the Party Was Over." },
    [JUMBO_AILERONS] = { .name = "Ailerons", .note = "The Outer Ones Rest in Cruise", .away = { 12.0f, 0, 6.0f }, .pair = true,
        .story = "At High Speed They Would Twist the Wing Instead of Rolling the Aircraft. So They Stay Locked When the Flaps Are Up, and a Smaller Pair Near the Engines Does the Work." },
    [JUMBO_FLAPS] = { .name = "Flaps", .note = "Three Slots in Each One", .away = { 9.5f, 0, 6.0f }, .pair = true,
        .story = "They Come Out in Three Steps, One Behind the Other, and the Wing Grows by a Fifth. Without Them, 270 Tonnes Could Not Land on the Runways That Already Existed." },
    [JUMBO_WINGS] = { .name = "Wings", .note = "511 Square Meters", .away = { 9.5f, 0, 0 }, .pair = true,
        .story = "They Lean Back More Than Those of Other Airliners, and for This Reason the 747 Was Also One of the Fastest. In the Test of Strength, the Tips Bent About Eight Meters Before Something Broke." },
    [JUMBO_NACELLES] = { .name = "Nacelles", .note = "Four, Below the Wings", .metal = true, .away = { 9.5f, -5.0f, -5.0f }, .pair = true,
        .story = "They Hang in Front of the Wing, and Their Weight Calms It When the Air Shakes It. Some 747s Flew With a Fifth One Near the Body, Which Carried a Spare Engine to Another Airport." },
    [JUMBO_ENGINES] = { .name = "Engines", .note = "Pratt & Whitney JT9D, 230 kN", .metal = true, .away = { 9.5f, -5.0f, -15.5f }, .pair = true,
        .story = "The 747 Needed a New Kind of Engine, With a Fan So Large That Most of the Air Goes Around the Core. In 1982 Volcanic Ash Stopped All Four Over Java. The Crew Glided for 13 Minutes and Started Them Again." },
    [JUMBO_FIN] = { .name = "Fin and Rudder", .note = "As Tall as a House of Six Floors", .away = { 0, 7.0f, 6.5f },
        .story = "The Tip Is Over 19 Meters Above the Ground. The Factory at Everett Had to Be So High for It That It Became the Largest Building in the World by Volume, and People Said That Clouds Formed Inside." },
    [JUMBO_TAILPLANE] = { .name = "Tailplane", .note = "As Wide as a Small Airliner", .away = { 5.5f, 0, 9.0f }, .pair = true,
        .story = "Its 22 Meters Would Be Enough for the Wings of a Business Jet. The Later 747-400 Also Keeps More Than Ten Tonnes of Fuel in It, for the Longest Routes." },
    [JUMBO_TAIL] = { .name = "Rear Fuselage", .note = "Behind the Last Rows", .away = { 0, 0, 7.0f },
        .story = "NASA Used Two 747s to Carry the Space Shuttle on the Back. The Struts for It Had a Sign With a Joke for the Workers: Attach the Orbiter Here, With the Black Side Down." },
    [JUMBO_APU] = { .name = "Auxiliary Engine", .note = "A Turbine in the Tip", .metal = true, .away = { 0, -4.6f, 13.0f },
        .story = "It Gives the Electricity and the Fresh Air of the Cabin While the Aircraft Waits at the Gate. Its Exhaust Leaves Through the Hole at the Very End of the Tail." },
    [JUMBO_GEAR] = { .name = "Landing Gear", .note = "18 Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -9.0f, 0 },
        .story = "Four Legs Share the Weight, So the Ground Carries No More Than Under a Smaller Airliner. The Two of the Middle Also Steer in Tight Turns. It Can Land With Only Two of Them, One on Each Side." },
    [JUMBO_SEATS] = { .name = "Cabin Seats", .note = "Up to Ten in Each Row", .side = SIDE_LEVEL, .away = { 0, -4.6f, 0 },
        .story = "With So Many Seats, Each Ticket Cost Much Less, and Millions of People Crossed an Ocean for the First Time. Iberia Gave Its 747s the Names of Writers. This One Honors Tirso De Molina." },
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
    .story = "About 50,000 People Designed and Built It in Less Than 30 Months, Before the First Computers for Drawing. They Called Themselves the Incredibles. Boeing Made 1,574 Until the Start of 2023, and This One Flew for Iberia.",
    .pieces = jumboPieces, .pieceCount = JUMBO_COUNT, .rules = jumboRules, .ruleCount = COUNT_OF(jumboRules), .cuts = { -31.2f, -20.0f, 19.5f }, .cutCount = 3, .frameGap = 2.4f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddJumboMachines };

// --- BelugaXL --------------------------------------------------------------

enum { BELUGA_BODY, BELUGA_DOOR, BELUGA_HOLD, BELUGA_COCKPIT, BELUGA_WINGLETS, BELUGA_AILERONS, BELUGA_FLAPS, BELUGA_WINGS, BELUGA_NACELLES, BELUGA_ENGINES, BELUGA_PLATES, BELUGA_FIN, BELUGA_TAILPLANE, BELUGA_TAIL, BELUGA_GEAR, BELUGA_CARGO, BELUGA_COUNT };

static const PieceDef belugaPieces[BELUGA_COUNT] = {
    [BELUGA_BODY] = { .name = "Lower Fuselage", .note = "The Body of an A330",
        .story = "Below the Line of the Eyes, This Is a Normal Airliner of Long Range. Airbus Cut the Roof Off Six of Them and Began Again From There. The Floor of the Hold Runs Where the Passengers Would Sit." },
    [BELUGA_DOOR] = { .name = "Cargo Door", .note = "The Forehead of the Whale", .side = SIDE_BACK, .away = { 0, 7.5f, -7.5f },
        .story = "It Opens Upward and Leaves a Hole for a Whole Wing. The Cockpit Sits Below It, So Nobody Has to Disconnect a Cable. On the First Guppy That Airbus Used, the Entire Nose Swung to One Side With the Pilots Inside." },
    [BELUGA_HOLD] = { .name = "Cargo Hold", .note = "8.8 Meters Across", .away = { 0, 10.5f, 0 },
        .story = "It Is One of the Widest Cargo Holds That Have Ever Flown. It Has No Pressure, So Nobody Can Stay There During the Flight, and What Travels Inside Must Stand the Cold." },
    [BELUGA_COCKPIT] = { .name = "Cockpit Section", .note = "Lower Than on an Airliner", .side = SIDE_BACK, .away = { 0, 0, -6.5f },
        .story = "Three People Fly It: Two Pilots and a Loadmaster. The Staff of Airbus Voted for Its Paint in 2017. More Than 20,000 Took Part, and the Smile Won With 40 Percent." },
    [BELUGA_WINGLETS] = { .name = "Winglets", .note = "They Save Fuel", .away = { 14.0f, 3.0f, 1.5f }, .pair = true,
        .story = "The Air Below the Wing Wants to Go Around the Tip to the Upper Side, and Makes a Whirl That Pulls the Aircraft Back. These Tips Make the Whirl Weaker." },
    [BELUGA_AILERONS] = { .name = "Ailerons", .note = "Two on Each Wing", .away = { 11.5f, 0, 5.5f }, .pair = true,
        .story = "The Side Wind Pushes Hard on So Much Body. On Landing, the Pilot Lowers One Wing Against It and Straightens the Nose With the Rudder at the Last Moment." },
    [BELUGA_FLAPS] = { .name = "Flaps", .note = "For the Short Runway of Broughton", .away = { 9.0f, 0, 5.5f }, .pair = true,
        .story = "The Wings of Airbus Are Born in Wales, at a Factory With a Runway of About 1,700 Meters. The BelugaXL Has to Land There, Load Two Wings and Leave Again for France or Germany." },
    [BELUGA_WINGS] = { .name = "Wings", .note = "Those of an A330, From Above", .away = { 9.0f, 0, 0 }, .pair = true,
        .story = "They Were Made for More Than 230 Tonnes, Much More Than a Beluga Ever Weighs. Here Volume Is What Counts: The Hold Gets Full Long Before the Aircraft Gets Heavy." },
    [BELUGA_NACELLES] = { .name = "Nacelles", .note = "Doors for the Fan", .metal = true, .away = { 9.0f, -5.0f, -5.0f }, .pair = true,
        .story = "Inside Each One, Small Doors Close Behind the Fan After Landing and Send Its Air Forward. The Outer Cover Slides Back at the Same Time and Lets It Out." },
    [BELUGA_ENGINES] = { .name = "Trent 700 Engines", .note = "Two Rolls-Royce, 316 kN Each", .metal = true, .away = { 9.0f, -5.0f, -15.0f }, .pair = true,
        .story = "Three Shafts Turn One Inside the Other, Each One at Its Best Speed. Most Engines Have Only Two. The Names of This Family Come From Rivers of Britain: Trent, Tay, Avon, Spey." },
    [BELUGA_PLATES] = { .name = "End Plates", .note = "Extra Fins on the Tailplane", .away = { 8.5f, 0, 7.0f }, .pair = true,
        .story = "The Huge Head Hides the Fin From the Wind, and the Aircraft Would Wander From Side to Side. These Two Plates, in Clean Air, Keep It Straight Like the Feathers of an Arrow." },
    [BELUGA_FIN] = { .name = "Fin and Rudder", .note = "Larger Than on the A330", .away = { 0, 6.5f, 7.0f },
        .story = "If an Engine Stops During Takeoff, the Other One Pushes the Nose to One Side With All of Its Strength, and the Wind on the Head May Help It. The Fin Has to Win Against Both." },
    [BELUGA_TAILPLANE] = { .name = "Tailplane", .note = "Wider, to Reach Clean Air", .away = { 5.5f, 0, 8.5f }, .pair = true,
        .story = "The Air That Leaves the Roof Falls on the Tail and Shakes It. Airbus Lengthened the Tailplane So That a Larger Part of It Works Outside of That River of Dirty Air." },
    [BELUGA_TAIL] = { .name = "Rear Fuselage", .note = "Where Both Bodies Meet", .away = { 0, 0, 6.0f },
        .story = "The Round Roof Must Join the Narrow Tail Without the Air Letting Go of It. Nearly All of the Work in the Wind Tunnel Was for This Part, and It Still Costs More Fuel Than on an Airliner." },
    [BELUGA_GEAR] = { .name = "Landing Gear", .note = "Ten Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -8.0f, 0 },
        .story = "The Main Wheels Are Those of the A330. The Nose Leg Hangs Lower Than on an Airliner, So That the Floor of the Hold Stays Level. A Load as Long as This One Could Not Slide in on a Slope." },
    [BELUGA_CARGO] = { .name = "Two Wings of an A350", .note = "The Usual Cargo", .metal = true, .away = { 0, 19.0f, 0 },
        .story = "The Earlier Beluga Could Take Only One of Them on Each Trip, and This Is Why Airbus Made the XL. Without These Flights, the Wings Would Need Ships and Trucks for More Than a Week." },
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
    .story = "Airbus Builds Each Part in a Different Country, and Somebody Has to Carry Them. At First It Was the Super Guppy, a Converted American Aircraft, So People Joked That Every Airbus Was Delivered by Its Rival. Six of These Fly Now.",
    .pieces = belugaPieces, .pieceCount = BELUGA_COUNT, .rules = belugaRules, .ruleCount = COUNT_OF(belugaRules), .cuts = { -25.0f, -21.2f, 13.6f }, .cutCount = 3, .frameGap = 2.2f, .openFrom = -20.0f, .openTo = 13.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddBelugaMachines };

// --- Antonov An-225 --------------------------------------------------------

enum { MRIYA_HULL, MRIYA_NOSE, MRIYA_RADAR, MRIYA_DECK, MRIYA_SPINE, MRIYA_AILERONS, MRIYA_FLAPS, MRIYA_WINGS, MRIYA_NACELLES, MRIYA_ENGINES, MRIYA_FINS, MRIYA_TAILPLANE, MRIYA_TAIL, MRIYA_GEAR, MRIYA_CARGO, MRIYA_COUNT };

static const PieceDef mriyaPieces[MRIYA_COUNT] = {
    [MRIYA_HULL] = { .name = "Fuselage", .note = "84 Meters From Nose to Tail",
        .story = "Its Designers Took the An-124, Already a Giant, and Made It Longer, With One More Engine on Each Side. It Could Take Off With 640 Tonnes, as Much as Eight Airliners Full of People." },
    [MRIYA_NOSE] = { .name = "Nose Door", .note = "It Swings Up Like a Visor", .side = SIDE_BACK, .away = { 0, 5.0f, -13.0f },
        .story = "To Load, the Nose Opens and the Front Wheels Kneel Until the Ramp Touches the Ground. Trucks Then Drive In. This Model Has No Door at the Back, and That Saved Weight for the Space Shuttle." },
    [MRIYA_RADAR] = { .name = "Radar", .note = "For the Weather and the Ground", .away = { 0, 0, -10.0f },
        .story = "The Two Bumps of the Nose Hold Different Radars. One Looks for Storms Ahead and the Other Draws the Coast and the Rivers, Which Was Useful Before Satellites Told Everyone Where They Were." },
    [MRIYA_DECK] = { .name = "Crew Deck", .note = "Six People and Their Beds", .away = { 0, 12.0f, -4.0f },
        .story = "Two Pilots, Two Flight Engineers, a Navigator and a Radio Operator Worked Above the Hold. Behind Them There Were Beds and a Kitchen, Because One Delivery Could Last for Several Days." },
    [MRIYA_SPINE] = { .name = "Back Fairing", .note = "Here Rode the Buran", .away = { 0, 8.0f, 2.0f },
        .story = "The Soviet Union Built This Aircraft to Carry Its Space Shuttle, the Buran, on Two Struts Above the Wing. In 1989 It Took the Shuttle to Paris, and at the Air Show Nobody Looked at Anything Else." },
    [MRIYA_AILERONS] = { .name = "Ailerons", .note = "At the End of 88 Meters", .away = { 16.0f, 0, 8.0f }, .pair = true,
        .story = "From the Cockpit Nobody Can See the Tips. On Narrow Taxiways, People Walked Beside Them to Check That They Did Not Touch a Lamp. A Roll Begins Slowly, and It Takes Just as Long to Stop." },
    [MRIYA_FLAPS] = { .name = "Flaps", .note = "They Hold 400 Tonnes at 240 km/h", .away = { 12.5f, 0, 8.0f }, .pair = true,
        .story = "When They Slide Back and Down, the Wing Takes the Shape of a Hook and Holds the Weight of the Aircraft at Less Than Half Its Cruise Speed. It Needs a Runway of Three Kilometers When It Is Full." },
    [MRIYA_WINGS] = { .name = "Wings", .note = "A Center Section Added", .away = { 12.5f, 0, 0 }, .pair = true,
        .story = "They Are Those of the An-124 With a New Piece Near the Body, Where the Two Extra Engines Hang. They Hold Over 300 Tonnes of Fuel and Point Down, and That Makes a High Wing More Agile." },
    [MRIYA_NACELLES] = { .name = "Nacelles", .note = "Six in a Row", .metal = true, .away = { 12.5f, -6.5f, -7.0f }, .pair = true,
        .story = "Below a High Wing the Engines Are Far From the Ground, and Stones Do Not Get In. The Captain Had Six Levers in One Hand, and an Engineer Took Care of the Dials of the Six." },
    [MRIYA_ENGINES] = { .name = "Engines", .note = "Progress D-18T, 230 kN Each", .metal = true, .away = { 12.5f, -6.5f, -21.0f }, .pair = true,
        .story = "They Come From Zaporizhzhia, in Ukraine. Together They Push With the Strength of Nearly 140 Tonnes. In Cruise They Drink Around 15 Tonnes of Fuel in an Hour." },
    [MRIYA_FINS] = { .name = "Twin Fins", .note = "Away From the Shuttle", .away = { 9.0f, 0, 11.0f }, .pair = true,
        .story = "With a Shuttle on the Back, a Fin in the Middle Would Only Receive Broken Air. So the Designers Put Two at the Ends of the Tailplane, Where the Wind Arrives Clean." },
    [MRIYA_TAILPLANE] = { .name = "Tailplane", .note = "32 Meters, as Wide as an Airliner", .away = { 6.5f, 0, 11.0f }, .pair = true,
        .story = "It Is Almost as Wide as the Whole A320, and It Also Carries the Weight of Both Fins. Before It, the An-124 Had a Single Fin and a Tail With a Ramp." },
    [MRIYA_TAIL] = { .name = "Rear Fuselage", .note = "It Curves Up", .away = { 0, 0, 7.5f },
        .story = "The Aircraft Leans Back on Takeoff, and the Curve Keeps the Tail Away From the Runway. In 2001 It Carried 253 Tonnes on One Flight, Four Tanks of War, and Broke More Than 100 Records in a Day." },
    [MRIYA_GEAR] = { .name = "Landing Gear", .note = "32 Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -12.0f, 0 },
        .story = "Seven Pairs Stand in Line on Each Side, and the Last Ones Steer, or the Aircraft Could Not Turn on a Normal Airport. A Complete Set of Tires Lasted for About 90 Landings." },
    [MRIYA_CARGO] = { .name = "Cargo", .note = "A Hold of 43 Meters", .away = { 0, 21.0f, 0 },
        .story = "It Is Longer Than the First Flight of the Wright Brothers. A Generator of 187 Tonnes Flew Here in 2009, the Heaviest Single Piece Ever. In 2020 It Brought Masks and Medicines From China to Europe." },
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
    .story = "Mriya Means Dream in Ukrainian. Only One Ever Flew. It Rested for Seven Years When the Soviet Union Ended, and Then Became the Truck for Whatever Did Not Fit Anywhere Else. It Was Destroyed in Its Hangar Near Kyiv in February 2022.",
    .pieces = mriyaPieces, .pieceCount = MRIYA_COUNT, .rules = mriyaRules, .ruleCount = COUNT_OF(mriyaRules), .cuts = { -31.8f, 20.8f }, .cutCount = 2, .frameGap = 2.6f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddMriyaMachines };
