// The pieces of the first aircraft in the hangar and their stories. The later
// ones are in kit_jets.c, kit_giants.c and kit_classics.c. To add a piece,
// write it in the list of its aircraft, and then the rules that find its
// triangles or the function that builds it.
#include <math.h>
#include <stddef.h>

#include "kit_rules.h"

void AddSeats(MeshBuilder *b, const ShapeLog *log, Color color, SeatKind kind) {
    b->transform = MatrixIdentity();
    for (int i = 0; i < log->seatCount; i++) AddPilotSeat(b, log->seats[i], color, kind);
}

void Place(MeshBuilder *b, float x, float y, float z, float scale) { b->transform = MatrixMultiply(MatrixScale(scale, scale, scale), MatrixTranslate(x, y, z)); }

// --- Cessna 172 ------------------------------------------------------------

enum { CESSNA_CABIN, CESSNA_PROPELLER, CESSNA_COWLING, CESSNA_ENGINE, CESSNA_AILERONS, CESSNA_FLAPS, CESSNA_WINGS, CESSNA_FIN, CESSNA_TAILPLANE, CESSNA_TAIL, CESSNA_GEAR, CESSNA_PANEL, CESSNA_SEATS, CESSNA_COUNT };

static const PieceDef cessnaPieces[CESSNA_COUNT] = {
    [CESSNA_CABIN] = { .name = "Cabin", .note = "Aluminum Sheet Over Frames",
        .story = "The High Wing Leaves the View of the Ground Free, and That Is Why Photographers and Beginners Like This Aircraft. The Rear Window Arrived in 1963. Cessna Called It Omni-Vision." },
    [CESSNA_PROPELLER] = { .name = "Propeller", .note = "Two Blades, Fixed Pitch", .away = { 0, 0, -3.6f }, .turns = 3.0f,
        .story = "It Is a Single Piece of Aluminum. The Blades Twist Because Their Tips Travel Much Faster Than Their Roots. With Less Angle Outside, Every Part of the Blade Pulls With a Similar Strength." },
    [CESSNA_COWLING] = { .name = "Cowling", .note = "The Cover of the Engine", .side = SIDE_BACK, .away = { 0, 1.7f, -1.5f },
        .story = "Air Enters Through the Two Holes in Front, Goes Down Between the Cylinders and Leaves Below. The Small Door on the Right Side Is for the Pilot, Who Checks the Oil Before Each Flight." },
    [CESSNA_ENGINE] = { .name = "Engine", .note = "Lycoming IO-360, Flat Four, 180 hp", .metal = true, .away = { 0, 0, -1.7f },
        .story = "Since 1968 Most of the 172s Fly With Lycoming Engines. Each Cylinder Has Two Spark Plugs, and Two Magnetos Feed Them. They Need No Battery, So the Engine Keeps Running Even If All the Electricity Fails." },
    [CESSNA_AILERONS] = { .name = "Ailerons", .note = "They Roll the Aircraft", .away = { 2.4f, 1.6f, 1.5f }, .pair = true,
        .story = "Aileron Is French for Little Wing. When One Goes Up, Its Nose Comes Out Below the Wing and Slows That Side a Little. This Helps the Aircraft to Turn Without Sliding." },
    [CESSNA_FLAPS] = { .name = "Flaps", .note = "Down for Takeoff and Landing", .away = { 1.5f, 1.6f, 1.5f }, .pair = true,
        .story = "They Slide Back and Down, So the Wing Grows and Curves More. The Aircraft Can Then Fly Slower. Until 1964 the Pilot Pulled a Long Lever on the Floor. Since Then an Electric Motor Does the Work." },
    [CESSNA_WINGS] = { .name = "Wings", .note = "NACA 2412 Airfoil, Braced by a Strut", .away = { 1.5f, 1.6f, 0 }, .pair = true,
        .story = "The Strut Carries a Good Part of the Load, and Because of That the Wing Can Be Light. The Tanks Are Inside, Above the Engine, So Gravity Brings the Fuel Down. The Airfoil Dates From the 1930s." },
    [CESSNA_FIN] = { .name = "Fin and Rudder", .note = "They Keep the Nose Straight", .away = { 0, 1.3f, 2.3f },
        .story = "The First 172 Had a Square, Upright Tail. This One Leans Back Since 1960, Mostly Because It Looked Faster. The Rudder Moves With the Pedals Through Steel Cables." },
    [CESSNA_TAILPLANE] = { .name = "Tailplane", .note = "Stabilizer, Elevators and Trim Tab", .away = { 0.8f, 0, 2.7f }, .pair = true,
        .story = "It Pushes Down, Not Up, to Balance the Weight of the Engine. The Small Tab on the Right Elevator Holds the Nose Where the Pilot Wants It, So the Hands Can Rest." },
    [CESSNA_TAIL] = { .name = "Tail Cone", .note = "Thin Skin That Carries the Load", .away = { 0, 0, 1.5f },
        .story = "Behind the Bags There Is Almost Nothing. The Thin Sheet and a Few Frames Bear All the Strength of the Tail, and the Cables of the Rudder and the Elevators Run Through the Empty Space." },
    [CESSNA_GEAR] = { .name = "Landing Gear", .note = "Spring Steel Legs", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.5f, 0 },
        .story = "The Main Legs Have No Shock Absorbers. They Are Springs of Steel That Bend, an Idea of the Racing Pilot Steve Wittman. The Nose Wheel Made Landings So Easy That Cessna Sold It as Land-O-Matic." },
    [CESSNA_PANEL] = { .name = "Instrument Panel", .note = "Two Yokes and the Main Instruments", .side = SIDE_BACK, .metal = true, .away = { 0, 1.9f, -0.9f },
        .story = "The Main Instruments Sit in Nearly the Same Order in Every Aircraft. The Royal Air Force Chose It in the 1930s, So That a Pilot Could Change Aircraft and Still Find Each One Without Looking for It." },
    [CESSNA_SEATS] = { .name = "Seats", .note = "Four Places on Rails", .away = { 0, 2.7f, 0.2f },
        .story = "The Front Seats Move on Rails, for Short and Tall Pilots. In Some Accidents a Seat Slid Back During Takeoff and Took the Pilot Away From the Controls. A Second Lock Stops It Now." },
};

static const KitRule cessnaRules[] = {
    { CESSNA_PROPELLER, KIND(PROPELLER), ANY }, { CESSNA_AILERONS, KIND(AILERON), ANY }, { CESSNA_FLAPS, KIND(FLAP), ANY },
    { CESSNA_TAILPLANE, KIND(ELEVATOR), ANY }, { CESSNA_FIN, KIND(RUDDER), ANY }, { CESSNA_SEATS, KIND(SEAT), ANY }, { CESSNA_PANEL, KIND(COCKPIT), ANY },
    { CESSNA_COWLING, HULL(0), 0, 9, -9, 9, -9, -0.70f }, { CESSNA_TAIL, HULL(0), 0, 9, -9, 9, 2.35f, 9 },
    { CESSNA_TAILPLANE, KIND(WING) | KIND(OTHER), 0.10f, 9, 0.30f, 0.50f, 4.2f, 9 }, { CESSNA_FIN, KIND(WING) | KIND(OTHER), 0, 0.6f, 0.30f, 9, 2.6f, 9 },
    { CESSNA_WINGS, KIND(WING), 0.28f, 9, 0.7f, 9, -1, 2 }, { CESSNA_COWLING, KIND(OTHER), 0.12f, 0.35f, -0.8f, -0.4f, -1.5f, -1.2f },
    { CESSNA_GEAR, KIND(OTHER), 0, 2, -9, -0.44f, -9, 2 }, { CESSNA_WINGS, KIND(OTHER), 0.66f, 9, -0.30f, 9, -2, 3 },
    { CESSNA_PANEL, KIND(OTHER), 0, 0.45f, 0.10f, 0.40f, -0.46f, -0.05f }, { CESSNA_COWLING, KIND(OTHER), 0, 2, -9, 9, -9, -0.72f }, { CESSNA_TAIL, KIND(OTHER), 0, 9, -9, 9, 2.35f, 9 },
};

static void AddCessnaMachines(MeshBuilder *pieces, const ShapeLog *log) {
    Place(&pieces[CESSNA_ENGINE], 0.0f, -0.05f, -2.06f, 1.0f);
    AddFlatEngine(&pieces[CESSNA_ENGINE], 2);
    MeshBuilder *wings = &pieces[CESSNA_WINGS];
    for (int side = -1; side <= 1; side += 2) AddTank(wings, (Vector3){ 1.35f * (float)side, 1.06f, 0.02f }, (Vector3){ 1.30f, 0.13f, 0.60f }, (Color){ 168, 172, 178, 255 });
    AddSeats(&pieces[CESSNA_SEATS], log, (Color){ 86, 72, 62, 255 }, SEAT_LIGHT);
}

// --- Extra 300 -------------------------------------------------------------

enum { EXTRA_SKIN, EXTRA_PROPELLER, EXTRA_COWLING, EXTRA_ENGINE, EXTRA_CANOPY, EXTRA_SIGHT, EXTRA_AILERONS, EXTRA_WINGS, EXTRA_FIN, EXTRA_TAILPLANE, EXTRA_GEAR, EXTRA_SEATS, EXTRA_FRAME, EXTRA_COUNT };

