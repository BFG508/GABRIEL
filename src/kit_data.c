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
        .story = "The high wing leaves the view of the ground free, and that is why photographers and beginners like this aircraft. The rear window arrived in 1963. Cessna called it Omni-Vision." },
    [CESSNA_PROPELLER] = { .name = "Propeller", .note = "Two Blades, Fixed Pitch", .away = { 0, 0, -3.6f }, .turns = 3.0f,
        .story = "It is a single piece of aluminum. The blades twist because their tips travel much faster than their roots. With less angle outside, every part of the blade pulls with a similar strength." },
    [CESSNA_COWLING] = { .name = "Cowling", .note = "The Cover of the Engine", .side = SIDE_BACK, .away = { 0, 1.7f, -1.5f },
        .story = "Air enters through the two holes in front, goes down between the cylinders and leaves below. The small door on the right side is for the pilot, who checks the oil before each flight." },
    [CESSNA_ENGINE] = { .name = "Engine", .note = "Lycoming IO-360, Flat Four, 180 hp", .metal = true, .away = { 0, 0, -1.7f },
        .story = "Since 1968 most of the 172s fly with Lycoming engines. Each cylinder has two spark plugs, and two magnetos feed them. They need no battery, so the engine keeps running even if all the electricity fails." },
    [CESSNA_AILERONS] = { .name = "Ailerons", .note = "They Roll the Aircraft", .away = { 2.4f, 1.6f, 1.5f }, .pair = true,
        .story = "Aileron is French for little wing. When one goes up, its nose comes out below the wing and slows that side a little. This helps the aircraft to turn without sliding." },
    [CESSNA_FLAPS] = { .name = "Flaps", .note = "Down for Takeoff and Landing", .away = { 1.5f, 1.6f, 1.5f }, .pair = true,
        .story = "They slide back and down, so the wing grows and curves more. The aircraft can then fly slower. Until 1964 the pilot pulled a long lever on the floor. Since then an electric motor does the work." },
    [CESSNA_WINGS] = { .name = "Wings", .note = "NACA 2412 Airfoil, Braced by a Strut", .away = { 1.5f, 1.6f, 0 }, .pair = true,
        .story = "The strut carries a good part of the load, and because of that the wing can be light. The tanks are inside, above the engine, so gravity brings the fuel down. The airfoil dates from the 1930s." },
    [CESSNA_FIN] = { .name = "Fin and Rudder", .note = "They Keep the Nose Straight", .away = { 0, 1.3f, 2.3f },
        .story = "The first 172 had a square, upright tail. This one leans back since 1960, mostly because it looked faster. The rudder moves with the pedals through steel cables." },
    [CESSNA_TAILPLANE] = { .name = "Tailplane", .note = "Stabilizer, Elevators and Trim Tab", .away = { 0.8f, 0, 2.7f }, .pair = true,
        .story = "It pushes down, not up, to balance the weight of the engine. The small tab on the right elevator holds the nose where the pilot wants it, so the hands can rest." },
    [CESSNA_TAIL] = { .name = "Tail Cone", .note = "Thin Skin That Carries the Load", .away = { 0, 0, 1.5f },
        .story = "Behind the bags there is almost nothing. The thin sheet and a few frames bear all the strength of the tail, and the cables of the rudder and the elevators run through the empty space." },
    [CESSNA_GEAR] = { .name = "Landing Gear", .note = "Spring Steel Legs", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.5f, 0 },
        .story = "The main legs have no shock absorbers. They are springs of steel that bend, an idea of the racing pilot Steve Wittman. The nose wheel made landings so easy that Cessna sold it as Land-O-Matic." },
    [CESSNA_PANEL] = { .name = "Instrument Panel", .note = "Two Yokes and the Main Instruments", .side = SIDE_BACK, .metal = true, .away = { 0, 1.9f, -0.9f },
        .story = "The main instruments sit in nearly the same order in every aircraft. The Royal Air Force chose it in the 1930s, so that a pilot could change aircraft and still find each one without looking for it." },
    [CESSNA_SEATS] = { .name = "Seats", .note = "Four Places on Rails", .away = { 0, 2.7f, 0.2f },
        .story = "The front seats move on rails, for short and tall pilots. In some accidents a seat slid back during takeoff and took the pilot away from the controls. A second lock stops it now." },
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
        .story = "The skin only gives the shape. Light panels cover the front and fabric covers the tail, and all of them come off quickly, because after a season of aerobatics somebody has to look at the steel inside." },
    [EXTRA_PROPELLER] = { .name = "Propeller", .note = "Three Blades, Constant Speed", .away = { 0, 0, -3.4f }, .turns = 3.0f,
        .story = "The blades have a heart of wood under a hard composite skin. They turn on themselves, so the engine always runs at the same speed. During a dive they stop it from racing." },
    [EXTRA_COWLING] = { .name = "Cowling", .note = "Composite Cover With Gills", .side = SIDE_BACK, .away = { 0, 1.5f, -1.5f },
        .story = "A big engine in a slow, turning aircraft gets very hot. The slots on the sides let the hot air out, and the round front leaves only the holes that the cylinders need." },
    [EXTRA_ENGINE] = { .name = "Engine", .note = "Lycoming AEIO-540, Flat Six, 300 hp", .metal = true, .away = { 0, 0, -1.7f },
        .story = "The letters AE mean that it was made for aerobatics. A valve with a steel ball always finds the side where the oil is, so the engine gets its oil also when it flies upside down." },
    [EXTRA_CANOPY] = { .name = "Canopy", .note = "One Piece for Both Seats", .away = { 0, 2.3f, 0 },
        .story = "It has no frames in the middle, because the pilot searches for the horizon in every direction, also above the head. It opens to the right as a single piece." },
    [EXTRA_SIGHT] = { .name = "Sighting Frame", .note = "A Ruler for the Sky", .away = { 2.6f, 0, 0 }, .pair = true,
        .story = "It has no use for the flight itself. The pilot looks at the wingtip and compares these bars with the horizon. That is how a climb is exactly vertical, and the judges can tell the difference." },
    [EXTRA_AILERONS] = { .name = "Ailerons", .note = "With Plates That Help the Pilot", .away = { 1.4f, 0, 1.2f }, .pair = true,
        .story = "They fill almost the whole wing, so a complete roll takes about a second. The plates below catch the air when the ailerons move and push with the pilot. Without them the stick would be too heavy." },
    [EXTRA_WINGS] = { .name = "Wings", .note = "Carbon Fiber, Up to 10 g", .away = { 1.4f, 0, 0 }, .pair = true,
        .story = "Both faces of the wing have the same curve, and for that reason the aircraft flies equally well upside down. The earlier Extra 230 had a wing of wood. The carbon one stands ten times the weight of the aircraft." },
    [EXTRA_FIN] = { .name = "Fin and Rudder", .note = "More Rudder Than Fin", .away = { 0, 1.2f, 1.6f },
        .story = "The rudder is larger than the part that stays still. It has to turn the aircraft when it hangs from its propeller and hardly moves, and hold the nose up when it flies on its side." },
    [EXTRA_TAILPLANE] = { .name = "Tailplane", .note = "Stabilizer and Elevators", .away = { 1.0f, 0, 1.6f }, .pair = true,
        .story = "The elevators take the nose from level to vertical in a moment. They work so well that a careless pull may press the pilot into the seat with eight times the normal weight." },
    [EXTRA_GEAR] = { .name = "Landing Gear", .note = "Composite Spring and Tail Wheel", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.3f, 0 },
        .story = "Both legs are one arch that bends like a bow. With the small wheel at the back the aircraft is lighter, but during the taxi the nose hides the ground, and pilots have to zigzag to see." },
    [EXTRA_SEATS] = { .name = "Seats", .note = "Two in Line", .away = { 0, 1.4f, 0 },
        .story = "They lean back, so that the blood has a shorter way up to the head in a hard turn. A pilot who flies alone sits behind, where the weight belongs." },
    [EXTRA_FRAME] = { .name = "Steel Frame", .note = "Welded Tubes", .away = { 0, -2.6f, 0.6f },
        .story = "This is the real body of the aircraft. Builders have welded frames of steel tubes since the First World War. They weigh a little more than other solutions, but they bend before they break and are easy to repair." },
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
        .story = "The skin itself carries the load, which was new for most British factories in 1936. Its round shapes took far more hours of work than those of its rival, the Bf 109." },
    [SPITFIRE_PROPELLER] = { .name = "Propeller", .note = "Four Blades of Pressed Wood", .away = { 0, 0, -4.4f }, .turns = 3.0f,
        .story = "The first Spitfire had two blades that could not move. Each stronger engine asked for more of them: three, four and then five. The last ones had six, in two groups that turned in opposite directions." },
    [SPITFIRE_COWLING] = { .name = "Engine Covers", .note = "Panels With Quick Fasteners", .side = SIDE_BACK, .away = { 0, 2.0f, -1.6f },
        .story = "A crew on the ground could open the panels, fill the tanks and load the guns in a few minutes. In the summer of 1940 some squadrons repeated it four or five times a day." },
    [SPITFIRE_ENGINE] = { .name = "Merlin Engine", .note = "Rolls-Royce V12, 27 Liters", .metal = true, .away = { 0, 0, -2.0f },
        .story = "Its name comes from a small falcon, not from the wizard. In this version two compressors work one after the other, and it breathes well at 9,000 meters. The exhausts point back, and their gas also pushes the aircraft." },
    [SPITFIRE_CANOPY] = { .name = "Canopy", .note = "Curved Glass and a Mirror", .away = { 0, 1.9f, 0 },
        .story = "The first canopy was flat, and tall pilots hit it with their heads. The new one bulges on all sides. A pilot could then turn around and look behind, and that saved many lives." },
    [SPITFIRE_AILERONS] = { .name = "Ailerons", .note = "Metal Since 1941", .away = { 1.8f, 0, 1.4f }, .pair = true,
        .story = "At first they had a cover of fabric. In a fast dive it swelled, and the stick became nearly impossible to move. Thin sheets of metal solved it, and pilots lined up to change theirs." },
    [SPITFIRE_RADIATORS] = { .name = "Radiators", .note = "One Below Each Wing", .away = { 1.8f, -1.3f, 0.4f }, .pair = true,
        .story = "The air that cools the engine gets hot and grows, so it leaves faster than it entered. This small push pays for most of the drag of the radiator. The engineer F. W. Meredith described it in 1935." },
    [SPITFIRE_WINGS] = { .name = "Elliptical Wings", .note = "The Shape That Everybody Knows", .away = { 1.8f, 0, 0 }, .pair = true,
        .story = "The designers wanted a very thin wing that still had room for the wheels and the guns. An ellipse is wide where they go and spreads the lift well. It was beautiful, and very slow to build." },
    [SPITFIRE_GUNS] = { .name = "Guns", .note = "Hispano Cannon and Browning Machine Guns", .away = { 1.8f, 1.2f, -1.6f }, .pair = true,
        .story = "The first cannons lay on their sides to fit in the wing, and they jammed so often that in 1940 a squadron asked for its old machine guns back. Standing up, with a bulge on the wing, they worked." },
    [SPITFIRE_FIN] = { .name = "Fin and Rudder", .note = "One Piece With the Tail", .away = { 0, 1.4f, 1.9f },
        .story = "More power in the nose needs more surface in the tail, so the fin grew with each new engine. The colors on it let friends know at a glance who was in front of their guns." },
    [SPITFIRE_TAILPLANE] = { .name = "Tailplane", .note = "Stabilizer and Elevators", .away = { 1.2f, 0, 1.9f }, .pair = true,
        .story = "The elevators of the Spitfire were very light. A new pilot had to learn to use only the fingers, because a strong pull could stall the wing. It warned with a shake before it did." },
    [SPITFIRE_GEAR] = { .name = "Landing Gear", .note = "It Folds Outward", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.6f, 0 },
        .story = "The legs hang near the body, so the wheels are close together and the aircraft sways on the ground. On the first ones the pilot raised them with a hand pump, and the nose went up and down with each stroke." },
    [SPITFIRE_COCKPIT] = { .name = "Cockpit", .note = "Seat, Gunsight and Panel", .away = { 0, 1.2f, 0.7f },
        .story = "Many of the seats were not metal but paper pressed with resin, to save aluminum. The sight showed a ring of light on a glass, and the pilot could choose the size of the enemy wings." },
    [SPITFIRE_TANKS] = { .name = "Fuel Tanks", .note = "385 Liters in Front of the Pilot", .away = { 0, -1.4f, -0.4f },
        .story = "Two tanks sit between the engine and the instruments. The fuel lasted a little more than an hour, enough to defend the island but not to reach Berlin. A rubber cover closed the holes of the bullets." },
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
        .story = "The body melts into the wing, so it also lifts and has more room for fuel. The aircraft is unstable on purpose. No person could hold it, and a computer corrects it many times each second." },
    [F16_RADOME] = { .name = "Radome", .note = "A Nose That Radio Waves Cross", .side = SIDE_BACK, .away = { 0, 0, -5.2f },
        .story = "Metal would stop the radar, so the nose is made of glass fiber. The thin tube at the tip measures the speed of the air, far from everything that could disturb it." },
    [F16_RADAR] = { .name = "Radar", .note = "AN/APG-68, Flat Antenna", .away = { 0, 0, -2.5f },
        .story = "The antenna does not make one wide beam from a dish. Hundreds of slots send small waves that add up in one direction. Two motors point it, and it can follow ten aircraft while it looks for more." },
    [F16_CANOPY] = { .name = "Canopy", .note = "A Bubble Without a Front Frame", .away = { 0, 2.6f, -0.6f },
        .story = "It is thick polycarbonate, made to survive the blow of a bird. The thin layer of gold color sends radar waves away, because the inside of a cockpit is one of the easiest things to see on a radar." },
    [F16_SEAT] = { .name = "Ejection Seat", .note = "ACES II, Leaning Back 30 Degrees", .away = { 0, 4.4f, 0.4f },
        .story = "A pull of the yellow handle fires the canopy and then the seat. It works even with the aircraft stopped on the ground. The angle helps the pilot to stand turns of 9 g." },
    [F16_MISSILES] = { .name = "Sidewinder Missiles", .note = "AIM-9, Guided by Heat", .metal = true, .away = { 4.0f, 0, -0.6f }, .pair = true,
        .story = "The name belongs to a snake that feels the heat of its prey. A small team in the desert of California built it with little money, and in 1953 it hit its first target. New versions still fly." },
    [F16_TANKS] = { .name = "Drop Tanks", .note = "1,400 Liters Each", .away = { 2.4f, -1.8f, 0 }, .pair = true,
        .story = "The F-16 is small and thirsty, so it nearly always carries them. If a fight begins, the pilot lets them fall and the aircraft becomes light and quick again." },
    [F16_FLAPERONS] = { .name = "Flaperons", .note = "Flap and Aileron at Once", .away = { 2.4f, 0, 1.6f }, .pair = true,
        .story = "When both go down they are flaps, and when they move against each other they are ailerons. The computer mixes both jobs, and the pilot only says where to go." },
    [F16_WINGS] = { .name = "Wings", .note = "With a Front Edge That Moves", .away = { 2.4f, 0, 0 }, .pair = true,
        .story = "The front edge drops by itself in the turns, so that the air does not let go of the wing. Each wing is bolted to the body at a few points, and a team can change it in a day." },
    [F16_FIN] = { .name = "Fin and Rudder", .note = "Carbon Skin on a Long Base", .away = { 0, 2.8f, 1.6f },
        .story = "At high angles the body hides the fin from the wind, and for that reason it is so tall. The boxes at its base and tip listen for the radars of others and warn the pilot." },
    [F16_STABILATORS] = { .name = "Stabilators", .note = "The Whole Tail Moves", .away = { 2.0f, 0, 2.2f }, .pair = true,
        .story = "Above the speed of sound a small elevator loses its strength, so here all of the surface turns. Both sides can also move in opposite directions and help the aircraft to roll." },
    [F16_INTAKE] = { .name = "Air Intake", .note = "No Moving Parts", .side = SIDE_BACK, .away = { 0, -1.9f, -1.0f },
        .story = "Faster fighters have doors inside that change the shape of the intake. This one has none, and it is lighter and cheaper. Below the body, the air also arrives straight when the nose is high." },
    [F16_GEAR] = { .name = "Landing Gear", .note = "Three Legs Around the Intake", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.4f, 0.4f },
        .story = "The nose wheel is behind the mouth of the intake, so the stones that it throws cannot enter the engine. To fit in its narrow bay, it turns 90 degrees and lies flat." },
    [F16_GUN] = { .name = "Vulcan Cannon", .note = "M61A1, Six Barrels, 20 mm", .away = { -3.0f, 2.2f, -0.8f },
        .story = "Its idea comes from the Gatling gun of 1862. With six barrels each one has time to cool. It fires 100 shots per second, and the drum holds 511, which is about five seconds of fire." },
    [F16_ENGINE] = { .name = "Engine", .note = "General Electric F110, 129 kN", .metal = true, .away = { 0, 0, 6.4f },
        .story = "One engine weighs less and costs less than two. Its core comes from the one of the B-1 bomber. With the afterburner on, it pushes more than the whole aircraft weighs and drinks eight liters of fuel each second." },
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
        .story = "Most of it is a tank for 36 tonnes of fuel. On the ground it leaked, because the panels only closed when the heat made them grow. The sharp edges along the sides lift the nose and confuse radars." },
    [SR71_NOSE] = { .name = "Nose", .note = "It Comes Off for Each Mission", .side = SIDE_BACK, .away = { 0, 0, -4.5f },
        .story = "The crew could change the whole nose. One carried a radar that drew maps through the clouds, and another one a camera that swept from one horizon to the other." },
    [SR71_CANOPY] = { .name = "Canopies", .note = "Glass at 300 Degrees", .away = { 0, 2.8f, 0 },
        .story = "The front glass got so hot that its outer layer is quartz, joined to the titanium with sound waves. Pilots warmed their food in tubes by holding them against it." },
    [SR71_SEATS] = { .name = "Ejection Seats", .note = "Pilot in Front, Systems Officer Behind", .away = { 0, 5.0f, 0.8f },
        .story = "Both wore a pressure suit, like astronauts. In 1966 an SR-71 broke apart at three times the speed of sound. The pilot, Bill Weaver, never fired his seat, but the suit and the parachute saved him." },
    [SR71_SPIKES] = { .name = "Spikes", .note = "Cones That Slow the Air", .metal = true, .away = { 0, 0, -6.5f }, .pair = true,
        .story = "An engine cannot swallow air that is faster than sound. The cones make the waves that slow it down, and they move back 66 centimeters as the speed grows. If one failed, the aircraft gave a violent jerk." },
    [SR71_FINS] = { .name = "Fins", .note = "Each One Turns as a Whole", .away = { 1.6f, 3.6f, 1.6f }, .pair = true,
        .story = "They lean inward so that a radar gets a weaker echo from the side. There is no separate rudder. All of the fin turns on a post above the engine." },
    [SR71_NACELLES] = { .name = "Nacelles", .note = "Half of the Engine Is Outside It", .away = { 1.6f, 2.6f, 0 }, .pair = true,
        .story = "At full speed the engine itself gives a small part of the push. Most of it comes from the air that the spike squeezes and the nozzle lets go. The outer half opens with the wing, like a door." },
    [SR71_ENGINES] = { .name = "J58 Engines", .note = "Pratt & Whitney, 145 kN", .metal = true, .away = { 1.6f, 0, 9.0f }, .pair = true,
        .story = "Six thick pipes take air from the middle of the compressor straight to the afterburner, which stayed lit for hours. The fuel hardly burned, so a green flash of a chemical that burns in air started it." },
    [SR71_ELEVONS] = { .name = "Elevons", .note = "Elevator and Aileron at Once", .away = { 1.6f, -0.6f, 3.4f }, .pair = true,
        .story = "An aircraft without a tailplane needs surfaces that do both jobs. They move little and slowly. At this speed, one turn could take the aircraft across the whole of Belgium." },
    [SR71_WINGS] = { .name = "Wings", .note = "Grooves for the Heat", .away = { 1.6f, -0.6f, 0 }, .pair = true,
        .story = "The skin has grooves along the wing. When it grew with the heat they became a little deeper, and the wing kept its shape. Much of the titanium came from the Soviet Union, bought through companies that hid the buyer." },
    [SR71_TRACKER] = { .name = "Star Tracker", .note = "It Finds the Way by the Stars", .away = { 0, 2.4f, 0.6f },
        .story = "Satellites could not guide anybody yet. A small telescope behind the cockpit looked for stars through a round window, also in daylight, and knew the position all the time. The crews called it R2-D2." },
    [SR71_CAMERAS] = { .name = "Cameras", .note = "Hidden in the Sharp Edges", .away = { 1.4f, -2.2f, -1.0f }, .pair = true,
        .story = "From 25 kilometers of height they showed the lines of a parking lot. In one hour the aircraft photographed 260,000 square kilometers, half of Spain. The film was developed after landing." },
    [SR71_GEAR] = { .name = "Landing Gear", .note = "Silver Tires", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.0f, 0 },
        .story = "The wheels rested in bays surrounded by hot fuel. The rubber had aluminum powder to send the heat away, and nitrogen inside. A set lasted for about 15 landings." },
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
        .story = "It is a little wider than its rivals, so a trolley and a passenger can pass each other. Ships, trucks and aircraft as large as a whale carry its sections from several countries to the assembly lines." },
    [A320_RADOME] = { .name = "Radome", .note = "The Nose That Opens", .side = SIDE_BACK, .away = { 0, 0, -6.0f },
        .story = "It opens upward to reach the radar. The metal strips on it carry the lightning to the body. An airliner gets hit about once a year, and normally the passengers only see a flash." },
    [A320_RADAR] = { .name = "Weather Radar", .note = "It Sees the Rain", .away = { 0, 0, -3.8f },
        .story = "It does not look for other aircraft. Drops of water return its waves, and the screen paints the storms in green, yellow and red. The pilots then go around the red ones." },
    [A320_COCKPIT] = { .name = "Cockpit Section", .note = "Sticks at the Sides", .side = SIDE_BACK, .away = { 0, 0, -2.4f },
        .story = "In 1987 it was the first airliner that a digital system flies between the hands and the wings. A small stick at the side took the place of the big wheel, and that left room for a table." },
    [A320_SHARKLETS] = { .name = "Sharklets", .note = "Wingtips, 2.4 Meters Tall", .away = { 8.4f, 2.0f, 0 }, .pair = true,
        .story = "The air below the wing tries to escape around the tip and makes a whirl that slows the aircraft. These tips weaken it. They arrived in 2012 and save up to four percent of the fuel." },
    [A320_AILERONS] = { .name = "Ailerons", .note = "They Also Calm the Wing", .away = { 7.0f, 0, 3.4f }, .pair = true,
        .story = "If a gust bends the wing, the computer raises both of them for a moment to take the load off. The passengers feel a softer flight and the metal gets less tired." },
    [A320_FLAPS] = { .name = "Flaps", .note = "Rails Below the Wing", .away = { 5.4f, 0, 3.4f }, .pair = true,
        .story = "Without them an airliner would need to land at more than 300 km/h. They slide back on rails, and the pointed covers below the wing hide the mechanism." },
    [A320_WINGS] = { .name = "Wings", .note = "Built in Wales", .away = { 5.4f, 0, 0 }, .pair = true,
        .story = "Each wing leaves the factory of Broughton ready to be joined. In flight the tips rise more than one meter. The space between the spars is the main tank, so the weight of the fuel holds the wing down." },
    [A320_NACELLES] = { .name = "Nacelles", .note = "With Doors That Brake", .metal = true, .away = { 5.4f, -2.2f, -3.2f }, .pair = true,
        .story = "After landing, four doors on each one open and send the air of the fan forward. This is the reverse thrust that makes so much noise on the runway. The engine itself never turns backward." },
    [A320_ENGINES] = { .name = "CFM56 Engines", .note = "General Electric and Safran, 120 kN", .metal = true, .away = { 5.4f, -2.2f, -10.0f }, .pair = true,
        .story = "The presidents Nixon and Pompidou had to agree before the United States let its core, that of a bomber, travel to France. The fan moves most of the air around the engine, and it gives most of the push." },
    [A320_FIN] = { .name = "Fin and Rudder", .note = "Carbon Fiber", .away = { 0, 4.0f, 3.6f },
        .story = "It is so large because of a bad day that almost never comes. If one engine stops during takeoff, the other one tries to turn the aircraft, and the rudder has to hold it straight." },
    [A320_TAILPLANE] = { .name = "Tailplane", .note = "Carbon Fiber, With Fuel Savings", .away = { 3.0f, 0, 5.0f }, .pair = true,
        .story = "The A320 was the first airliner with a whole tail of carbon fiber. A long screw tilts the complete tailplane to balance the weight of the passengers, and the elevators do the quick movements." },
    [A320_TAIL] = { .name = "Rear Fuselage", .note = "Behind the Pressure Wall", .away = { 0, 0, 3.6f },
        .story = "A wall shaped like a dish closes the cabin just behind the last seats. From there back nobody could breathe during the flight. The black boxes travel here, because the tail suffers less in an accident." },
    [A320_APU] = { .name = "Auxiliary Engine", .note = "The Small Turbine in the Tail", .metal = true, .away = { 0, -2.6f, 7.0f },
        .story = "This is the hum that you hear at the gate. It gives light and fresh air while the main engines sleep, and then the air pressure that starts them. In flight it can feed the systems if an engine fails." },
    [A320_GEAR] = { .name = "Landing Gear", .note = "Six Wheels for 77 Tonnes", .side = SIDE_LEVEL, .metal = true, .away = { 0, -4.6f, 0 },
        .story = "Sensors in the legs tell the computers that the aircraft is on the ground. Only then do the brakes of the wing and the reverse thrust work, so that nobody can open them in the air by mistake." },
    [A320_SEATS] = { .name = "Cabin Seats", .note = "Three and Three", .side = SIDE_LEVEL, .away = { 0, 6.4f, 0 },
        .story = "Most airlines install between 150 and 180. Each seat must stand 16 times its weight before it moves, and a full cabin has to be empty in 90 seconds with half of the doors closed." },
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
        .story = "The gunner sits in front and the pilot behind and higher, with a glass wall between them. If a shell explodes in one cockpit, the other one stays safe. Each of them can fly the helicopter alone." },
    [APACHE_ROTOR] = { .name = "Main Rotor", .note = "Four Blades, 14.6 Meters", .away = { 0, 2.2f, 0 }, .turns = 1.0f,
        .story = "Layers of steel, glass fiber and paper honeycomb make each blade. It can take the hit of a 23 mm shell and fly home. The tips bend back to stay quiet when they come near the speed of sound." },
    [APACHE_DOME] = { .name = "Longbow Radar", .note = "Above the Rotor", .away = { 0, 4.2f, 0 },
        .story = "The Apache hides behind a hill and shows only this dome. In a few seconds it finds up to 128 targets and orders them by danger. Then the crew fires without ever leaving its cover." },
    [APACHE_TURRET] = { .name = "Sensor Turret", .note = "Eyes for the Day and the Night", .away = { 0, 0.3f, -2.6f },
        .story = "The upper camera sees the heat and turns with the head of the pilot. A small lens in front of the right eye shows the image, so each eye sees a different thing. Learning it causes headaches for weeks." },
    [APACHE_GUN] = { .name = "Chain Gun", .note = "M230, 30 mm, 10 Shots Per Second", .away = { 0, -2.0f, -1.4f },
        .story = "A motor and a chain move it, like those of a motorcycle, so a bad shell does not stop it. It points where the gunner looks. In a crash it folds up into the body, between the two seats." },
    [APACHE_MISSILES] = { .name = "Hellfire Missiles", .note = "Up to 16, Range of 8 km", .metal = true, .away = { 2.8f, -1.6f, 0 }, .pair = true,
        .story = "On January 17, 1991, eight Apaches flew at night into Iraq and destroyed two radar stations with them. Those were the first shots of the Gulf War, and they opened the way for the other aircraft." },
    [APACHE_ROCKETS] = { .name = "Rocket Pods", .note = "19 Hydra Rockets Each", .metal = true, .away = { 1.6f, -2.0f, -0.4f }, .pair = true,
        .story = "They come from the rockets that jets of the 1940s fired at bombers. Small fins open when they leave the tube and make them spin. Alone they are not very exact, so they fly in groups." },
    [APACHE_WINGS] = { .name = "Stub Wings", .note = "Arms for the Weapons", .away = { 1.6f, 0, 0 }, .pair = true,
        .story = "They carry the weapons, but they are also real wings. At high speed they lift a part of the weight, and the rotor can use its strength to go forward." },
    [APACHE_COVERS] = { .name = "Engine Covers", .note = "With Exhausts That Hide the Heat", .away = { 1.8f, 1.3f, 1.2f }, .pair = true,
        .story = "Three exhausts mix the hot gas with cold air before it leaves, so a missile that looks for heat sees much less. The doors open and become a platform where a mechanic can stand." },
    [APACHE_ENGINES] = { .name = "Engines", .note = "Two General Electric T700", .metal = true, .away = { 1.8f, 1.3f, -1.6f }, .pair = true,
        .story = "The Army remembered the dust of Vietnam and asked for an engine that a soldier could repair in the field. Ten common tools are enough. At the mouth, a whirl throws the sand out before it enters." },
    [APACHE_TAIL_ROTOR] = { .name = "Tail Rotor", .note = "It Stops the Body From Spinning", .away = { 2.0f, 0.8f, 2.8f }, .turns = 1.0f,
        .story = "The main rotor tries to turn the whole helicopter the other way, and this one pushes against it. The pedals change its strength, and with that the crew points the nose." },
    [APACHE_FIN] = { .name = "Fin and Stabilator", .note = "A Tail That Tilts by Itself", .away = { 0, 0.6f, 2.8f },
        .story = "The flat surface at the bottom changes its angle with the speed. During a slow flight it points down, out of the wind of the rotor, and the crew sees better over the nose." },
    [APACHE_BOOM] = { .name = "Tail Boom", .note = "With the Shaft on Top", .away = { 0, 0, 1.6f },
        .story = "The shaft that moves the tail rotor runs along the top under a cover, in several pieces with flexible joints. They keep turning even when the boom bends or a bullet goes through them." },
    [APACHE_GEAR] = { .name = "Landing Gear", .note = "Made to Crash", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.7f, 0 },
        .story = "It never folds, because it is the first thing that saves the crew. The legs, the floor and the seats crush one after the other, and people can survive a fall at 12 meters per second." },
    [APACHE_SEATS] = { .name = "Armored Seats", .note = "Ceramic and Kevlar", .away = { 0, 1.7f, -1.4f },
        .story = "They do not eject, because the rotor is above. Plates of a very hard ceramic protect the sides and the back, and in a crash the seat slides down and takes the blow instead of the spine." },
    [APACHE_GEARBOX] = { .name = "Main Gearbox", .note = "From 20,000 to 290 Turns Per Minute", .away = { 0, 0.4f, 3.4f },
        .story = "It takes the power of both engines and slows it down for the rotor. It must run for 30 minutes without any oil. The outer mast stands still and holds the weight, and the shaft only turns inside." },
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
        .story = "Nothing divides the cabin, so a mountain team can turn it from an ambulance into a transport in minutes. A stretcher enters through the two doors at the back, below the tail boom." },
    [H145_ROTOR] = { .name = "Main Rotor", .note = "Five Blades Without Hinges", .away = { 0, 2.0f, 0 }, .turns = 1.0f,
        .story = "The blades have no bearings. A flexible part near the root bends and twists instead, and there is less to grease and less to break. The fifth blade came in 2019 and made the flight much smoother." },
    [H145_COWLING] = { .name = "Engine Cover", .note = "The Roof That Opens", .away = { 0, 1.1f, 1.9f },
        .story = "Its sides open down and turn into steps, so a mechanic can work on the roof without a ladder. The grilles in front take the air for both engines and keep out leaves and snow." },
    [H145_ENGINES] = { .name = "Engines", .note = "Two Safran Arriel 2E", .metal = true, .away = { 1.8f, 1.2f, -0.6f }, .pair = true,
        .story = "More than 10,000 engines of this family have left the factory of Bordes, near the Pyrenees. If one stops above a hospital, the other one can carry the helicopter alone for the minutes that it needs." },
    [H145_WINCH] = { .name = "Rescue Winch", .note = "90 Meters of Cable, 270 kg", .away = { 1.8f, 0.4f, -1.4f },
        .story = "A rescuer hangs from a steel cable that is thinner than a pencil. If it gets caught on a tree or a rock, the crew can cut it in an instant to save the helicopter." },
    [H145_FENESTRON] = { .name = "Fenestron", .note = "Tail Rotor in a Ring", .side = SIDE_BACK, .away = { 0, 0, 3.2f },
        .story = "It means small window. The ring protects the people on the ground and the blades from the branches. The first one flew in 1968 on a Gazelle. The distances between its blades are unequal, and so it hums instead of screaming." },
    [H145_STABILIZER] = { .name = "Stabilizer", .note = "With a Plate on Each End", .away = { 1.2f, 0, 1.6f }, .pair = true,
        .story = "It keeps the body level during the flight. The plates at the ends work as fins and help the tail rotor, which can rest a little when the helicopter goes fast." },
    [H145_BOOM] = { .name = "Tail Boom", .note = "High, to Leave Room Below", .away = { 0, 0, 1.4f },
        .story = "It starts at the roof and not at the floor, so people can walk to the rear doors while the rotor turns. The shaft of the tail rotor runs along its back." },
    [H145_SKIDS] = { .name = "Skids", .note = "Tubes Instead of Wheels", .side = SIDE_LEVEL, .metal = true, .away = { 0, -1.3f, 0 },
        .story = "They are light, they never fail, and they stand on snow, sand or a rock. The cross tubes bend in a hard landing. In 2019 a pair of them touched the top of the Aconcagua, at 6,962 meters." },
    [H145_SEATS] = { .name = "Seats", .note = "For Crew and Passengers", .side = SIDE_LEVEL, .away = { 0, -2.3f, -2.6f },
        .story = "They hang from the walls and the roof more than from the floor. In a hard landing they sink slowly and take the energy of the blow. Up to ten passengers fit behind the pilots." },
    [H145_STRETCHER] = { .name = "Stretcher", .note = "A Small Intensive Care Unit", .away = { 0, -0.7f, 5.0f },
        .story = "The monitor, the oxygen and the patient enter together, and the doctor can reach the head and both sides. In many countries, this yellow or red helicopter brings the hospital to the road." },
    [H145_GEARBOX] = { .name = "Main Gearbox", .note = "It Joins Both Engines", .away = { 0, 2.9f, -1.9f },
        .story = "Two shafts enter and one leaves to the rotor, 100 times slower than the turbines. If an engine stops, a clutch lets it go, and the rotor can also keep turning with the wind of a descent." },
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
        .story = "Nobody has built more units of any other aircraft: over 44,000. It began as a Cessna 170 with the third wheel moved to the nose. In 1959 two pilots landed one after 64 days in the air. They took fuel and food from a moving truck.",
        .pieces = cessnaPieces, .pieceCount = CESSNA_COUNT, .rules = cessnaRules, .ruleCount = COUNT_OF(cessnaRules), .cuts = { -0.70f, 2.35f }, .cutCount = 2, .frameGap = 0.62f, .openFrom = -0.62f, .openTo = 2.0f, .lining = { 116, 134, 78, 255 }, .addMachines = AddCessnaMachines },
    [AIRCRAFT_EXTRA] = { .maker = "Extra, Germany", .firstFlight = "1988",
        .story = "Walter Extra is a German pilot who wanted to win championships, and he built his own aircraft for them. The 300 became the usual choice of the best aerobatic pilots of the 1990s. It rolls once in about a second.",
        .pieces = extraPieces, .pieceCount = EXTRA_COUNT, .rules = extraRules, .ruleCount = COUNT_OF(extraRules), .cuts = { -1.05f }, .cutCount = 1, .frameGap = 0.80f, .openFrom = -0.70f, .openTo = 1.6f, .lining = { 58, 62, 68, 255 }, .addMachines = AddExtraMachines },
    [AIRCRAFT_SPITFIRE] = { .maker = "Supermarine, United Kingdom", .firstFlight = "1936",
        .story = "Its designer, R. J. Mitchell, was already ill when he drew it, and he died in 1937 without seeing it in service. In 1940 it helped to stop the invasion of his country. More than 20,000 left the factories.",
        .pieces = spitfirePieces, .pieceCount = SPITFIRE_COUNT, .rules = spitfireRules, .ruleCount = COUNT_OF(spitfireRules), .cuts = { -0.98f }, .cutCount = 1, .frameGap = 0.52f, .openFrom = -0.10f, .openTo = 1.0f, .lining = { 122, 146, 104, 255 }, .addMachines = AddSpitfireMachines },
    [AIRCRAFT_F16] = { .maker = "General Dynamics, United States", .firstFlight = "1974",
        .story = "Its first flight was an accident. During a fast test on the runway it began to shake, and the pilot, Phil Oestricher, decided to take off to save it. He landed six minutes later. More than 4,600 have followed.",
        .pieces = f16Pieces, .pieceCount = F16_COUNT, .rules = f16Rules, .ruleCount = COUNT_OF(f16Rules), .cuts = { -6.0f }, .cutCount = 1, .frameGap = 0.85f, .openFrom = -5.2f, .openTo = -2.9f, .lining = { 158, 164, 92, 255 }, .addMachines = AddF16Machines },
    [AIRCRAFT_SR71] = { .maker = "Lockheed, United States", .firstFlight = "1964",
        .story = "Kelly Johnson and his team made it in secret with rulers and paper. In 1976 one reached 3,530 km/h, and no other jet with a crew has beaten it. When somebody fired a missile, the answer was to go faster. Nobody ever shot one down.",
        .pieces = sr71Pieces, .pieceCount = SR71_COUNT, .rules = sr71Rules, .ruleCount = COUNT_OF(sr71Rules), .cuts = { -14.4f }, .cutCount = 1, .frameGap = 1.6f, .openFrom = -13.0f, .openTo = -9.0f, .lining = { 92, 88, 84, 255 }, .addMachines = AddSR71Machines },
    [AIRCRAFT_A320] = { .maker = "Airbus, Europe", .firstFlight = "1987",
        .story = "Several countries of Europe joined to compete with Boeing, and this is the aircraft that made them equals. A computer checks every order of the pilots and does not let the aircraft stall. One of its family takes off every few seconds.",
        .pieces = a320Pieces, .pieceCount = A320_COUNT, .rules = a320Rules, .ruleCount = COUNT_OF(a320Rules), .cuts = { -18.0f, -14.6f, 10.2f }, .cutCount = 3, .frameGap = 1.35f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddA320Machines },
    [AIRCRAFT_APACHE] = { .maker = "Hughes, United States", .firstFlight = "1975",
        .story = "The army of the United States names its helicopters after Native nations, and this one honors the Apache. It was made to fly low at night, hide behind trees and stop tanks. Its crews say that they wear it instead of flying it.",
        .pieces = apachePieces, .pieceCount = APACHE_COUNT, .rules = apacheRules, .ruleCount = COUNT_OF(apacheRules), .cuts = { 3.0f }, .cutCount = 1, .frameGap = 0.75f, .openFrom = -3.8f, .openTo = 1.4f, .lining = { 116, 134, 78, 255 }, .addMachines = AddApacheMachines },
    [AIRCRAFT_H145] = { .maker = "Airbus Helicopters, Germany and France", .firstFlight = "1979",
        .story = "It comes from the BK 117, which Germany and Japan designed together. It fits on the roof of a hospital, and that made it an ambulance all over the world. In 2019 it was the first helicopter with two engines on top of the Aconcagua.",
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