static const PieceDef extraPieces[EXTRA_COUNT] = {
    [EXTRA_SKIN] = { .name = "Fuselage Skin", .note = "Panels and Fabric",
        .story = "The Skin Only Gives the Shape. Light Panels Cover the Front and Fabric Covers the Tail, and All of Them Come Off Quickly, Because After a Season of Aerobatics Somebody Has to Look at the Steel Inside." },
    [EXTRA_PROPELLER] = { .name = "Propeller", .note = "Three Blades, Constant Speed", .away = { 0, 0, -3.4f }, .turns = 3.0f,
        .story = "The Blades Have a Heart of Wood Under a Hard Composite Skin. They Turn on Themselves, So the Engine Always Runs at the Same Speed. During a Dive They Stop It From Racing." },
    [EXTRA_COWLING] = { .name = "Cowling", .note = "Composite Cover With Gills", .side = SIDE_BACK, .away = { 0, 1.5f, -1.5f },
        .story = "A Big Engine in a Slow, Turning Aircraft Gets Very Hot. The Slots on the Sides Let the Hot Air Out, and the Round Front Leaves Only the Holes That the Cylinders Need." },
    [EXTRA_ENGINE] = { .name = "Engine", .note = "Lycoming AEIO-540, Flat Six, 300 hp", .metal = true, .away = { 0, 0, -1.7f },
        .story = "The Letters AE Mean That It Was Made for Aerobatics. A Valve With a Steel Ball Always Finds the Side Where the Oil Is, So the Engine Gets Its Oil Also When It Flies Upside Down." },
    [EXTRA_CANOPY] = { .name = "Canopy", .note = "One Piece for Both Seats", .away = { 0, 2.3f, 0 },
        .story = "It Has No Frames in the Middle, Because the Pilot Searches for the Horizon in Every Direction, Also Above the Head. It Opens to the Right as a Single Piece." },
    [EXTRA_SIGHT] = { .name = "Sighting Frame", .note = "A Ruler for the Sky", .away = { 2.6f, 0, 0 }, .pair = true,
        .story = "It Has No Use for the Flight Itself. The Pilot Looks at the Wingtip and Compares These Bars With the Horizon. That Is How a Climb Is Exactly Vertical, and the Judges Can Tell the Difference." },
    [EXTRA_AILERONS] = { .name = "Ailerons", .note = "With Plates That Help the Pilot", .away = { 1.4f, 0, 1.2f }, .pair = true,
        .story = "They Fill Almost the Whole Wing, So a Complete Roll Takes About a Second. The Plates Below Catch the Air When the Ailerons Move and Push With the Pilot. Without Them the Stick Would Be Too Heavy." },
    [EXTRA_WINGS] = { .name = "Wings", .note = "Carbon Fiber, Up to 10 g", .away = { 1.4f, 0, 0 }, .pair = true,
        .story = "Both Faces of the Wing Have the Same Curve, and for That Reason the Aircraft Flies Equally Well Upside Down. The Earlier Extra 230 Had a Wing of Wood. The Carbon One Stands Ten Times the Weight of the Aircraft." },
    [EXTRA_FIN] = { .name = "Fin and Rudder", .note = "More Rudder Than Fin", .away = { 0, 1.2f, 1.6f },
        .story = "The Rudder Is Larger Than the Part That Stays Still. It Has to Turn the Aircraft When It Hangs From Its Propeller and Hardly Moves, and Hold the Nose Up When It Flies on Its Side." },
    [EXTRA_TAILPLANE] = { .name = "Tailplane", .note = "Stabilizer and Elevators", .away = { 1.0f, 0, 1.6f }, .pair = true,
        .story = "The Elevators Take the Nose From Level to Vertical in a Moment. They Work So Well That a Careless Pull May Press the Pilot Into the Seat With Eight Times the Normal Weight." },
    [EXTRA_GEAR] = { .name = "Landing Gear", .note = "Composite Spring and Tail Wheel", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.3f, 0 },
        .story = "Both Legs Are One Arch That Bends Like a Bow. With the Small Wheel at the Back the Aircraft Is Lighter, but During the Taxi the Nose Hides the Ground, and Pilots Have to Zigzag to See." },
    [EXTRA_SEATS] = { .name = "Seats", .note = "Two in Line", .away = { 0, 1.4f, 0 },
        .story = "They Lean Back, So That the Blood Has a Shorter Way Up to the Head in a Hard Turn. A Pilot Who Flies Alone Sits Behind, Where the Weight Belongs." },
    [EXTRA_FRAME] = { .name = "Steel Frame", .note = "Welded Tubes", .away = { 0, -2.6f, 0.6f },
        .story = "This Is the Real Body of the Aircraft. Builders Have Welded Frames of Steel Tubes Since the First World War. They Weigh a Little More Than Other Solutions, but They Bend Before They Break and Are Easy to Repair." },
};

static const KitRule extraRules[] = {
    { EXTRA_PROPELLER, KIND(PROPELLER), ANY }, { EXTRA_AILERONS, KIND(AILERON), ANY }, { EXTRA_TAILPLANE, KIND(ELEVATOR), ANY }, { EXTRA_FIN, KIND(RUDDER), ANY },
    { EXTRA_SEATS, KIND(SEAT) | KIND(COCKPIT), ANY }, { EXTRA_CANOPY, HULL(1), ANY }, { EXTRA_COWLING, HULL(0), 0, 9, -9, 9, -9, -1.05f },
    { EXTRA_CANOPY, KIND(OTHER), 0.30f, 0.40f, 0.40f, 0.50f, -0.3f, 1.1f }, { EXTRA_SIGHT, KIND(OTHER), 3.94f, 9, -1, 1, -1, 1 },
    { EXTRA_AILERONS, KIND(OTHER), 2.1f, 2.6f, -0.30f, -0.07f, 0, 1 }, { EXTRA_COWLING, KIND(OTHER), 0, 0.25f, -0.9f, -0.42f, -1.45f, -0.5f },
    { EXTRA_GEAR, KIND(OTHER), 0.2f, 2, -9, -0.40f, -2, 1 }, { EXTRA_GEAR, KIND(OTHER), 0, 0.12f, -9, 0.06f, 3.7f, 9 },
    { EXTRA_TAILPLANE, KIND(WING) | KIND(OTHER), 0.16f, 9, 0.05f, 0.32f, 3.3f, 9 }, { EXTRA_FIN, KIND(WING) | KIND(OTHER), 0, 0.2f, 0.18f, 9, 3.2f, 9 },
    { EXTRA_WINGS, KIND(WING) | KIND(OTHER), 0.36f, 9, -0.4f, 0.4f, -1, 2 }, { EXTRA_COWLING, KIND(OTHER), 0, 9, -9, 9, -9, -1.2f },
};

static void AddExtraMachines(MeshBuilder *pieces, const ShapeLog *log) {
    Place(&pieces[EXTRA_ENGINE], 0.0f, 0.02f, -2.08f, 0.92f);
    AddFlatEngine(&pieces[EXTRA_ENGINE], 3);
    // Four long tubes, with others across them.
    MeshBuilder *b = &pieces[EXTRA_FRAME];
    const Section *hull = log->hulls[0].sections;
    int count = log->hulls[0].count;
    enum { BAYS = 9 };
    static const float corners[4] = { 48.0f, 132.0f, 228.0f, 312.0f };
    Vector3 joints[BAYS + 1][4] = { 0 };
    for (int i = 0; i <= BAYS; i++) {
        float z = Lerp(-0.95f, 4.0f, (float)i / (float)BAYS);
        for (int k = 0; k < 4; k++) {
            joints[i][k] = GetHullPoint(hull, count, z, corners[k] * DEG2RAD);
            joints[i][k].x *= 0.86f;
            joints[i][k].y = joints[i][k].y * 0.86f + 0.01f;
            if (z < 1.6f && k < 2) joints[i][k].y = fminf(joints[i][k].y, 0.27f);        // Below the edge of the cockpit.
        }
    }
    for (int i = 0; i <= BAYS; i++) {
        for (int k = 0; k < 4; k++) {
            Vector3 at = joints[i][k], next = joints[i][(k + 1) % 4];
            SetPaint(b, (Color){ 172, 178, 186, 255 }, 0.6f);
            bool cockpit = k == 0 && i > 0 && i < 5;
            if (!cockpit) AddTube(b, at, next, 0.011f, 0.011f, 7, false);
            if (i < BAYS) {
                AddTube(b, at, joints[i + 1][k], 0.016f, 0.016f, 8, false);
                if (!(k == 0 && i < 5)) AddTube(b, i % 2 == 0 ? at : next, joints[i + 1][i % 2 == 0 ? (k + 1) % 4 : k], 0.009f, 0.009f, 6, false);
            }
            SetPaint(b, (Color){ 132, 124, 116, 255 }, 0.4f);      // The welds.
            AddEllipsoid(b, at, (Vector3){ 0.022f, 0.022f, 0.022f }, 5, 8);
        }
    }
    AddTank(b, (Vector3){ 0, -0.12f, -0.62f }, (Vector3){ 0.46f, 0.34f, 0.40f }, (Color){ 186, 190, 196, 255 });
    AddSeats(&pieces[EXTRA_SEATS], log, (Color){ 52, 56, 64, 255 }, SEAT_METAL);
}

// --- Spitfire --------------------------------------------------------------

enum { SPITFIRE_FUSELAGE, SPITFIRE_PROPELLER, SPITFIRE_COWLING, SPITFIRE_ENGINE, SPITFIRE_CANOPY, SPITFIRE_AILERONS, SPITFIRE_RADIATORS, SPITFIRE_WINGS, SPITFIRE_GUNS, SPITFIRE_FIN, SPITFIRE_TAILPLANE, SPITFIRE_GEAR, SPITFIRE_COCKPIT, SPITFIRE_TANKS, SPITFIRE_COUNT };

static const PieceDef spitfirePieces[SPITFIRE_COUNT] = {
    [SPITFIRE_FUSELAGE] = { .name = "Fuselage", .note = "Aluminum Shell",
        .story = "The Skin Itself Carries the Load, Which Was New for Most British Factories in 1936. Its Round Shapes Took Far More Hours of Work Than Those of Its Rival, the Bf 109." },
    [SPITFIRE_PROPELLER] = { .name = "Propeller", .note = "Four Blades of Pressed Wood", .away = { 0, 0, -4.4f }, .turns = 3.0f,
        .story = "The First Spitfire Had Two Blades That Could Not Move. Each Stronger Engine Asked for More of Them: Three, Four and Then Five. The Last Ones Had Six, in Two Groups That Turned in Opposite Directions." },
    [SPITFIRE_COWLING] = { .name = "Engine Covers", .note = "Panels With Quick Fasteners", .side = SIDE_BACK, .away = { 0, 2.0f, -1.6f },
        .story = "A Crew on the Ground Could Open the Panels, Fill the Tanks and Load the Guns in a Few Minutes. In the Summer of 1940 Some Squadrons Repeated It Four or Five Times a Day." },
    [SPITFIRE_ENGINE] = { .name = "Merlin Engine", .note = "Rolls-Royce V12, 27 Liters", .metal = true, .away = { 0, 0, -2.0f },
        .story = "Its Name Comes From a Small Falcon, Not From the Wizard. In This Version Two Compressors Work One After the Other, and It Breathes Well at 9,000 Meters. The Exhausts Point Back, and Their Gas Also Pushes the Aircraft." },
    [SPITFIRE_CANOPY] = { .name = "Canopy", .note = "Curved Glass and a Mirror", .away = { 0, 1.9f, 0 },
        .story = "The First Canopy Was Flat, and Tall Pilots Hit It With Their Heads. The New One Bulges on All Sides. A Pilot Could Then Turn Around and Look Behind, and That Saved Many Lives." },
    [SPITFIRE_AILERONS] = { .name = "Ailerons", .note = "Metal Since 1941", .away = { 1.8f, 0, 1.4f }, .pair = true,
        .story = "At First They Had a Cover of Fabric. In a Fast Dive It Swelled, and the Stick Became Nearly Impossible to Move. Thin Sheets of Metal Solved It, and Pilots Lined Up to Change Theirs." },
    [SPITFIRE_RADIATORS] = { .name = "Radiators", .note = "One Below Each Wing", .away = { 1.8f, -1.3f, 0.4f }, .pair = true,
        .story = "The Air That Cools the Engine Gets Hot and Grows, So It Leaves Faster Than It Entered. This Small Push Pays for Most of the Drag of the Radiator. The Engineer F. W. Meredith Described It in 1935." },
    [SPITFIRE_WINGS] = { .name = "Elliptical Wings", .note = "The Shape That Everybody Knows", .away = { 1.8f, 0, 0 }, .pair = true,
        .story = "The Designers Wanted a Very Thin Wing That Still Had Room for the Wheels and the Guns. An Ellipse Is Wide Where They Go and Spreads the Lift Well. It Was Beautiful, and Very Slow to Build." },
    [SPITFIRE_GUNS] = { .name = "Guns", .note = "Hispano Cannon and Browning Machine Guns", .away = { 1.8f, 1.2f, -1.6f }, .pair = true,
        .story = "The First Cannons Lay on Their Sides to Fit in the Wing, and They Jammed So Often That in 1940 a Squadron Asked for Its Old Machine Guns Back. Standing Up, With a Bulge on the Wing, They Worked." },
    [SPITFIRE_FIN] = { .name = "Fin and Rudder", .note = "One Piece With the Tail", .away = { 0, 1.4f, 1.9f },
        .story = "More Power in the Nose Needs More Surface in the Tail, So the Fin Grew With Each New Engine. The Colors on It Let Friends Know at a Glance Who Was in Front of Their Guns." },
    [SPITFIRE_TAILPLANE] = { .name = "Tailplane", .note = "Stabilizer and Elevators", .away = { 1.2f, 0, 1.9f }, .pair = true,
        .story = "The Elevators of the Spitfire Were Very Light. A New Pilot Had to Learn to Use Only the Fingers, Because a Strong Pull Could Stall the Wing. It Warned With a Shake Before It Did." },
    [SPITFIRE_GEAR] = { .name = "Landing Gear", .note = "It Folds Outward", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.6f, 0 },
        .story = "The Legs Hang Near the Body, So the Wheels Are Close Together and the Aircraft Sways on the Ground. On the First Ones the Pilot Raised Them With a Hand Pump, and the Nose Went Up and Down With Each Stroke." },
    [SPITFIRE_COCKPIT] = { .name = "Cockpit", .note = "Seat, Gunsight and Panel", .away = { 0, 1.2f, 0.7f },
        .story = "Many of the Seats Were Not Metal but Paper Pressed With Resin, to Save Aluminum. The Sight Showed a Ring of Light on a Glass, and the Pilot Could Choose the Size of the Enemy Wings." },
    [SPITFIRE_TANKS] = { .name = "Fuel Tanks", .note = "385 Liters in Front of the Pilot", .away = { 0, -1.4f, -0.4f },
        .story = "Two Tanks Sit Between the Engine and the Instruments. The Fuel Lasted a Little More Than an Hour, Enough to Defend the Island but Not to Reach Berlin. A Rubber Cover Closed the Holes of the Bullets." },
};

static const KitRule spitfireRules[] = {
    { SPITFIRE_PROPELLER, KIND(PROPELLER), ANY }, { SPITFIRE_AILERONS, KIND(AILERON), ANY }, { SPITFIRE_TAILPLANE, KIND(ELEVATOR), ANY }, { SPITFIRE_FIN, KIND(RUDDER), ANY },
    { SPITFIRE_GEAR, KIND(GEAR), ANY }, { SPITFIRE_COCKPIT, KIND(SEAT) | KIND(COCKPIT), ANY }, { SPITFIRE_CANOPY, HULL(1), ANY }, { SPITFIRE_COWLING, HULL(2), ANY }, { SPITFIRE_RADIATORS, HULL(3), ANY },
    { SPITFIRE_COWLING, HULL(0), 0, 9, -9, 9, -9, -0.98f }, { SPITFIRE_CANOPY, KIND(OTHER), 0, 0.2f, 0.92f, 1.2f, -0.2f, 0.1f }, { SPITFIRE_COCKPIT, KIND(OTHER), 0, 0.2f, 0.60f, 0.78f, 0, 0.2f },
    { SPITFIRE_ENGINE, KIND(OTHER), 0.30f, 0.60f, 0, 0.35f, -3.1f, -1.6f }, { SPITFIRE_GUNS, KIND(OTHER), 2.0f, 4.4f, -0.3f, 0.3f, -9, -0.98f }, { SPITFIRE_GEAR, KIND(OTHER), 0, 0.2f, -9, 0.05f, 4.5f, 9 },
    { SPITFIRE_TAILPLANE, KIND(WING) | KIND(OTHER), 0.16f, 9, 0.2f, 0.46f, 3.9f, 9 }, { SPITFIRE_FIN, KIND(WING), 0, 0.25f, 0.28f, 9, 3.9f, 9 }, { SPITFIRE_FIN, KIND(OTHER), 0, 0.25f, 0.45f, 9, 3.9f, 9 },
    { SPITFIRE_WINGS, KIND(WING) | KIND(OTHER), 0.46f, 9, -1, 0.5f, -3, 2.2f }, { SPITFIRE_WINGS, KIND(WING), 0.2f, 9, -1, 0, -3, 2.2f },
};

static void AddSpitfireMachines(MeshBuilder *pieces, const ShapeLog *log) {
    Place(&pieces[SPITFIRE_ENGINE], 0.0f, 0.05f, -3.24f, 1.06f);
    AddVeeEngine(&pieces[SPITFIRE_ENGINE], 6);
    MeshBuilder *guns = &pieces[SPITFIRE_GUNS];
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        Place(guns, s * 2.30f, -0.08f, -0.50f, 1.0f);
        AddWingGuns(guns, 0.6f);
        for (int i = 0; i < 2; i++) {
            Place(guns, s * (2.95f + 0.62f * (float)i), 0.0f, -0.52f, 1.0f);
            AddMachineGun(guns);
        }
    }
    MeshBuilder *tanks = &pieces[SPITFIRE_TANKS];
    AddTank(tanks, (Vector3){ 0, 0.30f, -0.55f }, (Vector3){ 0.60f, 0.38f, 0.74f }, (Color){ 176, 180, 170, 255 });
    AddTank(tanks, (Vector3){ 0, -0.17f, -0.55f }, (Vector3){ 0.58f, 0.40f, 0.70f }, (Color){ 134, 92, 66, 255 });
    AddSeats(&pieces[SPITFIRE_COCKPIT], log, (Color){ 104, 50, 36, 255 }, SEAT_METAL);        // The plastic of the real one was reddish.
}

// --- F-16 ------------------------------------------------------------------

enum { F16_FUSELAGE, F16_RADOME, F16_RADAR, F16_CANOPY, F16_SEAT, F16_MISSILES, F16_TANKS, F16_FLAPERONS, F16_WINGS, F16_FIN, F16_STABILATORS, F16_INTAKE, F16_GEAR, F16_GUN, F16_ENGINE, F16_COUNT };

static const PieceDef f16Pieces[F16_COUNT] = {
    [F16_FUSELAGE] = { .name = "Fuselage", .note = "Body and Wing in One Shape",
        .story = "The Body Melts Into the Wing, So It Also Lifts and Has More Room for Fuel. The Aircraft Is Unstable on Purpose. No Person Could Hold It, and a Computer Corrects It Many Times Each Second." },
    [F16_RADOME] = { .name = "Radome", .note = "A Nose That Radio Waves Cross", .side = SIDE_BACK, .away = { 0, 0, -5.2f },
        .story = "Metal Would Stop the Radar, So the Nose Is Made of Glass Fiber. The Thin Tube at the Tip Measures the Speed of the Air, Far From Everything That Could Disturb It." },
    [F16_RADAR] = { .name = "Radar", .note = "AN/APG-68, Flat Antenna", .away = { 0, 0, -2.5f },
        .story = "The Antenna Does Not Make One Wide Beam From a Dish. Hundreds of Slots Send Small Waves That Add Up in One Direction. Two Motors Point It, and It Can Follow Ten Aircraft While It Looks for More." },
    [F16_CANOPY] = { .name = "Canopy", .note = "A Bubble Without a Front Frame", .away = { 0, 2.6f, -0.6f },
        .story = "It Is Thick Polycarbonate, Made to Survive the Blow of a Bird. The Thin Layer of Gold Color Sends Radar Waves Away, Because the Inside of a Cockpit Is One of the Easiest Things to See on a Radar." },
    [F16_SEAT] = { .name = "Ejection Seat", .note = "ACES II, Leaning Back 30 Degrees", .away = { 0, 4.4f, 0.4f },
        .story = "A Pull of the Yellow Handle Fires the Canopy and Then the Seat. It Works Even With the Aircraft Stopped on the Ground. The Angle Helps the Pilot to Stand Turns of 9 g." },
    [F16_MISSILES] = { .name = "Sidewinder Missiles", .note = "AIM-9, Guided by Heat", .metal = true, .away = { 4.0f, 0, -0.6f }, .pair = true,
        .story = "The Name Belongs to a Snake That Feels the Heat of Its Prey. A Small Team in the Desert of California Built It With Little Money, and in 1953 It Hit Its First Target. New Versions Still Fly." },
    [F16_TANKS] = { .name = "Drop Tanks", .note = "1,400 Liters Each", .away = { 2.4f, -1.8f, 0 }, .pair = true,
        .story = "The F-16 Is Small and Thirsty, So It Nearly Always Carries Them. If a Fight Begins, the Pilot Lets Them Fall and the Aircraft Becomes Light and Quick Again." },
    [F16_FLAPERONS] = { .name = "Flaperons", .note = "Flap and Aileron at Once", .away = { 2.4f, 0, 1.6f }, .pair = true,
        .story = "When Both Go Down They Are Flaps, and When They Move Against Each Other They Are Ailerons. The Computer Mixes Both Jobs, and the Pilot Only Says Where to Go." },
    [F16_WINGS] = { .name = "Wings", .note = "With a Front Edge That Moves", .away = { 2.4f, 0, 0 }, .pair = true,
        .story = "The Front Edge Drops by Itself in the Turns, So That the Air Does Not Let Go of the Wing. Each Wing Is Bolted to the Body at a Few Points, and a Team Can Change It in a Day." },
    [F16_FIN] = { .name = "Fin and Rudder", .note = "Carbon Skin on a Long Base", .away = { 0, 2.8f, 1.6f },
        .story = "At High Angles the Body Hides the Fin From the Wind, and for That Reason It Is So Tall. The Boxes at Its Base and Tip Listen for the Radars of Others and Warn the Pilot." },
    [F16_STABILATORS] = { .name = "Stabilators", .note = "The Whole Tail Moves", .away = { 2.0f, 0, 2.2f }, .pair = true,
        .story = "Above the Speed of Sound a Small Elevator Loses Its Strength, So Here All of the Surface Turns. Both Sides Can Also Move in Opposite Directions and Help the Aircraft to Roll." },
    [F16_INTAKE] = { .name = "Air Intake", .note = "No Moving Parts", .side = SIDE_BACK, .away = { 0, -1.9f, -1.0f },
        .story = "Faster Fighters Have Doors Inside That Change the Shape of the Intake. This One Has None, and It Is Lighter and Cheaper. Below the Body, the Air Also Arrives Straight When the Nose Is High." },
    [F16_GEAR] = { .name = "Landing Gear", .note = "Three Legs Around the Intake", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.4f, 0.4f },
        .story = "The Nose Wheel Is Behind the Mouth of the Intake, So the Stones That It Throws Cannot Enter the Engine. To Fit in Its Narrow Bay, It Turns 90 Degrees and Lies Flat." },
    [F16_GUN] = { .name = "Vulcan Cannon", .note = "M61A1, Six Barrels, 20 mm", .away = { -3.0f, 2.2f, -0.8f },
        .story = "Its Idea Comes From the Gatling Gun of 1862. With Six Barrels Each One Has Time to Cool. It Fires 100 Shots Per Second, and the Drum Holds 511, Which Is About Five Seconds of Fire." },
    [F16_ENGINE] = { .name = "Engine", .note = "General Electric F110, 129 kN", .metal = true, .away = { 0, 0, 6.4f },
        .story = "One Engine Weighs Less and Costs Less Than Two. Its Core Comes From the One of the B-1 Bomber. With the Afterburner on, It Pushes More Than the Whole Aircraft Weighs and Drinks Eight Liters of Fuel Each Second." },
};

static const KitRule f16Rules[] = {
    { F16_FLAPERONS, KIND(AILERON), ANY }, { F16_STABILATORS, KIND(ELEVATOR), ANY }, { F16_FIN, KIND(RUDDER), ANY }, { F16_GEAR, KIND(GEAR), ANY }, { F16_SEAT, KIND(SEAT), ANY }, { F16_ENGINE, KIND(NOZZLE), ANY },
    { F16_INTAKE, HULL(1), ANY }, { F16_CANOPY, HULL(2), ANY }, { F16_TANKS, HULL(3), ANY }, { F16_FIN, HULL(4), ANY },
    { F16_RADOME, HULL(0), 0, 9, -9, 9, -99, -6.0f }, { F16_RADOME, KIND(OTHER), 0, 9, -9, 9, -99, -6.05f },
    { F16_MISSILES, KIND(OTHER) | KIND(WING), 4.725f, 9, -1, 1, -9, 9 }, { F16_MISSILES, KIND(OTHER), 4.55f, 9, -1, 1, -9, 9 }, { F16_TANKS, KIND(WING) | KIND(OTHER), 1.4f, 2.5f, -1.4f, -0.03f, -2, 5 },
    { F16_WINGS, KIND(WING), 0.90f, 9, -0.2f, 0.4f, -1.5f, 3.6f }, { F16_WINGS, KIND(OTHER), 1.05f, 9, -0.4f, 0.4f, -1.5f, 3.6f },
    { F16_FIN, KIND(WING) | KIND(OTHER), 0, 0.3f, 0.60f, 9, 1.5f, 9 }, { F16_STABILATORS, KIND(OTHER), 0.9f, 9, -9, 0.3f, 5.2f, 9 }, { F16_INTAKE, KIND(OTHER), 0, 0.85f, -9, -0.44f, -4.2f, 3.4f }, { F16_INTAKE, KIND(OTHER), 0, 0.9f, -9, -0.25f, -4.2f, -1.9f },
};

static void AddF16Machines(MeshBuilder *pieces, const ShapeLog *log) {
    Place(&pieces[F16_RADAR], 0, 0.19f, -6.55f, 1.0f);
    AddRadar(&pieces[F16_RADAR], 0.29f, 0.95f);
    Place(&pieces[F16_GUN], -0.62f, 0.28f, -3.30f, 1.0f);
    AddRotaryCannon(&pieces[F16_GUN], 1.88f);
    static const Turbine f110 = { .fanRadius = 0.49f, .coreRadius = 0.34f, .turbineRadius = 0.40f, .fan = 0.75f, .compressor = 1.00f, .burner = 0.34f, .turbine = 0.46f, .tail = 1.75f,
                                  .fanStages = 3, .compressorStages = 9, .turbineStages = 3, .fanBlades = 26, .ductRadius = 0.47f, .afterburner = true, .casing = { 156, 160, 158, 255 } };
    Place(&pieces[F16_ENGINE], 0, 0.05f, 1.60f, 1.0f);
    AddTurbine(&pieces[F16_ENGINE], &f110);
    AddSeats(&pieces[F16_SEAT], log, (Color){ 74, 80, 66, 255 }, SEAT_EJECTION);
}

// --- SR-71 -----------------------------------------------------------------

enum { SR71_FUSELAGE, SR71_NOSE, SR71_CANOPY, SR71_SEATS, SR71_SPIKES, SR71_FINS, SR71_NACELLES, SR71_ENGINES, SR71_ELEVONS, SR71_WINGS, SR71_TRACKER, SR71_CAMERAS, SR71_GEAR, SR71_COUNT };

static const PieceDef sr71Pieces[SR71_COUNT] = {
    [SR71_FUSELAGE] = { .name = "Fuselage", .note = "Titanium Tank With Wings",
        .story = "Most of It Is a Tank for 36 Tonnes of Fuel. On the Ground It Leaked, Because the Panels Only Closed When the Heat Made Them Grow. The Sharp Edges Along the Sides Lift the Nose and Confuse Radars." },
    [SR71_NOSE] = { .name = "Nose", .note = "It Comes Off for Each Mission", .side = SIDE_BACK, .away = { 0, 0, -4.5f },
        .story = "The Crew Could Change the Whole Nose. One Carried a Radar That Drew Maps Through the Clouds, and Another One a Camera That Swept From One Horizon to the Other." },
    [SR71_CANOPY] = { .name = "Canopies", .note = "Glass at 300 Degrees", .away = { 0, 2.8f, 0 },
        .story = "The Front Glass Got So Hot That Its Outer Layer Is Quartz, Joined to the Titanium With Sound Waves. Pilots Warmed Their Food in Tubes by Holding Them Against It." },
    [SR71_SEATS] = { .name = "Ejection Seats", .note = "Pilot in Front, Systems Officer Behind", .away = { 0, 5.0f, 0.8f },
        .story = "Both Wore a Pressure Suit, Like Astronauts. In 1966 an SR-71 Broke Apart at Three Times the Speed of Sound. The Pilot, Bill Weaver, Never Fired His Seat, but the Suit and the Parachute Saved Him." },
    [SR71_SPIKES] = { .name = "Spikes", .note = "Cones That Slow the Air", .metal = true, .away = { 0, 0, -6.5f }, .pair = true,
        .story = "An Engine Cannot Swallow Air That Is Faster Than Sound. The Cones Make the Waves That Slow It Down, and They Move Back 66 Centimeters as the Speed Grows. If One Failed, the Aircraft Gave a Violent Jerk." },
    [SR71_FINS] = { .name = "Fins", .note = "Each One Turns as a Whole", .away = { 1.6f, 3.6f, 1.6f }, .pair = true,
        .story = "They Lean Inward So That a Radar Gets a Weaker Echo From the Side. There Is No Separate Rudder. All of the Fin Turns on a Post Above the Engine." },
    [SR71_NACELLES] = { .name = "Nacelles", .note = "Half of the Engine Is Outside It", .away = { 1.6f, 2.6f, 0 }, .pair = true,
        .story = "At Full Speed the Engine Itself Gives a Small Part of the Push. Most of It Comes From the Air That the Spike Squeezes and the Nozzle Lets Go. The Outer Half Opens With the Wing, Like a Door." },
    [SR71_ENGINES] = { .name = "J58 Engines", .note = "Pratt & Whitney, 145 kN", .metal = true, .away = { 1.6f, 0, 9.0f }, .pair = true,
        .story = "Six Thick Pipes Take Air From the Middle of the Compressor Straight to the Afterburner, Which Stayed Lit for Hours. The Fuel Hardly Burned, So a Green Flash of a Chemical That Burns in Air Started It." },
    [SR71_ELEVONS] = { .name = "Elevons", .note = "Elevator and Aileron at Once", .away = { 1.6f, -0.6f, 3.4f }, .pair = true,
        .story = "An Aircraft Without a Tailplane Needs Surfaces That Do Both Jobs. They Move Little and Slowly. At This Speed, One Turn Could Take the Aircraft Across the Whole of Belgium." },
    [SR71_WINGS] = { .name = "Wings", .note = "Grooves for the Heat", .away = { 1.6f, -0.6f, 0 }, .pair = true,
        .story = "The Skin Has Grooves Along the Wing. When It Grew With the Heat They Became a Little Deeper, and the Wing Kept Its Shape. Much of the Titanium Came From the Soviet Union, Bought Through Companies That Hid the Buyer." },
    [SR71_TRACKER] = { .name = "Star Tracker", .note = "It Finds the Way by the Stars", .away = { 0, 2.4f, 0.6f },
        .story = "Satellites Could Not Guide Anybody Yet. A Small Telescope Behind the Cockpit Looked for Stars Through a Round Window, Also in Daylight, and Knew the Position All the Time. The Crews Called It R2-D2." },
    [SR71_CAMERAS] = { .name = "Cameras", .note = "Hidden in the Sharp Edges", .away = { 1.4f, -2.2f, -1.0f }, .pair = true,
        .story = "From 25 Kilometers of Height They Showed the Lines of a Parking Lot. In One Hour the Aircraft Photographed 260,000 Square Kilometers, Half of Spain. The Film Was Developed After Landing." },
    [SR71_GEAR] = { .name = "Landing Gear", .note = "Silver Tires", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.0f, 0 },
        .story = "The Wheels Rested in Bays Surrounded by Hot Fuel. The Rubber Had Aluminum Powder to Send the Heat Away, and Nitrogen Inside. A Set Lasted for About 15 Landings." },
};

static const KitRule sr71Rules[] = {
    { SR71_ELEVONS, KIND(AILERON) | KIND(ELEVATOR), ANY }, { SR71_FINS, KIND(RUDDER), ANY }, { SR71_GEAR, KIND(GEAR), ANY }, { SR71_SEATS, KIND(SEAT), ANY }, { SR71_ENGINES, KIND(NOZZLE), ANY },
    { SR71_CANOPY, HULL(1), ANY }, { SR71_SPIKES, HULL(2), ANY }, { SR71_NACELLES, HULL(3), ANY }, { SR71_NOSE, HULL(0) | KIND(OTHER), 0, 9, -9, 9, -99, -14.4f },
    { SR71_SPIKES, KIND(OTHER), 4.0f, 5.8f, -0.72f, 0.84f, -3.2f, -2.3f }, { SR71_FINS, KIND(WING), 4.2f, 5.4f, 0.72f, 9, 3, 9 }, { SR71_WINGS, KIND(WING), 1.45f, 9, -9, 0.72f, -9, 12 },
    { SR71_NACELLES, KIND(OTHER), 3.8f, 6, -9, 9, -5, 9 }, { SR71_WINGS, KIND(OTHER), 2.3f, 9, -9, 9, -9, 12 },
};

static void AddSR71Machines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine j58 = { .fanRadius = 0.70f, .coreRadius = 0.62f, .turbineRadius = 0.64f, .fan = 0.10f, .compressor = 2.05f, .burner = 0.85f, .turbine = 0.62f, .tail = 2.45f,
                                 .fanStages = 0, .compressorStages = 9, .turbineStages = 2, .fanBlades = 0, .bypassPipes = 6, .afterburner = true, .casing = { 150, 148, 146, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[SR71_ENGINES], 4.90f * (float)side, 0.06f, 1.55f, 1.0f);
        AddTurbine(&pieces[SR71_ENGINES], &j58);
        Place(&pieces[SR71_CAMERAS], 0.95f * (float)side, 0.22f, -8.4f, 1.0f);
        AddCameraPack(&pieces[SR71_CAMERAS]);
    }
    Place(&pieces[SR71_TRACKER], 0, 1.00f, -8.6f, 1.0f);
    AddStarTracker(&pieces[SR71_TRACKER]);
    static const Vector3 heads[2] = { { 0.0f, 1.12f, -12.0f }, { 0.0f, 1.16f, -10.4f } };
    pieces[SR71_SEATS].transform = MatrixIdentity();
    for (int i = 0; i < COUNT_OF(heads); i++) AddPilotSeat(&pieces[SR71_SEATS], heads[i], (Color){ 96, 92, 80, 255 }, SEAT_EJECTION);
}

// --- Airbus A320 -----------------------------------------------------------

enum { A320_CABIN, A320_RADOME, A320_RADAR, A320_COCKPIT, A320_SHARKLETS, A320_AILERONS, A320_FLAPS, A320_WINGS, A320_NACELLES, A320_ENGINES, A320_FIN, A320_TAILPLANE, A320_TAIL, A320_APU, A320_GEAR, A320_SEATS, A320_COUNT };

static const PieceDef a320Pieces[A320_COUNT] = {
    [A320_CABIN] = { .name = "Fuselage", .note = "Aluminum Tube, 3.95 Meters Wide",
        .story = "It Is a Little Wider Than Its Rivals, So a Trolley and a Passenger Can Pass Each Other. Ships, Trucks and Aircraft as Large as a Whale Carry Its Sections From Several Countries to the Assembly Lines." },
    [A320_RADOME] = { .name = "Radome", .note = "The Nose That Opens", .side = SIDE_BACK, .away = { 0, 0, -6.0f },
        .story = "It Opens Upward to Reach the Radar. The Metal Strips on It Carry the Lightning to the Body. An Airliner Gets Hit About Once a Year, and Normally the Passengers Only See a Flash." },
    [A320_RADAR] = { .name = "Weather Radar", .note = "It Sees the Rain", .away = { 0, 0, -3.8f },
        .story = "It Does Not Look for Other Aircraft. Drops of Water Return Its Waves, and the Screen Paints the Storms in Green, Yellow and Red. The Pilots Then Go Around the Red Ones." },
    [A320_COCKPIT] = { .name = "Cockpit Section", .note = "Sticks at the Sides", .side = SIDE_BACK, .away = { 0, 0, -2.4f },
        .story = "In 1987 It Was the First Airliner That a Digital System Flies Between the Hands and the Wings. A Small Stick at the Side Took the Place of the Big Wheel, and That Left Room for a Table." },
    [A320_SHARKLETS] = { .name = "Sharklets", .note = "Wingtips, 2.4 Meters Tall", .away = { 8.4f, 2.0f, 0 }, .pair = true,
        .story = "The Air Below the Wing Tries to Escape Around the Tip and Makes a Whirl That Slows the Aircraft. These Tips Weaken It. They Arrived in 2012 and Save Up to Four Percent of the Fuel." },
    [A320_AILERONS] = { .name = "Ailerons", .note = "They Also Calm the Wing", .away = { 7.0f, 0, 3.4f }, .pair = true,
        .story = "If a Gust Bends the Wing, the Computer Raises Both of Them for a Moment to Take the Load Off. The Passengers Feel a Softer Flight and the Metal Gets Less Tired." },
    [A320_FLAPS] = { .name = "Flaps", .note = "Rails Below the Wing", .away = { 5.4f, 0, 3.4f }, .pair = true,
        .story = "Without Them an Airliner Would Need to Land at More Than 300 km/h. They Slide Back on Rails, and the Pointed Covers Below the Wing Hide the Mechanism." },
    [A320_WINGS] = { .name = "Wings", .note = "Built in Wales", .away = { 5.4f, 0, 0 }, .pair = true,
        .story = "Each Wing Leaves the Factory of Broughton Ready to Be Joined. In Flight the Tips Rise More Than One Meter. The Space Between the Spars Is the Main Tank, So the Weight of the Fuel Holds the Wing Down." },
    [A320_NACELLES] = { .name = "Nacelles", .note = "With Doors That Brake", .metal = true, .away = { 5.4f, -2.2f, -3.2f }, .pair = true,
        .story = "After Landing, Four Doors on Each One Open and Send the Air of the Fan Forward. This Is the Reverse Thrust That Makes So Much Noise on the Runway. The Engine Itself Never Turns Backward." },
    [A320_ENGINES] = { .name = "CFM56 Engines", .note = "General Electric and Safran, 120 kN", .metal = true, .away = { 5.4f, -2.2f, -10.0f }, .pair = true,
        .story = "The Presidents Nixon and Pompidou Had to Agree Before the United States Let Its Core, That of a Bomber, Travel to France. The Fan Moves Most of the Air Around the Engine, and It Gives Most of the Push." },
    [A320_FIN] = { .name = "Fin and Rudder", .note = "Carbon Fiber", .away = { 0, 4.0f, 3.6f },
        .story = "It Is So Large Because of a Bad Day That Almost Never Comes. If One Engine Stops During Takeoff, the Other One Tries to Turn the Aircraft, and the Rudder Has to Hold It Straight." },
    [A320_TAILPLANE] = { .name = "Tailplane", .note = "Carbon Fiber, With Fuel Savings", .away = { 3.0f, 0, 5.0f }, .pair = true,
        .story = "The A320 Was the First Airliner With a Whole Tail of Carbon Fiber. A Long Screw Tilts the Complete Tailplane to Balance the Weight of the Passengers, and the Elevators Do the Quick Movements." },
    [A320_TAIL] = { .name = "Rear Fuselage", .note = "Behind the Pressure Wall", .away = { 0, 0, 3.6f },
        .story = "A Wall Shaped Like a Dish Closes the Cabin Just Behind the Last Seats. From There Back Nobody Could Breathe During the Flight. The Black Boxes Travel Here, Because the Tail Suffers Less in an Accident." },
    [A320_APU] = { .name = "Auxiliary Engine", .note = "The Small Turbine in the Tail", .metal = true, .away = { 0, -2.6f, 7.0f },
        .story = "This Is the Hum That You Hear at the Gate. It Gives Light and Fresh Air While the Main Engines Sleep, and Then the Air Pressure That Starts Them. In Flight It Can Feed the Systems If an Engine Fails." },
    [A320_GEAR] = { .name = "Landing Gear", .note = "Six Wheels for 77 Tonnes", .side = SIDE_LEVEL, .metal = true, .away = { 0, -4.6f, 0 },
        .story = "Sensors in the Legs Tell the Computers That the Aircraft Is on the Ground. Only Then Do the Brakes of the Wing and the Reverse Thrust Work, So That Nobody Can Open Them in the Air by Mistake." },
    [A320_SEATS] = { .name = "Cabin Seats", .note = "Three and Three", .side = SIDE_LEVEL, .away = { 0, 6.4f, 0 },
        .story = "Most Airlines Install Between 150 and 180. Each Seat Must Stand 16 Times Its Weight Before It Moves, and a Full Cabin Has to Be Empty in 90 Seconds With Half of the Doors Closed." },
};

static const KitRule a320Rules[] = {
    { A320_AILERONS, KIND(AILERON), ANY }, { A320_FLAPS, KIND(FLAP), ANY }, { A320_TAILPLANE, KIND(ELEVATOR), ANY }, { A320_FIN, KIND(RUDDER), ANY }, { A320_GEAR, KIND(GEAR), ANY }, { A320_COCKPIT, KIND(SEAT) | KIND(COCKPIT), ANY },
    { A320_NACELLES, HULL(2), ANY }, { A320_ENGINES, HULL(3), ANY }, { A320_RADOME, HULL(0) | KIND(OTHER), 0, 9, -9, 9, -99, -18.0f }, { A320_COCKPIT, HULL(0) | KIND(OTHER), 0, 3, -9, 9, -99, -14.6f }, { A320_TAIL, HULL(0), 0, 9, -9, 9, 10.2f, 99 },
    { A320_TAILPLANE, KIND(WING) | KIND(OTHER), 0.7f, 9, 0.6f, 2.4f, 13, 99 }, { A320_FIN, KIND(WING), 0, 0.8f, 1.2f, 99, 9.0f, 99 }, { A320_FIN, KIND(OTHER), 0, 0.8f, 1.9f, 99, 9.4f, 99 }, { A320_TAIL, KIND(OTHER), 0, 9, -9, 9, 10.2f, 99 },
    { A320_SHARKLETS, KIND(WING) | KIND(OTHER), 16.92f, 99, 0, 9, 0, 99 }, { A320_NACELLES, KIND(WING) | KIND(OTHER), 4.3f, 7.2f, -9, -0.90f, -9, -2.6f }, { A320_ENGINES, KIND(OTHER), 5, 6.5f, -3, -1.4f, -1.4f, 0.2f }, { A320_NACELLES, KIND(WING), 5.6f, 5.9f, -9, -0.9f, -9, 2 },
    { A320_WINGS, KIND(WING), 1.5f, 99, -9, 3, -9, 12 }, { A320_WINGS, KIND(OTHER), 2.1f, 99, -9, 3, -9, 12 },
};

static void AddA320Machines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine cfm56 = { .fanRadius = 0.96f, .coreRadius = 0.40f, .turbineRadius = 0.55f, .fan = 0.55f, .compressor = 0.95f, .burner = 0.32f, .turbine = 0.72f, .tail = 0.35f,
                                   .fanStages = 1, .compressorStages = 9, .turbineStages = 5, .fanBlades = 36, .casing = { 164, 168, 172, 255 } };
    static const Turbine apu = { .fanRadius = 0.2f, .coreRadius = 0.24f, .turbineRadius = 0.22f, .fan = 0.06f, .compressor = 0.34f, .burner = 0.26f, .turbine = 0.24f, .tail = 0.55f,
                                 .fanStages = 0, .compressorStages = 3, .turbineStages = 2, .fanBlades = 0, .casing = { 150, 156, 150, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[A320_ENGINES], 5.75f * (float)side, -2.10f, -4.45f, 1.0f);
        AddTurbine(&pieces[A320_ENGINES], &cfm56);
    }
    Place(&pieces[A320_APU], 0, 1.05f, 15.9f, 1.25f);
    AddTurbine(&pieces[A320_APU], &apu);
    Place(&pieces[A320_RADAR], 0, -0.36f, -18.45f, 1.0f);
    AddRadar(&pieces[A320_RADAR], 0.38f, 0.75f);
    for (int row = 0; row < 26; row++) {
        for (int side = -1; side <= 1; side += 2) {
            Place(&pieces[A320_SEATS], 1.02f * (float)side, -0.62f, -12.6f + 0.84f * (float)row, 1.0f);
            AddSeatRow(&pieces[A320_SEATS], 3, 1.46f, row < 3 ? (Color){ 40, 48, 72, 255 } : (Color){ 44, 92, 158, 255 }, false);
        }
    }
    MeshBuilder *seats = &pieces[A320_SEATS];      // The floor of the cabin.
    seats->transform = MatrixIdentity();
    SetPaint(seats, (Color){ 88, 94, 104, 255 }, 0.15f);
    AddBox(seats, (Vector3){ 0, -0.65f, -2.1f }, (Vector3){ 3.5f, 0.06f, 22.2f });
}

// --- AH-64 Apache ----------------------------------------------------------

enum { APACHE_FUSELAGE, APACHE_ROTOR, APACHE_DOME, APACHE_TURRET, APACHE_GUN, APACHE_MISSILES, APACHE_ROCKETS, APACHE_WINGS, APACHE_COVERS, APACHE_ENGINES, APACHE_TAIL_ROTOR, APACHE_FIN, APACHE_BOOM, APACHE_GEAR, APACHE_SEATS, APACHE_GEARBOX, APACHE_COUNT };

static const PieceDef apachePieces[APACHE_COUNT] = {
    [APACHE_FUSELAGE] = { .name = "Fuselage", .note = "Two Cockpits and Armor",
        .story = "The Gunner Sits in Front and the Pilot Behind and Higher, With a Glass Wall Between Them. If a Shell Explodes in One Cockpit, the Other One Stays Safe. Each of Them Can Fly the Helicopter Alone." },
    [APACHE_ROTOR] = { .name = "Main Rotor", .note = "Four Blades, 14.6 Meters", .away = { 0, 2.2f, 0 }, .turns = 1.0f,
        .story = "Layers of Steel, Glass Fiber and Paper Honeycomb Make Each Blade. It Can Take the Hit of a 23 mm Shell and Fly Home. The Tips Bend Back to Stay Quiet When They Come Near the Speed of Sound." },
    [APACHE_DOME] = { .name = "Longbow Radar", .note = "Above the Rotor", .away = { 0, 4.2f, 0 },
        .story = "The Apache Hides Behind a Hill and Shows Only This Dome. In a Few Seconds It Finds Up to 128 Targets and Orders Them by Danger. Then the Crew Fires Without Ever Leaving Its Cover." },
    [APACHE_TURRET] = { .name = "Sensor Turret", .note = "Eyes for the Day and the Night", .away = { 0, 0.3f, -2.6f },
        .story = "The Upper Camera Sees the Heat and Turns With the Head of the Pilot. A Small Lens in Front of the Right Eye Shows the Image, So Each Eye Sees a Different Thing. Learning It Causes Headaches for Weeks." },
    [APACHE_GUN] = { .name = "Chain Gun", .note = "M230, 30 mm, 10 Shots Per Second", .away = { 0, -2.0f, -1.4f },
        .story = "A Motor and a Chain Move It, Like Those of a Motorcycle, So a Bad Shell Does Not Stop It. It Points Where the Gunner Looks. In a Crash It Folds Up Into the Body, Between the Two Seats." },
    [APACHE_MISSILES] = { .name = "Hellfire Missiles", .note = "Up to 16, Range of 8 km", .metal = true, .away = { 2.8f, -1.6f, 0 }, .pair = true,
        .story = "On January 17, 1991, Eight Apaches Flew at Night Into Iraq and Destroyed Two Radar Stations With Them. Those Were the First Shots of the Gulf War, and They Opened the Way for the Other Aircraft." },
    [APACHE_ROCKETS] = { .name = "Rocket Pods", .note = "19 Hydra Rockets Each", .metal = true, .away = { 1.6f, -2.0f, -0.4f }, .pair = true,
        .story = "They Come From the Rockets That Jets of the 1940s Fired at Bombers. Small Fins Open When They Leave the Tube and Make Them Spin. Alone They Are Not Very Exact, So They Fly in Groups." },
    [APACHE_WINGS] = { .name = "Stub Wings", .note = "Arms for the Weapons", .away = { 1.6f, 0, 0 }, .pair = true,
        .story = "They Carry the Weapons, but They Are Also Real Wings. At High Speed They Lift a Part of the Weight, and the Rotor Can Use Its Strength to Go Forward." },
    [APACHE_COVERS] = { .name = "Engine Covers", .note = "With Exhausts That Hide the Heat", .away = { 1.8f, 1.3f, 1.2f }, .pair = true,
        .story = "Three Exhausts Mix the Hot Gas With Cold Air Before It Leaves, So a Missile That Looks for Heat Sees Much Less. The Doors Open and Become a Platform Where a Mechanic Can Stand." },
    [APACHE_ENGINES] = { .name = "Engines", .note = "Two General Electric T700", .metal = true, .away = { 1.8f, 1.3f, -1.6f }, .pair = true,
        .story = "The Army Remembered the Dust of Vietnam and Asked for an Engine That a Soldier Could Repair in the Field. Ten Common Tools Are Enough. At the Mouth, a Whirl Throws the Sand Out Before It Enters." },
    [APACHE_TAIL_ROTOR] = { .name = "Tail Rotor", .note = "It Stops the Body From Spinning", .away = { 2.0f, 0.8f, 2.8f }, .turns = 1.0f,
        .story = "The Main Rotor Tries to Turn the Whole Helicopter the Other Way, and This One Pushes Against It. The Pedals Change Its Strength, and With That the Crew Points the Nose." },
    [APACHE_FIN] = { .name = "Fin and Stabilator", .note = "A Tail That Tilts by Itself", .away = { 0, 0.6f, 2.8f },
        .story = "The Flat Surface at the Bottom Changes Its Angle With the Speed. During a Slow Flight It Points Down, Out of the Wind of the Rotor, and the Crew Sees Better Over the Nose." },
    [APACHE_BOOM] = { .name = "Tail Boom", .note = "With the Shaft on Top", .away = { 0, 0, 1.6f },
        .story = "The Shaft That Moves the Tail Rotor Runs Along the Top Under a Cover, in Several Pieces With Flexible Joints. They Keep Turning Even When the Boom Bends or a Bullet Goes Through Them." },
    [APACHE_GEAR] = { .name = "Landing Gear", .note = "Made to Crash", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.7f, 0 },
        .story = "It Never Folds, Because It Is the First Thing That Saves the Crew. The Legs, the Floor and the Seats Crush One After the Other, and People Can Survive a Fall at 12 Meters Per Second." },
    [APACHE_SEATS] = { .name = "Armored Seats", .note = "Ceramic and Kevlar", .away = { 0, 1.7f, -1.4f },
        .story = "They Do Not Eject, Because the Rotor Is Above. Plates of a Very Hard Ceramic Protect the Sides and the Back, and in a Crash the Seat Slides Down and Takes the Blow Instead of the Spine." },
    [APACHE_GEARBOX] = { .name = "Main Gearbox", .note = "From 20,000 to 290 Turns Per Minute", .away = { 0, 0.4f, 3.4f },
        .story = "It Takes the Power of Both Engines and Slows It Down for the Rotor. It Must Run for 30 Minutes Without Any Oil. The Outer Mast Stands Still and Holds the Weight, and the Shaft Only Turns Inside." },
};

static const KitRule apacheRules[] = {
    { APACHE_ROTOR, KIND(ROTOR), ANY }, { APACHE_TAIL_ROTOR, KIND(TAIL_ROTOR), ANY }, { APACHE_SEATS, KIND(SEAT) | KIND(COCKPIT), ANY }, { APACHE_COVERS, HULL(2), ANY }, { APACHE_BOOM, HULL(0), 0, 9, -9, 9, 3.0f, 99 },
    { APACHE_DOME, KIND(OTHER), 0, 2, 2.30f, 9, -2, 2 }, { APACHE_TURRET, KIND(OTHER), 0, 0.42f, -0.5f, 0.55f, -9, -4.70f }, { APACHE_FUSELAGE, KIND(OTHER), 0, 0.03f, -0.93f, 0, -4.2f, -3.2f }, { APACHE_GUN, KIND(OTHER), 0, 0.40f, -9, -0.72f, -4.6f, -2.35f },
    { APACHE_WINGS, KIND(OTHER), 1.25f, 9, -0.145f, 0.3f, 0, 0.6f }, { APACHE_MISSILES, KIND(OTHER) | KIND(WING), 1.80f, 9, -9, -0.10f, -2, 3 }, { APACHE_ROCKETS, KIND(OTHER) | KIND(WING), 1.25f, 1.80f, -9, -0.10f, -2, 3 }, { APACHE_WINGS, KIND(WING) | KIND(OTHER), 0.62f, 9, -0.3f, 0.3f, -0.9f, 2 },
    { APACHE_COVERS, KIND(OTHER), 0.50f, 2, 0.42f, 1.6f, -1, 4 }, { APACHE_GEAR, KIND(OTHER), 0.62f, 2, -9, -0.70f, -2.4f, -1 }, { APACHE_GEAR, KIND(OTHER), 0, 0.3f, -9, 0.42f, 9.0f, 99 },
    { APACHE_FIN, KIND(WING) | KIND(OTHER), 0, 9, 0.30f, 9, 8.3f, 99 }, { APACHE_BOOM, KIND(OTHER) | KIND(WING), 0, 9, -9, 9, 3.0f, 99 },
};

static void AddApacheMachines(MeshBuilder *pieces, const ShapeLog *log) {
    static const Turbine t700 = { .fanRadius = 0.2f, .coreRadius = 0.20f, .turbineRadius = 0.20f, .fan = 0.16f, .compressor = 0.46f, .burner = 0.24f, .turbine = 0.34f, .tail = 0.30f,
                                  .fanStages = 0, .compressorStages = 6, .turbineStages = 4, .fanBlades = 0, .casing = { 146, 152, 146, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[APACHE_ENGINES], 0.88f * (float)side, 0.88f, 0.20f, 1.05f);
        AddTurbine(&pieces[APACHE_ENGINES], &t700);
    }
    Place(&pieces[APACHE_GEARBOX], 0, 0.42f, 0.35f, 1.0f);
    AddGearbox(&pieces[APACHE_GEARBOX], 0.62f, 0.74f, 1.55f, 0.62f);
    MeshBuilder *tail = &pieces[APACHE_TAIL_ROTOR];         // Its shaft, and the plates that hold the blades.
    SetPaint(tail, (Color){ 120, 126, 132, 255 }, 0.7f);
    AddTube(tail, (Vector3){ 0.10f, 2.42f, 9.85f }, (Vector3){ 0.44f, 2.42f, 9.85f }, 0.055f, 0.055f, 14, true);
    AddTube(tail, (Vector3){ 0.29f, 2.42f, 9.85f }, (Vector3){ 0.36f, 2.42f, 9.85f }, 0.13f, 0.13f, 18, true);
    SetPaint(tail, (Color){ 58, 62, 68, 255 }, 0.4f);
    for (int i = 0; i < 4; i++) {
        float a = PI * 0.5f * (float)i;
        AddTube(tail, (Vector3){ 0.325f, 2.42f + cosf(a) * 0.10f, 9.85f + sinf(a) * 0.10f }, (Vector3){ 0.325f, 2.42f + cosf(a) * 0.30f, 9.85f + sinf(a) * 0.30f }, 0.045f, 0.035f, 10, true);
    }
    AddSeats(&pieces[APACHE_SEATS], log, (Color){ 74, 78, 62, 255 }, SEAT_ARMORED);
}

// --- H145 ------------------------------------------------------------------

enum { H145_CABIN, H145_ROTOR, H145_COWLING, H145_ENGINES, H145_WINCH, H145_FENESTRON, H145_STABILIZER, H145_BOOM, H145_SKIDS, H145_SEATS, H145_STRETCHER, H145_GEARBOX, H145_COUNT };

static const PieceDef h145Pieces[H145_COUNT] = {
    [H145_CABIN] = { .name = "Cabin", .note = "Flat Floor and Doors on Three Sides",
        .story = "Nothing Divides the Cabin, So a Mountain Team Can Turn It From an Ambulance Into a Transport in Minutes. A Stretcher Enters Through the Two Doors at the Back, Below the Tail Boom." },
    [H145_ROTOR] = { .name = "Main Rotor", .note = "Five Blades Without Hinges", .away = { 0, 2.0f, 0 }, .turns = 1.0f,
        .story = "The Blades Have No Bearings. A Flexible Part Near the Root Bends and Twists Instead, and There Is Less to Grease and Less to Break. The Fifth Blade Came in 2019 and Made the Flight Much Smoother." },
    [H145_COWLING] = { .name = "Engine Cover", .note = "The Roof That Opens", .away = { 0, 1.1f, 1.9f },
        .story = "Its Sides Open Down and Turn Into Steps, So a Mechanic Can Work on the Roof Without a Ladder. The Grilles in Front Take the Air for Both Engines and Keep Out Leaves and Snow." },
    [H145_ENGINES] = { .name = "Engines", .note = "Two Safran Arriel 2E", .metal = true, .away = { 1.8f, 1.2f, -0.6f }, .pair = true,
        .story = "More Than 10,000 Engines of This Family Have Left the Factory of Bordes, Near the Pyrenees. If One Stops Above a Hospital, the Other One Can Carry the Helicopter Alone for the Minutes That It Needs." },
    [H145_WINCH] = { .name = "Rescue Winch", .note = "90 Meters of Cable, 270 kg", .away = { 1.8f, 0.4f, -1.4f },
        .story = "A Rescuer Hangs From a Steel Cable That Is Thinner Than a Pencil. If It Gets Caught on a Tree or a Rock, the Crew Can Cut It in an Instant to Save the Helicopter." },
    [H145_FENESTRON] = { .name = "Fenestron", .note = "Tail Rotor in a Ring", .side = SIDE_BACK, .away = { 0, 0, 3.2f },
        .story = "It Means Small Window. The Ring Protects the People on the Ground and the Blades From the Branches. The First One Flew in 1968 on a Gazelle. The Distances Between Its Blades Are Unequal, and So It Hums Instead of Screaming." },
    [H145_STABILIZER] = { .name = "Stabilizer", .note = "With a Plate on Each End", .away = { 1.2f, 0, 1.6f }, .pair = true,
        .story = "It Keeps the Body Level During the Flight. The Plates at the Ends Work as Fins and Help the Tail Rotor, Which Can Rest a Little When the Helicopter Goes Fast." },
    [H145_BOOM] = { .name = "Tail Boom", .note = "High, to Leave Room Below", .away = { 0, 0, 1.4f },
        .story = "It Starts at the Roof and Not at the Floor, So People Can Walk to the Rear Doors While the Rotor Turns. The Shaft of the Tail Rotor Runs Along Its Back." },
    [H145_SKIDS] = { .name = "Skids", .note = "Tubes Instead of Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.3f, 0 },
        .story = "They Are Light, They Never Fail, and They Stand on Snow, Sand or a Rock. The Cross Tubes Bend in a Hard Landing. In 2019 a Pair of Them Touched the Top of the Aconcagua, at 6,962 Meters." },
    [H145_SEATS] = { .name = "Seats", .note = "For Crew and Passengers", .side = SIDE_LEVEL, .away = { 0, -2.3f, -2.6f },
        .story = "They Hang From the Walls and the Roof More Than From the Floor. In a Hard Landing They Sink Slowly and Take the Energy of the Blow. Up to Ten Passengers Fit Behind the Pilots." },
    [H145_STRETCHER] = { .name = "Stretcher", .note = "A Small Intensive Care Unit", .away = { 0, -0.7f, 5.0f },
        .story = "The Monitor, the Oxygen and the Patient Enter Together, and the Doctor Can Reach the Head and Both Sides. In Many Countries, This Yellow or Red Helicopter Brings the Hospital to the Road." },
    [H145_GEARBOX] = { .name = "Main Gearbox", .note = "It Joins Both Engines", .away = { 0, 2.9f, -1.9f },
        .story = "Two Shafts Enter and One Leaves to the Rotor, 100 Times Slower Than the Turbines. If an Engine Stops, a Clutch Lets It Go, and the Rotor Can Also Keep Turning With the Wind of a Descent." },
};

static const KitRule h145Rules[] = {
    { H145_ROTOR, KIND(ROTOR), ANY }, { H145_FENESTRON, KIND(TAIL_ROTOR), ANY }, { H145_SEATS, KIND(SEAT) | KIND(COCKPIT), ANY }, { H145_COWLING, HULL(1), ANY }, { H145_BOOM, HULL(0), 0, 9, -9, 9, 2.6f, 7.1f }, { -1, HULL(0), 0, 9, -9, 9, 7.1f, 99 }, { H145_GEARBOX, KIND(OTHER), 0, 0.35f, 1.40f, 9, -0.2f, 0.7f },
    { H145_WINCH, KIND(OTHER), 0.77f, 1.6f, 0.45f, 1.3f, -0.2f, 0.4f }, { H145_COWLING, KIND(OTHER), 0, 0.9f, 1.02f, 9, -1.2f, 3 }, { H145_SKIDS, KIND(OTHER), 0, 2, -9, -0.92f, -2.5f, 2 }, { H145_SKIDS, KIND(OTHER), 0.5f, 2, -9, -0.70f, -1.2f, 1.3f },
    { H145_STABILIZER, KIND(WING) | KIND(OTHER), 0.16f, 9, 0.1f, 1.3f, 5.0f, 6.6f }, { H145_FENESTRON, KIND(WING) | KIND(OTHER), 0, 9, -9, 9, 7.0f, 99 }, { H145_BOOM, KIND(OTHER) | KIND(WING), 0, 9, -9, 9, 2.6f, 7.0f },
};

static void AddH145Machines(MeshBuilder *pieces, const ShapeLog *log) {
    static const Turbine arriel = { .fanRadius = 0.17f, .coreRadius = 0.17f, .turbineRadius = 0.16f, .fan = 0.10f, .compressor = 0.30f, .burner = 0.22f, .turbine = 0.24f, .tail = 0.26f,
                                    .fanStages = 0, .compressorStages = 3, .turbineStages = 2, .fanBlades = 0, .casing = { 158, 160, 156, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[H145_ENGINES], 0.34f * (float)side, 1.16f, 0.95f, 1.0f);
        AddTurbine(&pieces[H145_ENGINES], &arriel);
    }
    Place(&pieces[H145_GEARBOX], 0, 0.98f, 0.25f, 1.0f);
    AddGearbox(&pieces[H145_GEARBOX], 0.38f, 0.56f, 0.92f, 0.34f);
    Place(&pieces[H145_STRETCHER], -0.42f, -0.55f, 1.15f, 1.0f);
    AddStretcher(&pieces[H145_STRETCHER]);
    AddSeats(&pieces[H145_SEATS], log, (Color){ 60, 66, 78, 255 }, SEAT_LIGHT);
}

// --- Catalog ---------------------------------------------------------------

static const KitDef kits[AIRCRAFT_COUNT] = {
    [AIRCRAFT_CESSNA] = { .maker = "Cessna, United States", .firstFlight = "1955",
        .story = "Nobody Has Built More Units of Any Other Aircraft: Over 44,000. It Began as a Cessna 170 With the Third Wheel Moved to the Nose. In 1959 Two Pilots Landed One After 64 Days in the Air. They Took Fuel and Food From a Moving Truck.",
        .pieces = cessnaPieces, .pieceCount = CESSNA_COUNT, .rules = cessnaRules, .ruleCount = COUNT_OF(cessnaRules), .cuts = { -0.70f, 2.35f }, .cutCount = 2, .frameGap = 0.62f, .openFrom = -0.62f, .openTo = 2.0f, .lining = { 116, 134, 78, 255 }, .addMachines = AddCessnaMachines },
    [AIRCRAFT_EXTRA] = { .maker = "Extra, Germany", .firstFlight = "1988",
        .story = "Walter Extra Is a German Pilot Who Wanted to Win Championships, and He Built His Own Aircraft for Them. The 300 Became the Usual Choice of the Best Aerobatic Pilots of the 1990s. It Rolls Once in About a Second.",
        .pieces = extraPieces, .pieceCount = EXTRA_COUNT, .rules = extraRules, .ruleCount = COUNT_OF(extraRules), .cuts = { -1.05f }, .cutCount = 1, .frameGap = 0.80f, .openFrom = -0.70f, .openTo = 1.6f, .lining = { 58, 62, 68, 255 }, .addMachines = AddExtraMachines },
    [AIRCRAFT_SPITFIRE] = { .maker = "Supermarine, United Kingdom", .firstFlight = "1936",
        .story = "Its Designer, R. J. Mitchell, Was Already Ill When He Drew It, and He Died in 1937 Without Seeing It in Service. In 1940 It Helped to Stop the Invasion of His Country. More Than 20,000 Left the Factories.",
        .pieces = spitfirePieces, .pieceCount = SPITFIRE_COUNT, .rules = spitfireRules, .ruleCount = COUNT_OF(spitfireRules), .cuts = { -0.98f }, .cutCount = 1, .frameGap = 0.52f, .openFrom = -0.10f, .openTo = 1.0f, .lining = { 122, 146, 104, 255 }, .addMachines = AddSpitfireMachines },
    [AIRCRAFT_F16] = { .maker = "General Dynamics, United States", .firstFlight = "1974",
        .story = "Its First Flight Was an Accident. During a Fast Test on the Runway It Began to Shake, and the Pilot, Phil Oestricher, Decided to Take Off to Save It. He Landed Six Minutes Later. More Than 4,600 Have Followed.",
        .pieces = f16Pieces, .pieceCount = F16_COUNT, .rules = f16Rules, .ruleCount = COUNT_OF(f16Rules), .cuts = { -6.0f }, .cutCount = 1, .frameGap = 0.85f, .openFrom = -5.2f, .openTo = -2.9f, .lining = { 158, 164, 92, 255 }, .addMachines = AddF16Machines },
    [AIRCRAFT_SR71] = { .maker = "Lockheed, United States", .firstFlight = "1964",
        .story = "Kelly Johnson and His Team Made It in Secret With Rulers and Paper. In 1976 One Reached 3,530 km/h, and No Other Jet With a Crew Has Beaten It. When Somebody Fired a Missile, the Answer Was to Go Faster. Nobody Ever Shot One Down.",
        .pieces = sr71Pieces, .pieceCount = SR71_COUNT, .rules = sr71Rules, .ruleCount = COUNT_OF(sr71Rules), .cuts = { -14.4f }, .cutCount = 1, .frameGap = 1.6f, .openFrom = -13.0f, .openTo = -9.0f, .lining = { 92, 88, 84, 255 }, .addMachines = AddSR71Machines },
    [AIRCRAFT_A320] = { .maker = "Airbus, Europe", .firstFlight = "1987",
        .story = "Several Countries of Europe Joined to Compete With Boeing, and This Is the Aircraft That Made Them Equals. A Computer Checks Every Order of the Pilots and Does Not Let the Aircraft Stall. One of Its Family Takes Off Every Few Seconds.",
        .pieces = a320Pieces, .pieceCount = A320_COUNT, .rules = a320Rules, .ruleCount = COUNT_OF(a320Rules), .cuts = { -18.0f, -14.6f, 10.2f }, .cutCount = 3, .frameGap = 1.35f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddA320Machines },
    [AIRCRAFT_APACHE] = { .maker = "Hughes, United States", .firstFlight = "1975",
        .story = "The Army of the United States Names Its Helicopters After Native Nations, and This One Honors the Apache. It Was Made to Fly Low at Night, Hide Behind Trees and Stop Tanks. Its Crews Say That They Wear It Instead of Flying It.",
        .pieces = apachePieces, .pieceCount = APACHE_COUNT, .rules = apacheRules, .ruleCount = COUNT_OF(apacheRules), .cuts = { 3.0f }, .cutCount = 1, .frameGap = 0.75f, .openFrom = -3.8f, .openTo = 1.4f, .lining = { 116, 134, 78, 255 }, .addMachines = AddApacheMachines },
    [AIRCRAFT_H145] = { .maker = "Airbus Helicopters, Germany and France", .firstFlight = "1979",
        .story = "It Comes From the BK 117, Which Germany and Japan Designed Together. It Fits on the Roof of a Hospital, and That Made It an Ambulance All Over the World. In 2019 It Was the First Helicopter With Two Engines on Top of the Aconcagua.",
        .pieces = h145Pieces, .pieceCount = H145_COUNT, .rules = h145Rules, .ruleCount = COUNT_OF(h145Rules), .cuts = { 2.6f, 7.1f }, .cutCount = 2, .frameGap = 0.70f, .openFrom = -2.5f, .openTo = 2.3f, .lining = { 92, 98, 104, 255 }, .addMachines = AddH145Machines },
};

const KitDef *GetKitDef(AircraftId id) {
    static const KitDef *const others[AIRCRAFT_COUNT] = {       // Those of the other files.
        [AIRCRAFT_FOKKER] = &fokkerKit, [AIRCRAFT_TYPHOON] = &typhoonKit, [AIRCRAFT_TOMCAT] = &tomcatKit, [AIRCRAFT_BERKUT] = &berkutKit, [AIRCRAFT_B2] = &b2Kit, [AIRCRAFT_FALCON] = &falconKit, [AIRCRAFT_CONCORDE] = &concordeKit, [AIRCRAFT_TU144] = &tu144Kit,
        [AIRCRAFT_BELUGA] = &belugaKit, [AIRCRAFT_JUMBO] = &jumboKit, [AIRCRAFT_MRIYA] = &mriyaKit, [AIRCRAFT_MI26] = &mi26Kit, [AIRCRAFT_HINDENBURG] = &hindenburgKit,
    };
    if ((int)id < 0 || id >= AIRCRAFT_COUNT) id = AIRCRAFT_CESSNA;
    return others[id] != NULL ? others[id] : &kits[id];
}
