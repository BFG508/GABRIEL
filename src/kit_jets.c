// The pieces of the Typhoon, the F-14, the Su-47, the B-2, the Falcon 900, Concorde and the Tu-144, and their stories.
#include <math.h>
#include <stddef.h>

#include "kit_rules.h"

// --- Eurofighter Typhoon ---------------------------------------------------

enum { TYPHOON_FUSELAGE, TYPHOON_RADOME, TYPHOON_RADAR, TYPHOON_CANOPY, TYPHOON_SEAT, TYPHOON_CANARDS, TYPHOON_MISSILES, TYPHOON_TANKS, TYPHOON_PODS, TYPHOON_FLAPERONS, TYPHOON_WINGS, TYPHOON_FIN, TYPHOON_INTAKE, TYPHOON_GEAR, TYPHOON_GUN, TYPHOON_ENGINES, TYPHOON_COUNT };

static const PieceDef typhoonPieces[TYPHOON_COUNT] = {
    [TYPHOON_FUSELAGE] = { .name = "Fuselage", .note = "Carbon Fiber on Most of the Skin",
        .story = "Only a Small Part of the Surface Is Metal. The Aircraft Is Unstable, So a Computer Has to Hold It Straight All the Time. In Exchange, It Turns the Instant That the Pilot Asks for It." },
    [TYPHOON_RADOME] = { .name = "Radome", .note = "The Radar Looks Through It", .side = SIDE_BACK, .away = { 0, 0, -5.4f },
        .story = "Radio Waves Cross Its Glass Fiber Almost Without a Loss. The Tube at the Tip Feels the Pressure of the Air, and From It the Computers Work Out the Speed and the Height." },
    [TYPHOON_RADAR] = { .name = "Captor Radar", .note = "An Antenna That Turns", .away = { 0, 0, -2.6f },
        .story = "Motors Move the Flat Antenna So Fast That It Can Follow Many Targets at Once. Newer Typhoons Carry One With Over a Thousand Small Transmitters, Which Steers Its Beam Without Waiting for Any Motor." },
    [TYPHOON_CANOPY] = { .name = "Canopy", .note = "One Large Bubble", .away = { 0, 2.8f, -0.4f },
        .story = "The Pilot Sits High to See Behind the Tail. The Helmet Draws the Speed and the Targets on Its Glass, So the Pilot Can Aim a Missile by Looking at Something, Even at One Side." },
    [TYPHOON_SEAT] = { .name = "Ejection Seat", .note = "Martin-Baker Mk 16", .away = { 0, 4.6f, 0.4f },
        .story = "Martin-Baker Is a British Company That Has Saved More Than 7,700 Lives With Its Seats. Whoever Leaves an Aircraft With One of Them Can Join a Club, Which Gives a Tie to Its Members." },
    [TYPHOON_CANARDS] = { .name = "Canards", .note = "Small Wings in Front", .away = { 1.9f, 0.4f, -1.6f }, .pair = true,
        .story = "They Push the Nose Up Instead of Pushing the Tail Down, and So They Also Help to Lift. After Landing They Point Down and Hold Back the Aircraft Like Two Hands in the Wind." },
    [TYPHOON_MISSILES] = { .name = "Missiles", .note = "AMRAAM and IRIS-T", .metal = true, .away = { 3.6f, -2.3f, -1.4f }, .pair = true,
        .story = "The Four Long Ones Hide Half of Their Body in the Belly, Where They Disturb the Air Less. Each One Has Its Own Small Radar. The Short Ones Feel Heat and Turn Much More Tightly Than Any Aircraft." },
    [TYPHOON_TANKS] = { .name = "Drop Tanks", .note = "1,000 Liters Each", .away = { 2.6f, -2.0f, 1.8f }, .pair = true,
        .story = "They Give One More Hour of Flight or the Trip to a Far Base. These Can Fly Faster Than Sound With the Aircraft, Something That Few Tanks Can Do." },
    [TYPHOON_PODS] = { .name = "Wingtip Pods", .note = "The Ears of the Typhoon", .away = { 3.8f, 0, 0.4f }, .pair = true,
        .story = "They Listen for the Radars of Others and Answer With False Echoes. The Right One Also Keeps Two Decoys on Long Cables, and a Missile That Arrives Prefers to Follow Them." },
    [TYPHOON_FLAPERONS] = { .name = "Flaperons", .note = "The Whole Rear Edge", .away = { 2.4f, 0, 2.0f }, .pair = true,
        .story = "A Delta Wing Has No Tailplane, So Its Rear Edge Does the Job of the Flaps, the Ailerons and the Elevator. The Computer Moves the Four of Them a Little Many Times Per Second." },
    [TYPHOON_WINGS] = { .name = "Delta Wings", .note = "The Right One Comes From Spain", .away = { 2.4f, 0, 0 }, .pair = true,
        .story = "Four Countries Share the Work. The Left Wing Comes From Italy and the Right One From Spain, and They Meet for the First Time on the Assembly Line. A Triangle Is Strong, Thin and Full of Fuel." },
    [TYPHOON_FIN] = { .name = "Fin and Rudder", .note = "With the Cross of Saint Andrew", .away = { 0, 2.8f, 1.8f },
        .story = "The Black Cross on White Marks the Military Aircraft of Spain Since 1936. At the Base, a Mouth Takes Cold Air for the Systems That Keep the Pilot and the Computers Fresh." },
    [TYPHOON_INTAKE] = { .name = "Air Intake", .note = "It Looks Like a Smile", .side = SIDE_BACK, .away = { 0, -2.0f, -1.0f },
        .story = "Its Lower Lip Opens a Little When the Aircraft Flies Slowly With the Nose High, and More Air Enters. A Wall in the Middle Divides It, So That a Problem in One Engine Does Not Reach the Other." },
    [TYPHOON_GEAR] = { .name = "Landing Gear", .note = "Made for Short Runways", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.6f, 0.4f },
        .story = "With a Parachute at the Base of the Fin and Carbon Brakes, the Typhoon Stops in About 700 Meters. It Was Asked to Work From Damaged Bases, Where Only a Piece of the Runway Might Be Left." },
    [TYPHOON_GUN] = { .name = "Mauser Cannon", .note = "BK-27, One Barrel, 27 mm", .away = { 3.0f, 2.2f, -0.8f },
        .story = "Its Drum Turns Like the One of a Revolver and It Fires 28 Shots Per Second. The United Kingdom Wanted to Save Money and Leave It Out, and Then Found Out That Removing Its Weight Would Cost Even More." },
    [TYPHOON_ENGINES] = { .name = "Engines", .note = "Two Eurojet EJ200, 90 kN Each", .metal = true, .away = { 0, 0, 5.8f },
        .story = "Each One Has a Third Fewer Parts Than the Engine of the Tornado, Which Is as Large, and Gives More Thrust. Without the Afterburner They Can Already Take the Typhoon Past the Speed of Sound." },
};

static const KitRule typhoonRules[] = {
    { TYPHOON_FLAPERONS, KIND(AILERON), ANY }, { TYPHOON_CANARDS, KIND(ELEVATOR), ANY }, { TYPHOON_FIN, KIND(RUDDER), ANY }, { TYPHOON_GEAR, KIND(GEAR), ANY }, { TYPHOON_SEAT, KIND(SEAT), ANY }, { TYPHOON_ENGINES, KIND(NOZZLE), ANY },
    { TYPHOON_INTAKE, HULL(1), ANY }, { TYPHOON_CANOPY, HULL(2), ANY }, { TYPHOON_TANKS, HULL(3), ANY }, { TYPHOON_RADOME, HULL(0) | KIND(OTHER), 0, 9, -9, 9, -99, -6.75f },
    { TYPHOON_PODS, KIND(OTHER) | KIND(WING), 5.20f, 9, -9, 9, -9, 9 }, { TYPHOON_CANARDS, KIND(OTHER) | KIND(WING), 0.36f, 3, -0.6f, 0.2f, -6.6f, -4.7f },
    { TYPHOON_MISSILES, KIND(OTHER) | KIND(WING), 3.95f, 4.70f, -0.90f, -0.37f, -9, 9 }, { TYPHOON_MISSILES, KIND(OTHER) | KIND(WING), 0.40f, 1.05f, -1.55f, -0.98f, -1.7f, 2.3f }, { TYPHOON_MISSILES, KIND(OTHER) | KIND(WING), 0.40f, 1.05f, -1.25f, -0.70f, 2.3f, 6.2f },
    { TYPHOON_TANKS, KIND(OTHER) | KIND(WING), 1.85f, 2.85f, -1.3f, -0.45f, -2, 6 }, { TYPHOON_WINGS, KIND(WING) | KIND(OTHER), 1.05f, 9, -0.6f, 0.35f, -2.4f, 6 },
    { TYPHOON_FIN, KIND(WING) | KIND(OTHER), 0, 0.35f, 0.64f, 9, 1.8f, 9 }, { TYPHOON_INTAKE, KIND(OTHER), 0, 1.2f, -9, -0.50f, -3.2f, 0.2f },
};

static void AddTyphoonMachines(MeshBuilder *pieces, const ShapeLog *log) {
    static const Turbine ej200 = { .fanRadius = 0.37f, .coreRadius = 0.25f, .turbineRadius = 0.30f, .fan = 0.62f, .compressor = 0.66f, .burner = 0.26f, .turbine = 0.30f, .tail = 1.70f,
                                   .fanStages = 3, .compressorStages = 5, .turbineStages = 2, .fanBlades = 22, .ductRadius = 0.36f, .afterburner = true, .casing = { 156, 160, 158, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[TYPHOON_ENGINES], 0.50f * (float)side, 0.02f, 2.35f, 1.0f);
        AddTurbine(&pieces[TYPHOON_ENGINES], &ej200);
    }
    Place(&pieces[TYPHOON_RADAR], 0, 0.08f, -7.05f, 1.0f);
    AddRadar(&pieces[TYPHOON_RADAR], 0.26f, 0.80f);
    Place(&pieces[TYPHOON_GUN], 0.62f, 0.16f, -3.30f, 1.0f);
    AddWingGuns(&pieces[TYPHOON_GUN], 2.1f);
    AddSeats(&pieces[TYPHOON_SEAT], log, (Color){ 74, 80, 66, 255 }, SEAT_EJECTION);
}

const KitDef typhoonKit = { .maker = "Germany, Italy, Spain and the United Kingdom", .firstFlight = "1994",
    .story = "France Left the Project Because It Wanted a Smaller Aircraft for Its Carriers, and Made the Rafale. The Other Four Went on Together. The Typhoon Guards the Sky of Spain From Bases in Albacete, Gran Canaria and Seville.",
    .pieces = typhoonPieces, .pieceCount = TYPHOON_COUNT, .rules = typhoonRules, .ruleCount = COUNT_OF(typhoonRules), .cuts = { -6.75f }, .cutCount = 1, .frameGap = 0.85f, .openFrom = -6.0f, .openTo = -3.2f, .lining = { 158, 164, 92, 255 }, .addMachines = AddTyphoonMachines };

// --- F-14 Tomcat -----------------------------------------------------------

enum { TOMCAT_FUSELAGE, TOMCAT_RADOME, TOMCAT_RADAR, TOMCAT_CANOPY, TOMCAT_SEATS, TOMCAT_WINGS, TOMCAT_FLAPS, TOMCAT_FINS, TOMCAT_STABILATORS, TOMCAT_PHOENIX, TOMCAT_MISSILES, TOMCAT_INTAKES, TOMCAT_BOX, TOMCAT_GEAR, TOMCAT_GUN, TOMCAT_ENGINES, TOMCAT_COUNT };

static const PieceDef tomcatPieces[TOMCAT_COUNT] = {
    [TOMCAT_FUSELAGE] = { .name = "Fuselage", .note = "Two Engines Far Apart",
        .story = "The Flat Space Between the Engines, Which the Crews Called the Tunnel, Gives a Good Part of the Lift. The Long Hook at the Back Catches a Steel Cable on the Deck and Stops the Aircraft in Two Seconds." },
    [TOMCAT_RADOME] = { .name = "Radome", .note = "The Largest Nose of a Fighter", .side = SIDE_BACK, .away = { 0, 0, -6.0f },
        .story = "The Tomcat Was Designed Around the Radar That Goes in Here. On a Carrier It Folds Upward, Because the Elevators and the Hangar Have No Centimeter to Give Away." },
    [TOMCAT_RADAR] = { .name = "AWG-9 Radar", .note = "It Sees Over 150 km", .away = { 0, 0, -3.0f },
        .story = "In 1973 One Tomcat Fired Six Missiles at Six Targets in 38 Seconds, More Than 80 km Away. Four of Them Hit. No Other Fighter of Its Time Could Guide More Than One of Them at Once." },
    [TOMCAT_CANOPY] = { .name = "Canopy", .note = "For Two People", .away = { 0, 3.0f, -0.4f },
        .story = "Both Seats Share One Long Window, and an Explosive Charge Throws It Away Before They Leave. The Film Top Gun Shows What May Happen When It Does Not Fly Far Enough." },
    [TOMCAT_SEATS] = { .name = "Ejection Seats", .note = "Pilot and Radar Officer", .away = { 0, 5.0f, 0.4f },
        .story = "The Officer Behind Has No Controls to Fly. That Person Works the Radar, the Radio and the Navigation, and Looks Back in a Fight. The Rear Seat Goes Out First, So That the Fire of the Front One Does Not Burn It." },
    [TOMCAT_WINGS] = { .name = "Swing Wings", .note = "From 20 to 68 Degrees", .away = { 4.0f, 0, 0 }, .pair = true,
        .story = "Open They Land Slowly on a Ship, and Closed They Fly at Twice the Speed of Sound. A Computer Moves Them as the Speed Changes, and Its Chip Was One of the First Microprocessors. Its Designers Could Not Tell Anybody Until 1998." },
    [TOMCAT_FLAPS] = { .name = "Flaps", .note = "Almost the Whole Wing", .away = { 4.4f, 0, 2.6f }, .pair = true,
        .story = "There Is No Room for Ailerons, Since the Flaps Take All of the Rear Edge. To Roll, Small Plates Rise Above One Wing, and at High Speed the Two Halves of the Tail Do It Alone." },
    [TOMCAT_FINS] = { .name = "Fins and Rudders", .note = "With a Famous Skull", .away = { 1.0f, 3.0f, 2.2f }, .pair = true,
        .story = "Two Low Fins Fit Under the Roof of the Hangar of a Ship, and One Tall Fin Would Not. The Skull and the Crossed Bones Belong to the Jolly Rogers, a Squadron That Has Used Them Since 1943." },
    [TOMCAT_STABILATORS] = { .name = "Stabilators", .note = "They Also Roll the Aircraft", .away = { 2.6f, 0, 3.4f }, .pair = true,
        .story = "They Were the First Part of a Production Aircraft Made With Fibers of Boron. The Material Is Stiff and Light, and So Expensive That Few Aircraft Have Used It Again." },
    [TOMCAT_PHOENIX] = { .name = "Phoenix Missiles", .note = "AIM-54, Four Meters Long", .metal = true, .away = { 0, -3.4f, -2.2f },
        .story = "Each One Weighs 450 kg, Climbs Over 24 km High and Falls on a Target More Than 130 km Away. They Were Made to Stop Bombers Before Those Could Fire at the Fleet. Nobody Carried Anything Like Them." },
    [TOMCAT_MISSILES] = { .name = "Sparrow and Sidewinder", .note = "For the Shorter Distances", .metal = true, .away = { 3.0f, -1.8f, -2.4f }, .pair = true,
        .story = "The Sparrow Follows the Echo of the Radar, So the Tomcat Must Keep Looking at the Target. The Sidewinder Follows Heat, and Once It Leaves, the Crew Can Forget It." },
    [TOMCAT_INTAKES] = { .name = "Intakes and Nacelles", .note = "With Moving Ramps", .side = SIDE_BACK, .away = { 1.5f, -1.5f, 0.2f }, .pair = true,
        .story = "An Engine Cannot Swallow Air That Arrives Faster Than Sound. Three Ramps on the Roof of Each Intake Move With the Speed, Slow the Air Down in Steps and Let the Rest Escape Above." },
    [TOMCAT_BOX] = { .name = "Wing Box", .note = "Titanium, Joined in a Vacuum", .metal = true, .away = { 0, 3.4f, 0.6f },
        .story = "It Is the Bridge That Holds Both Wings by Their Two Big Bolts. Its 33 Parts of Titanium Were Welded With a Beam of Electrons, Inside a Chamber Without Air. It Survives When Other Parts Are Already Tired." },
    [TOMCAT_GEAR] = { .name = "Landing Gear", .note = "Made to Hit the Deck", .side = SIDE_LEVEL, .metal = true, .away = { 0, -4.4f, 1.0f },
        .story = "Nobody Lands Softly on a Ship. The Legs Take a Fall of Seven Meters Per Second, Day After Day. A Bar in the Nose Leg Hooks to the Catapult, Which Throws 30 Tonnes to 250 km/h in Two Seconds." },
    [TOMCAT_GUN] = { .name = "Vulcan Cannon", .note = "M61A1, 675 Rounds", .away = { -3.0f, 1.8f, -1.4f },
        .story = "The Fighter Before This One, the Phantom, Was Born Without a Gun, Because Everybody Thought That Missiles Would Be Enough. The War in Vietnam Showed the Mistake, and the Tomcat Has One on the Left of Its Nose." },
    [TOMCAT_ENGINES] = { .name = "Engines", .note = "Two Pratt & Whitney TF30", .metal = true, .away = { 0, 0, 6.6f },
        .story = "They Were Made for Another Aircraft and Did Not Like Quick Movements of the Throttle. The Secretary of the Navy Called It the Worst Match of an Engine and an Aircraft in Years. The Later F-14D Received Better Ones." },
};

static const KitRule tomcatRules[] = {
    { TOMCAT_FLAPS, KIND(FLAP), ANY }, { TOMCAT_STABILATORS, KIND(ELEVATOR), ANY }, { TOMCAT_FINS, KIND(RUDDER), ANY }, { TOMCAT_GEAR, KIND(GEAR), ANY }, { TOMCAT_SEATS, KIND(SEAT), ANY }, { TOMCAT_FUSELAGE, KIND(OTHER), 0, 0.5f, -9, -0.42f, -9.0f, -7.0f }, { TOMCAT_ENGINES, KIND(NOZZLE), ANY },
    { TOMCAT_CANOPY, HULL(1), ANY }, { TOMCAT_INTAKES, HULL(3), ANY }, { TOMCAT_RADOME, HULL(0) | KIND(OTHER), 0, 9, -9, 9, -99, -8.10f },
    { TOMCAT_PHOENIX, KIND(OTHER) | KIND(WING), 0, 1.02f, -9, -0.14f, -2.4f, 6.4f }, { TOMCAT_MISSILES, KIND(OTHER) | KIND(WING), 2.2f, 3.3f, -9, -0.10f, -2.3f, 2.2f },
    { TOMCAT_WINGS, KIND(WING) | KIND(OTHER), 3.05f, 99, -0.3f, 0.6f, -2, 4.6f }, { TOMCAT_STABILATORS, KIND(WING) | KIND(OTHER), 2.0f, 9, -0.6f, 0.2f, 5.4f, 12 },
    { TOMCAT_FINS, KIND(WING) | KIND(OTHER), 1.45f, 2.4f, 0.36f, 9, 4.0f, 12 }, { TOMCAT_INTAKES, KIND(WING), 1.45f, 2.2f, -9, -0.75f, 4.2f, 7.2f }, { TOMCAT_INTAKES, KIND(OTHER), 0.85f, 2.3f, -1.2f, 0.33f, -4, 7.8f },
};

static void AddTomcatMachines(MeshBuilder *pieces, const ShapeLog *log) {
    static const Turbine tf30 = { .fanRadius = 0.47f, .coreRadius = 0.33f, .turbineRadius = 0.40f, .fan = 0.72f, .compressor = 1.15f, .burner = 0.42f, .turbine = 0.55f, .tail = 2.60f,
                                  .fanStages = 3, .compressorStages = 9, .turbineStages = 4, .fanBlades = 28, .ductRadius = 0.50f, .afterburner = true, .casing = { 162, 164, 160, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[TOMCAT_ENGINES], 1.52f * (float)side, -0.24f, 2.20f, 1.0f);
        AddTurbine(&pieces[TOMCAT_ENGINES], &tf30);
    }
    Place(&pieces[TOMCAT_RADAR], 0, 0.06f, -8.55f, 1.0f);
    AddRadar(&pieces[TOMCAT_RADAR], 0.34f, 1.10f);
    Place(&pieces[TOMCAT_GUN], -0.48f, -0.24f, -7.20f, 1.0f);
    AddRotaryCannon(&pieces[TOMCAT_GUN], 1.88f);
    AddSeats(&pieces[TOMCAT_SEATS], log, (Color){ 74, 80, 66, 255 }, SEAT_EJECTION);
    // The box that carries the wings, with a bearing at each end.
    MeshBuilder *box = &pieces[TOMCAT_BOX];
    box->transform = MatrixIdentity();
    SetPaint(box, (Color){ 142, 146, 156, 255 }, 0.7f);
    AddBox(box, (Vector3){ 0, 0.14f, 0.95f }, (Vector3){ 4.7f, 0.20f, 0.92f });
    SetPaint(box, (Color){ 112, 116, 126, 255 }, 0.6f);
    for (int i = 0; i < 9; i++) AddBox(box, (Vector3){ -2.1f + 0.525f * (float)i, 0.14f, 0.95f }, (Vector3){ 0.05f, 0.24f, 0.98f });
    for (int side = -1; side <= 1; side += 2) {
        Vector3 bolt = { 2.72f * (float)side, 0.14f, 0.95f };
        SetPaint(box, (Color){ 142, 146, 156, 255 }, 0.7f);
        for (int k = -1; k <= 1; k += 2) AddTube(box, (Vector3){ bolt.x, bolt.y + 0.11f * (float)k - 0.02f, bolt.z }, (Vector3){ bolt.x, bolt.y + 0.11f * (float)k + 0.02f, bolt.z }, 0.48f, 0.48f, 28, true);
        SetPaint(box, (Color){ 206, 172, 92, 255 }, 0.7f);
        AddTube(box, (Vector3){ bolt.x, bolt.y - 0.20f, bolt.z }, (Vector3){ bolt.x, bolt.y + 0.20f, bolt.z }, 0.17f, 0.17f, 22, true);
        SetPaint(box, (Color){ 176, 180, 186, 255 }, 0.8f);     // The screw that moves the wing.
        AddTube(box, (Vector3){ 0.35f * (float)side, 0.20f, 0.10f }, (Vector3){ 2.45f * (float)side, 0.20f, 0.42f }, 0.045f, 0.045f, 12, true);
        AddTube(box, (Vector3){ 0.25f * (float)side, 0.20f, 0.085f }, (Vector3){ 0.60f * (float)side, 0.20f, 0.14f }, 0.10f, 0.10f, 16, true);
    }
}

const KitDef tomcatKit = { .maker = "Grumman, United States", .firstFlight = "1970",
    .story = "The First One Crashed on Its Second Flight, and Both Men Escaped. The Navy Flew 632 of Them, Until 2006. Iran Bought 79 Before Its Revolution, and Kept Some in the Air for Decades by Making the Spare Parts Itself.",
    .pieces = tomcatPieces, .pieceCount = TOMCAT_COUNT, .rules = tomcatRules, .ruleCount = COUNT_OF(tomcatRules), .cuts = { -8.10f }, .cutCount = 1, .frameGap = 0.95f, .openFrom = -7.2f, .openTo = -3.4f, .lining = { 158, 164, 92, 255 }, .addMachines = AddTomcatMachines };

// --- Su-47 Berkut ----------------------------------------------------------

enum { BERKUT_FUSELAGE, BERKUT_RADOME, BERKUT_CANOPY, BERKUT_SEAT, BERKUT_CANARDS, BERKUT_WINGS, BERKUT_FLAPS, BERKUT_STABILATORS, BERKUT_FINS, BERKUT_INTAKES, BERKUT_BOOMS, BERKUT_BAY, BERKUT_GEAR, BERKUT_ENGINES, BERKUT_COUNT };

static const PieceDef berkutPieces[BERKUT_COUNT] = {
    [BERKUT_FUSELAGE] = { .name = "Fuselage", .note = "Aluminum, Titanium and Steel",
        .story = "To Save Money, Sukhoi Took the Front of the Su-27 Family and Built the Rest Around It. The Money of the State Had Ended With the Soviet Union, and the Company Paid for the Aircraft Itself." },
    [BERKUT_RADOME] = { .name = "Radome", .note = "The Only White Part", .side = SIDE_BACK, .away = { 0, 0, -5.0f },
        .story = "There Is Room Inside for a Radar, but This Aircraft Was Made to Try a Wing. The Long Tube Measures the Air Before the Nose Disturbs It, and Its Small Vanes Show the Angle of the Flight." },
    [BERKUT_CANOPY] = { .name = "Canopy", .note = "The Same as on a Su-27", .away = { 0, 3.0f, -0.4f },
        .story = "The Glass Ball in Front of It, a Little to the Right, Finds Other Aircraft by Their Heat. Igor Votintsev Sat Behind This Glass on the First Flight, on 25 September 1997." },
    [BERKUT_SEAT] = { .name = "Ejection Seat", .note = "Its Back Leans 30 Degrees", .away = { 0, 4.8f, 0.4f },
        .story = "In a Turn at 9 g the Blood Weighs as Much as Iron and Leaves the Head. A Pilot Who Lies Back a Little Has the Heart Closer to the Eyes and Stays Awake for Longer." },
    [BERKUT_CANARDS] = { .name = "Canards", .note = "The First of Three Surfaces", .away = { 2.4f, 0.4f, -1.6f }, .pair = true,
        .story = "Canards, Wing and Tail Work Together, One Behind the Other. The Canards Move Whole, They Lift the Nose Without Pushing the Tail Down, and They Keep the Air Attached to the Root of the Wing." },
    [BERKUT_WINGS] = { .name = "Forward-Swept Wings", .note = "20 Degrees, the Other Way", .away = { 3.6f, 0, 0 }, .pair = true,
        .story = "The Air Slides Toward the Body and Not Toward the Tips, So the Ailerons Work When Another Wing Has Already Stalled. But the Tips Want to Twist Until They Break. Layers of Carbon Fiber, Placed at an Angle, Twist Them Back." },
    [BERKUT_FLAPS] = { .name = "Flaps and Ailerons", .note = "Along the Whole Rear Edge", .away = { 4.0f, 0, 2.6f }, .pair = true,
        .story = "In Most Aircraft the Tips Stall First and Take the Ailerons With Them. Here They Stall Last. The Berkut Could Point Its Nose Far Away From Its Path and Still Roll as the Pilot Wanted." },
    [BERKUT_STABILATORS] = { .name = "Stabilators", .note = "Swept Like an Arrow", .away = { 2.6f, 0, 3.4f }, .pair = true,
        .story = "They Are Small, Because the Canards Do Part of Their Work. They Move Whole and Can Also Turn One Against the Other, to Help the Aircraft Roll at High Speed." },
    [BERKUT_FINS] = { .name = "Fins and Rudders", .note = "They Lean Out", .away = { 1.0f, 3.0f, 2.2f }, .pair = true,
        .story = "They Also Come From the Su-27, With the Tips in White. Leaning Them Out Sends the Echo of a Radar to Another Place, and It Keeps Them Away From the Whirls of the Canards." },
    [BERKUT_INTAKES] = { .name = "Air Intakes", .note = "Hidden Below the Wing", .side = SIDE_BACK, .away = { 1.6f, -1.8f, -1.0f }, .pair = true,
        .story = "They Have the Shape of a Quarter of a Circle and No Moving Ramps. The Tunnel Behind Them Bends Like an S, So a Radar Cannot See the Fast Blades of the Engine Through the Hole." },
    [BERKUT_BOOMS] = { .name = "Tail Booms", .note = "One Is Longer Than the Other", .away = { 1.4f, -0.4f, 4.6f }, .pair = true,
        .story = "One Has Room for a Radar That Looks Back, and the Other for the Parachute That Brakes on the Runway. It Is One of the Few Aircraft in the World With a Different Tail on Each Side." },
    [BERKUT_BAY] = { .name = "Weapons Bay", .note = "Tried Here for the Su-57", .metal = true, .away = { 0, -3.4f, -0.6f },
        .story = "A Missile Under a Wing Shines on Any Radar. In 2006 and 2007 This Aircraft Opened and Closed the Doors of a Bay in Flight, to Learn How to Hide Them Inside the Next Fighter of Russia." },
    [BERKUT_GEAR] = { .name = "Landing Gear", .note = "Borrowed From the Su-27", .side = SIDE_LEVEL, .metal = true, .away = { 0, -4.4f, 0.8f },
        .story = "The Navy Wanted This Fighter for Its Carriers for a While, and Strong Legs Were Part of the Plan. They Fold Forward, So the Wind Helps to Open Them If the Hydraulics Fail." },
    [BERKUT_ENGINES] = { .name = "Engines", .note = "Two D-30F6, From the MiG-31", .metal = true, .away = { 0, 0, 6.4f },
        .story = "Nobody Had Money for New Engines, So It Uses the Ones of the Fastest Fighter of Russia. Each One Pushes With 15 Tonnes. Their Family Began on an Airliner, the Tu-134." },
};

static const KitRule berkutRules[] = {
    { BERKUT_FLAPS, KIND(FLAP) | KIND(AILERON), ANY }, { BERKUT_CANARDS, KIND(ELEVATOR), 0, 9, -9, 9, -9, 0 }, { BERKUT_STABILATORS, KIND(ELEVATOR), ANY }, { BERKUT_FINS, KIND(RUDDER), ANY }, { BERKUT_GEAR, KIND(GEAR), ANY }, { BERKUT_SEAT, KIND(SEAT), ANY }, { BERKUT_ENGINES, KIND(NOZZLE), ANY },
    { BERKUT_CANOPY, HULL(2), ANY }, { BERKUT_INTAKES, HULL(3), ANY }, { BERKUT_BOOMS, HULL(4), ANY }, { BERKUT_RADOME, HULL(0) | KIND(OTHER), 0, 9, -9, 9, -99, -11.60f }, { BERKUT_FUSELAGE, KIND(OTHER), 0, 0.5f, 0.5f, 9, -12, -10.7f },
    { BERKUT_FINS, KIND(WING) | KIND(OTHER), 2.2f, 3.2f, 0.26f, 9, 2.0f, 9 }, { BERKUT_WINGS, KIND(WING) | KIND(OTHER), 2.70f, 99, -0.4f, 0.6f, -2.6f, 3.7f }, { BERKUT_INTAKES, KIND(OTHER), 0.75f, 2.1f, -1.4f, 0.02f, -5.6f, 2.2f },
};

static void AddBerkutMachines(MeshBuilder *pieces, const ShapeLog *log) {
    static const Turbine d30 = { .fanRadius = 0.51f, .coreRadius = 0.36f, .turbineRadius = 0.42f, .fan = 0.95f, .compressor = 1.25f, .burner = 0.50f, .turbine = 0.55f, .tail = 2.70f,
                                 .fanStages = 5, .compressorStages = 10, .turbineStages = 4, .fanBlades = 30, .ductRadius = 0.55f, .afterburner = true, .casing = { 164, 162, 154, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[BERKUT_ENGINES], 0.72f * (float)side, -0.10f, 0.35f, 1.0f);
        AddTurbine(&pieces[BERKUT_ENGINES], &d30);
    }
    AddSeats(&pieces[BERKUT_SEAT], log, (Color){ 62, 72, 66, 255 }, SEAT_EJECTION);
    // The box of the bay, with two missiles on their arms and the doors open.
    MeshBuilder *bay = &pieces[BERKUT_BAY];
    bay->transform = MatrixIdentity();
    SetPaint(bay, (Color){ 196, 200, 196, 255 }, 0.3f);
    AddBox(bay, (Vector3){ 0, -0.34f, -1.55f }, (Vector3){ 0.92f, 0.04f, 5.2f });
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        AddBox(bay, (Vector3){ 0.46f * s, -0.62f, -1.55f }, (Vector3){ 0.03f, 0.56f, 5.2f });
        AddBox(bay, (Vector3){ 0, -0.62f, -1.55f + 2.6f * s }, (Vector3){ 0.92f, 0.56f, 0.04f });
        for (int i = 0; i < 9; i++) AddBox(bay, (Vector3){ 0.485f * s, -0.62f, -3.95f + 0.6f * (float)i }, (Vector3){ 0.04f, 0.56f, 0.05f });
        SetPaint(bay, (Color){ 58, 60, 65, 255 }, 0.4f);
        AddBox(bay, (Vector3){ 0.60f * s, -1.10f, -1.55f }, (Vector3){ 0.035f, 0.44f, 5.2f });
        SetPaint(bay, (Color){ 158, 160, 152, 255 }, 0.5f);
        for (int i = 0; i < 3; i++) AddBox(bay, (Vector3){ 0.55f * s, -0.90f, -3.55f + 2.0f * (float)i }, (Vector3){ 0.12f, 0.05f, 0.08f });
        SetPaint(bay, (Color){ 120, 124, 128, 255 }, 0.6f);
        AddBox(bay, (Vector3){ 0.22f * s, -0.46f, -1.5f }, (Vector3){ 0.09f, 0.18f, 1.5f });
        SetPaint(bay, (Color){ 232, 230, 224, 255 }, 0.5f);
        AddTube(bay, (Vector3){ 0.22f * s, -0.66f, -3.30f }, (Vector3){ 0.22f * s, -0.66f, 0.20f }, 0.10f, 0.10f, 18, true);
        AddTube(bay, (Vector3){ 0.22f * s, -0.66f, -3.30f }, (Vector3){ 0.22f * s, -0.66f, -3.85f }, 0.10f, 0.012f, 18, false);
        for (int f = 0; f < 4; f++) {
            float a = ((float)f + 0.5f) * PI * 0.5f, x = cosf(a), y = sinf(a);
            AddTube(bay, (Vector3){ 0.22f * s + x * 0.09f, -0.66f + y * 0.09f, -0.15f }, (Vector3){ 0.22f * s + x * 0.24f, -0.66f + y * 0.24f, 0.12f }, 0.030f, 0.012f, 6, true);
        }
        SetPaint(bay, (Color){ 196, 200, 196, 255 }, 0.3f);
    }
}

const KitDef berkutKit = { .maker = "Sukhoi, Russia", .firstFlight = "1997",
    .story = "Berkut Means Golden Eagle. Only One Was Built, With the Number 01. Its Wing Shines Near the Speed of Sound, but a Normal One Is Better Above It, and the Su-57 Took Its Place. It Showed Itself Again at an Air Show in 2019.",
    .pieces = berkutPieces, .pieceCount = BERKUT_COUNT, .rules = berkutRules, .ruleCount = COUNT_OF(berkutRules), .cuts = { -11.60f }, .cutCount = 1, .frameGap = 0.95f, .openFrom = -10.4f, .openTo = -7.6f, .lining = { 128, 150, 142, 255 }, .addMachines = AddBerkutMachines };

// --- B-2 Spirit ------------------------------------------------------------

enum { B2_BODY, B2_COCKPIT, B2_SEATS, B2_RADAR, B2_COVERS, B2_ENGINES, B2_RUDDERS, B2_ELEVONS, B2_WINGS, B2_TAIL, B2_LAUNCHERS, B2_GEAR, B2_COUNT };

static const PieceDef b2Pieces[B2_COUNT] = {
    [B2_BODY] = { .name = "Center Body", .note = "No Tail and No Straight Corners",
        .story = "A Radar Sees Best What Reflects Like a Mirror. Here Every Edge Runs in One of a Few Directions and Every Surface Bends, So the Waves Go Somewhere Else. On a Screen, the Whole Bomber Looks as Small as a Bird." },
    [B2_COCKPIT] = { .name = "Cockpit Section", .note = "Four Large Windows", .side = SIDE_BACK, .away = { 0, 1.2f, -5.2f },
        .story = "The Windows Look Small Only Because the Aircraft Is So Large. Thin Metal in the Glass Stops the Radar, Which Would Otherwise Find the Many Corners of the Cockpit." },
    [B2_SEATS] = { .name = "Crew Seats", .note = "For Pilot and Mission Commander", .away = { 0, 5.4f, -3.6f },
        .story = "Two People Fly Missions That Last More Than a Day. In 2001 One Crew Spent 44 Hours in the Air. Behind the Seats There Is Room to Lie Down, a Toilet and a Small Oven." },
    [B2_RADAR] = { .name = "Hidden Radar", .note = "AN/APQ-181, One on Each Side", .away = { 2.2f, 0.4f, -4.8f }, .pair = true,
        .story = "Its Two Flat Antennas Hide Behind the Front Edge. They Look at the Ground in Short Bursts That Are Hard to Notice, and Draw a Map to Avoid the Mountains and Find the Target." },
    [B2_COVERS] = { .name = "Engine Covers", .note = "Air Enters Above the Wing", .away = { 3.0f, 3.2f, 0 }, .pair = true,
        .story = "The Mouth Has Teeth, and Its Channel Bends Like an S, So Nobody Can See the Engines From the Front. The Gas Leaves Over a Wide Plate and Cools Down Before a Sensor Below Could Notice Its Heat." },
    [B2_ENGINES] = { .name = "Engines", .note = "Four General Electric F118", .metal = true, .away = { 5.4f, 2.4f, 5.8f }, .pair = true,
        .story = "They Come From the Same Family as the One of the F-16, but Without an Afterburner, Because Its Flame Would Give the Bomber Away. A B-2 Never Flies Faster Than Sound, and It Does Not Need To." },
    [B2_RUDDERS] = { .name = "Split Rudders", .note = "They Open Like a Mouth", .away = { 6.4f, 0, 4.0f }, .pair = true,
        .story = "Without a Fin, Something Has to Turn the Nose. Each of These Splits Into Two Plates That Brake on One Side, and the Aircraft Turns Toward Them. When Both Open, They Slow It Down for Landing." },
    [B2_ELEVONS] = { .name = "Elevons", .note = "Along the Teeth of the Rear Edge", .away = { 4.2f, 0, 4.8f }, .pair = true,
        .story = "They Climb, Dive and Roll the Aircraft at the Same Time. A Flying Wing Is Hard to Hold, and in 1949 a Crew Could Barely Do It With the YB-49. Computers Finally Solved the Problem." },
    [B2_WINGS] = { .name = "Wings", .note = "Span of 52.4 Meters", .away = { 4.2f, 0, 0 }, .pair = true,
        .story = "Jack Northrop Dreamed of an Aircraft That Was Only a Wing, and Saw His Own Cancelled. In 1980, Old and Ill, He Received Permission to See a Secret Model of the B-2. Its Span Is the One of His Last Wing." },
    [B2_TAIL] = { .name = "Beaver Tail", .note = "A Tail That Calms the Flight", .side = SIDE_BACK, .away = { 0, 0, 5.4f },
        .story = "The Point in the Middle Also Moves. When the Bomber Flies Low and the Air Is Rough, It Answers Each Gust by Itself, and the Crew Does Not Get Tired So Soon." },
    [B2_LAUNCHERS] = { .name = "Rotary Launchers", .note = "Eight Weapons on Each One", .metal = true, .away = { 0, -3.4f, 0 },
        .story = "They Turn Like the Drum of a Revolver and Bring the Next Weapon to the Door. Everything Travels Inside, Since Anything Below the Wing Would Shine on a Radar. The Doors Open for a Few Seconds Only." },
    [B2_GEAR] = { .name = "Landing Gear", .note = "From an Airliner", .side = SIDE_LEVEL, .metal = true, .away = { 0, -5.6f, 0 },
        .story = "To Save Time and Money, Its Legs Come From the Design of the Boeing 757 and 767. The Doors Have Teeth on Their Edges Too, So That Their Gaps Do Not Reflect a Radar." },
};

static const KitRule b2Rules[] = {
    { B2_RUDDERS, KIND(AILERON), ANY }, { B2_ELEVONS, KIND(ELEVATOR), ANY }, { B2_GEAR, KIND(GEAR), ANY }, { B2_COVERS, KIND(NOZZLE), ANY }, { B2_SEATS, KIND(SEAT) | KIND(COCKPIT), ANY }, { B2_COVERS, HULL(1), ANY },
    { B2_COCKPIT, HULL(0) | KIND(OTHER), 0, 3, -9, 9, -99, -5.0f }, { B2_TAIL, HULL(0) | KIND(OTHER), 0, 2.3f, -9, 9, 5.6f, 99 }, { B2_COVERS, KIND(OTHER), 3.0f, 7.2f, 0.2f, 9, -5.2f, 7 }, { B2_WINGS, KIND(WING) | KIND(OTHER), 2.4f, 99, -9, 9, -99, 99 }, { B2_WINGS, KIND(WING), ANY },
};

static void AddB2Machines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine f118 = { .fanRadius = 0.56f, .coreRadius = 0.34f, .turbineRadius = 0.42f, .fan = 0.60f, .compressor = 0.95f, .burner = 0.32f, .turbine = 0.55f, .tail = 0.50f,
                                  .fanStages = 3, .compressorStages = 9, .turbineStages = 3, .fanBlades = 26, .ductRadius = 0.54f, .casing = { 150, 154, 152, 255 } };
    for (int i = 0; i < 4; i++) {
        float s = i < 2 ? 1.0f : -1.0f;
        Place(&pieces[B2_ENGINES], s * (4.45f + 1.25f * (float)(i % 2)), 0.36f, -1.2f, 1.0f);
        AddTurbine(&pieces[B2_ENGINES], &f118);
    }
    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        Place(&pieces[B2_RADAR], s * 2.55f, -0.10f, -7.0f, 1.0f);
        AddRadar(&pieces[B2_RADAR], 0.34f, 0.80f);
        Place(&pieces[B2_LAUNCHERS], s * 1.25f, -0.20f, -3.4f, 1.0f);
        AddBombLauncher(&pieces[B2_LAUNCHERS], 5.6f);
        pieces[B2_SEATS].transform = MatrixIdentity();
        AddPilotSeat(&pieces[B2_SEATS], (Vector3){ s * 0.62f, 1.42f, -6.3f }, (Color){ 74, 80, 66, 255 }, SEAT_EJECTION);
    }
}

const KitDef b2Kit = { .maker = "Northrop, United States", .firstFlight = "1989",
    .story = "Only 21 Left the Factory, and With All the Research Each One Cost About Two Billion Dollars. They Sleep in Hangars With Cooled Air to Protect Their Skin. Nearly All of Them Carry the Name of a State, and This One Got the Name of the Whole Country.",
    .pieces = b2Pieces, .pieceCount = B2_COUNT, .rules = b2Rules, .ruleCount = COUNT_OF(b2Rules), .cuts = { -5.0f, 5.6f }, .cutCount = 2, .frameGap = 1.2f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 122, 130, 96, 255 }, .addMachines = AddB2Machines };

// --- Dassault Falcon 900 ---------------------------------------------------

enum { FALCON_CABIN, FALCON_RADOME, FALCON_RADAR, FALCON_COCKPIT, FALCON_AILERONS, FALCON_FLAPS, FALCON_WINGS, FALCON_NACELLES, FALCON_ENGINES, FALCON_DUCT, FALCON_CENTER, FALCON_FIN, FALCON_TAILPLANE, FALCON_REAR, FALCON_GEAR, FALCON_SEATS, FALCON_COUNT };

static const PieceDef falconPieces[FALCON_COUNT] = {
    [FALCON_CABIN] = { .name = "Fuselage", .note = "Twelve Windows on Each Side",
        .story = "Dassault Took the Falcon 50, Made the Cabin Longer and Wider and Kept the Three Engines. Up to 19 People Fit Inside, but Most Owners Prefer a Dozen Armchairs and a Sofa." },
    [FALCON_RADOME] = { .name = "Radome", .note = "The Radar Looks Through It", .side = SIDE_BACK, .away = { 0, 0, -4.4f },
        .story = "Metal Would Stop the Waves of the Radar, So the Tip of the Nose Is a Shell of Fiber. The Small Bent Tubes Behind It Measure the Speed." },
    [FALCON_RADAR] = { .name = "Weather Radar", .note = "It Draws the Rain Ahead", .away = { 0, 0, -2.4f },
        .story = "Drops of Water Send Back an Echo, and the Screen Shows Them in Green, Yellow and Red. A Small Aircraft Feels a Storm More Than an Airliner, So Its Pilots Look at This Picture Often." },
    [FALCON_COCKPIT] = { .name = "Cockpit Section", .note = "Two Pilots", .side = SIDE_BACK, .away = { 0, 0, -2.0f },
        .story = "Dassault Also Makes the Mirage and the Rafale, and Its Test Pilots Fly Both Families. That Is Why a Falcon Answers to the Hand More Like a Fighter Than Like an Airliner." },
    [FALCON_AILERONS] = { .name = "Ailerons", .note = "Hydraulics Move Them", .away = { 3.4f, 0, 2.4f }, .pair = true,
        .story = "In Most Business Jets of Its Time the Pilot Moved Them With the Arms, Through Cables. Here Hydraulics Do It, as in a Fighter, and a Spring Gives Back to the Hand the Feeling of the Air." },
    [FALCON_FLAPS] = { .name = "Flaps", .note = "With Slats in Front of the Wing", .away = { 2.6f, 0, 3.4f }, .pair = true,
        .story = "The Slats Open in Front and the Flaps Behind, and the Falcon Can Land as Slowly as a Propeller Aircraft. Many Small Airports Near a City Are Open to It and Closed to an Airliner." },
    [FALCON_WINGS] = { .name = "Wings", .note = "Swept Like the One of a Fighter", .away = { 3.0f, 0, 0 }, .pair = true,
        .story = "The Angle Changes After the First Third. The Inner Part Is Deep and Carries the Wheels and Much of the Fuel, and the Outer One Is Thin and Fast. The Spanish Roundel Is on the Left Above and on the Right Below." },
    [FALCON_NACELLES] = { .name = "Nacelles", .note = "They Open Like a Book", .side = SIDE_BACK, .away = { 2.2f, 0.4f, -0.6f }, .pair = true,
        .story = "With the Engines Behind the Cabin, the Noise Stays Behind Too. It Also Leaves the Wing Clean and the Stairs Short, So the Aircraft Needs No Help at an Airport to Let Its Passengers Out." },
    [FALCON_ENGINES] = { .name = "Side Engines", .note = "Garrett TFE731, With a Gear", .metal = true, .away = { 3.4f, 1.0f, 1.8f }, .pair = true,
        .story = "A Turbine Likes to Turn Fast and a Fan Likes to Turn Slowly. A Set of Gears Between Them Lets Each One Have What It Wants. The Airbus A320 Waited Until 2016 to Use the Same Idea." },
    [FALCON_DUCT] = { .name = "S-Duct", .note = "Air for the Third Engine", .side = SIDE_BACK, .away = { 0, 2.6f, -0.4f },
        .story = "The Air Enters Above the Cabin and Goes Down in the Shape of an S to the Engine in the Tail. A Fin With an Engine in the Middle Would Be Heavier. The Boeing 727 and the TriStar Did the Same." },
    [FALCON_CENTER] = { .name = "Center Engine", .note = "The Same as the Other Two", .metal = true, .away = { 0, -1.2f, 4.6f },
        .story = "With Two Engines, an Aircraft Had to Stay Near an Airport in Case One Failed. With Three, a Falcon Could Cross the Ocean in a Straight Line, and It Can Take Off With Two From a Shorter Runway." },
    [FALCON_FIN] = { .name = "Fin and Rudder", .note = "With the Cross of Saint Andrew", .away = { 0, 2.8f, 1.8f },
        .story = "The Black Cross on the Rudder Marks the Military Aircraft of Spain. The Five Falcon 900 of the 45th Wing Carry the King, the Prime Minister and the Government, From the Base of Torrejon." },
    [FALCON_TAILPLANE] = { .name = "Tailplane", .note = "It Points Down", .away = { 0, 3.4f, 3.8f },
        .story = "It Crosses the Fin in the Middle, Away From the Hot Air of the Engines. The Tips Hang Lower Than the Root, a Habit of the House That the Falcons Have Kept for Decades." },
    [FALCON_REAR] = { .name = "Rear Fuselage", .note = "It Holds Three Engines", .away = { 0, 0, 3.0f },
        .story = "Three Engines, a Fin and a Tailplane Hang From This Short Piece. A Small Turbine Inside It Gives Light and Cold Air on the Ground, So the Aircraft Can Wait for Its Passengers Anywhere." },
    [FALCON_GEAR] = { .name = "Landing Gear", .note = "Two Wheels on Each Leg", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.4f, 0 },
        .story = "The Main Legs Fold Toward the Middle, Into the Bulge Below the Wing. On the First Trip to the United States, in 1985, the Prototype Flew From Paris to Little Rock Without a Stop." },
    [FALCON_SEATS] = { .name = "Cabin Seats", .note = "Armchairs That Face Each Other", .side = SIDE_LEVEL, .away = { 0, 5.2f, 0 },
        .story = "The Cabin Has a Zone to Work, One to Eat and One to Sleep. Nobody Chooses a Seat by Its Number. The Air Is Renewed Every Few Minutes and Everything Can Be Changed, Also the Color of the Carpet." },
};

static const KitRule falconRules[] = {
    { FALCON_AILERONS, KIND(AILERON), ANY }, { FALCON_FLAPS, KIND(FLAP), ANY }, { FALCON_TAILPLANE, KIND(ELEVATOR), ANY }, { FALCON_FIN, KIND(RUDDER), ANY }, { FALCON_GEAR, KIND(GEAR), ANY }, { FALCON_COCKPIT, KIND(SEAT) | KIND(COCKPIT), ANY },
    { FALCON_CENTER, KIND(NOZZLE), 0, 0.8f, -9, 9, -99, 99 }, { FALCON_ENGINES, KIND(NOZZLE), ANY }, { FALCON_DUCT, HULL(2), ANY }, { FALCON_NACELLES, HULL(3), ANY }, { FALCON_NACELLES, KIND(OTHER) | KIND(WING), 1.26f, 2.7f, 0.0f, 1.3f, 2.9f, 6.7f }, { FALCON_NACELLES, KIND(WING), 0.8f, 1.6f, 0.4f, 0.8f, 3.6f, 6.3f },
    { FALCON_RADOME, HULL(0) | KIND(OTHER), 0, 2, -9, 9, -99, -8.95f }, { FALCON_COCKPIT, HULL(0) | KIND(OTHER), 0, 2, -9, 9, -99, -6.62f }, { FALCON_TAILPLANE, KIND(WING) | KIND(OTHER), 0.18f, 9, 2.3f, 3.3f, 7, 12 }, { FALCON_FIN, KIND(WING) | KIND(OTHER), 0, 0.5f, 1.9f, 9, 5.0f, 12 },
    { FALCON_WINGS, KIND(WING) | KIND(OTHER), 1.18f, 99, -1.4f, -0.2f, -4, 5 }, { FALCON_DUCT, KIND(OTHER), 0, 0.8f, 1.30f, 9, 2.5f, 9 }, { FALCON_REAR, HULL(0) | KIND(OTHER), 0, 2, -9, 9, 4.65f, 99 },
};

static void AddFalconMachines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine tfe731 = { .fanRadius = 0.37f, .coreRadius = 0.21f, .turbineRadius = 0.25f, .fan = 0.34f, .compressor = 0.55f, .burner = 0.24f, .turbine = 0.36f, .tail = 0.55f,
                                    .fanStages = 1, .compressorStages = 5, .turbineStages = 4, .fanBlades = 30, .ductRadius = 0.35f, .casing = { 160, 164, 162, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[FALCON_ENGINES], 1.98f * (float)side, 0.62f, 3.70f, 1.0f);
        AddTurbine(&pieces[FALCON_ENGINES], &tfe731);
    }
    Place(&pieces[FALCON_CENTER], 0, 0.42f, 7.20f, 1.0f);
    AddTurbine(&pieces[FALCON_CENTER], &tfe731);
    Place(&pieces[FALCON_RADAR], 0, -0.30f, -9.10f, 1.0f);
    AddRadar(&pieces[FALCON_RADAR], 0.26f, 0.60f);
    for (int side = -1; side <= 1; side += 2) {
        for (int row = 0; row < 6; row++) {
            Place(&pieces[FALCON_SEATS], 0.66f * (float)side, -0.66f, -4.2f + 1.12f * (float)row, 1.0f);
            if (row % 2 == 0) pieces[FALCON_SEATS].transform = MatrixMultiply(MatrixRotateY(PI), pieces[FALCON_SEATS].transform);      // One armchair looks at the next.
            AddSeatRow(&pieces[FALCON_SEATS], 1, 0.62f, (Color){ 176, 150, 116, 255 }, false);
        }
    }
    MeshBuilder *seats = &pieces[FALCON_SEATS];
    seats->transform = MatrixIdentity();
    SetPaint(seats, (Color){ 104, 98, 92, 255 }, 0.15f);
    AddBox(seats, (Vector3){ 0, -0.69f, -1.25f }, (Vector3){ 1.9f, 0.05f, 7.6f });
    SetPaint(seats, (Color){ 96, 62, 38, 255 }, 0.8f);      // Tables between the armchairs.
    for (int side = -1; side <= 1; side += 2) for (int i = 0; i < 3; i++) AddBox(seats, (Vector3){ 0.68f * (float)side, -0.10f, -3.64f + 2.24f * (float)i }, (Vector3){ 0.50f, 0.04f, 0.42f });
}

const KitDef falconKit = { .maker = "Dassault, France", .firstFlight = "1984",
    .story = "The Maker of the Mirage Also Builds Aircraft for Presidents and Companies, and Over 500 of This One Have Left Its Factory. This Is One of the Five That Carry the Government of Spain.",
    .pieces = falconPieces, .pieceCount = FALCON_COUNT, .rules = falconRules, .ruleCount = COUNT_OF(falconRules), .cuts = { -8.95f, -6.62f, 4.65f }, .cutCount = 3, .frameGap = 0.75f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddFalconMachines };

// --- Concorde --------------------------------------------------------------

enum { CONCORDE_CABIN, CONCORDE_NOSE, CONCORDE_RADAR, CONCORDE_COCKPIT, CONCORDE_ELEVONS, CONCORDE_WINGS, CONCORDE_BOXES, CONCORDE_ENGINES, CONCORDE_FIN, CONCORDE_TAIL, CONCORDE_TANKS, CONCORDE_GEAR, CONCORDE_SEATS, CONCORDE_COUNT };

static const PieceDef concordePieces[CONCORDE_COUNT] = {
    [CONCORDE_CABIN] = { .name = "Fuselage", .note = "It Grows in Flight",
        .story = "At Twice the Speed of Sound the Air Heats the Skin to More Than 90 Degrees, and the Aircraft Becomes Some 20 Centimeters Longer. A Gap Opened Next to the Engineer, and on Their Last Flights Some of Them Left a Cap in It." },
    [CONCORDE_NOSE] = { .name = "Droop Nose", .note = "12.5 Degrees Down to Land", .side = SIDE_BACK, .away = { 0, 0, -8.0f },
        .story = "A Delta Wing Lands With the Nose So High That It Hides the Runway. The Solution Was to Bend the Nose. A Glass Visor Rises in Front of the Windows for the Fast Part of the Trip and Takes the Heat." },
    [CONCORDE_RADAR] = { .name = "Weather Radar", .note = "To See the Storms Below", .away = { 0, 0, -4.8f },
        .story = "Concorde Flew Up to 18 km High, Above Nearly All the Clouds, and the Sky Looked Dark Blue at Noon. The Radar Was More Useful on the Way Up and on the Way Down." },
    [CONCORDE_COCKPIT] = { .name = "Cockpit Section", .note = "Two Pilots and an Engineer", .side = SIDE_BACK, .away = { 0, 0, -3.0f },
        .story = "The Engineer Sat Sideways, in Front of a Wall of Dials, and Moved the Fuel and the Doors of the Intakes. There Were More People Who Had Been in Space Than People With a License to Fly Concorde." },
    [CONCORDE_ELEVONS] = { .name = "Elevons", .note = "Six Along the Rear Edge", .away = { 5.4f, 0, 5.0f }, .pair = true,
        .story = "They Replace the Elevator, the Ailerons and the Flaps. The Orders of the Pilots Traveled by Wire in 1969, Almost 20 Years Before Any Other Airliner Did It." },
    [CONCORDE_WINGS] = { .name = "Ogival Wings", .note = "A Curve Between Slow and Fast", .away = { 5.4f, 0, 0 }, .pair = true,
        .story = "It Took Over 5,000 Hours in the Wind Tunnels to Find This Curve. At Low Speed the Front Edge Makes a Whirl Above the Wing That Sucks It Up, and So It Lands Without Flaps." },
    [CONCORDE_BOXES] = { .name = "Engine Boxes", .note = "From Mach 2 to Mach 0.5", .side = SIDE_BACK, .away = { 5.0f, -3.6f, -1.0f }, .pair = true,
        .story = "In Less Than Five Meters, the Ramps Inside Slow the Air Down From Twice to Half the Speed of Sound. The Air Pushes the Walls Forward as It Stops, and This Gives Most of the Thrust in Cruise." },
    [CONCORDE_ENGINES] = { .name = "Olympus Engines", .note = "Four, of 169 kN Each", .metal = true, .away = { 5.0f, -3.6f, 10.0f }, .pair = true,
        .story = "Their Grandfather Moved the Vulcan Bomber. They Are the Only Engines of an Airliner With an Afterburner That Worked Every Day, for the Takeoff and to Pass the Speed of Sound. Standing in Line They Burned Two Tonnes of Fuel." },
    [CONCORDE_FIN] = { .name = "Fin and Rudder", .note = "Two Rudders, One Above the Other", .away = { 0, 4.6f, 3.4f },
        .story = "A Pair of Systems Moves Each Half, So One Can Fail. At the End of the 1980s Some of the Panels Got Lost in Flight, and the Aircraft Landed Without Any Problem. Passengers Noticed Little More Than a Shake." },
    [CONCORDE_TAIL] = { .name = "Rear Fuselage", .note = "With a Small Wheel Below", .away = { 0, 0, 5.4f },
        .story = "The Nose Rises So Much on Takeoff That the Tail Could Touch the Ground. A Wheel Protects It. This Is Also the Place of the Tank That Balances the Aircraft in the Fast Part of the Flight." },
    [CONCORDE_TANKS] = { .name = "Balance Tanks", .note = "33 Tonnes of Moving Fuel", .away = { 0, 4.8f, 0 },
        .story = "Above the Speed of Sound the Lift Moves Back and the Nose Wants to Fall. Another Aircraft Would Correct It With the Tail and Lose Speed. Concorde Pumped Its Fuel to the Back, and Before Landing It Pumped It Forward Again." },
    [CONCORDE_GEAR] = { .name = "Landing Gear", .note = "Tall Legs and Carbon Brakes", .side = SIDE_LEVEL, .metal = true, .away = { 0, -6.0f, 0 },
        .story = "It Takes Off at 400 km/h, So Its Tires Suffer More Than Any Others. In the Year 2000 a Strip of Metal on the Runway Cut One of Them in Paris, a Piece Hit a Tank, and 113 People Died. It Flew Again, but Only Until 2003." },
    [CONCORDE_SEATS] = { .name = "Cabin Seats", .note = "One Hundred, Two and Two", .side = SIDE_LEVEL, .away = { 0, 8.6f, 0 },
        .story = "The Cabin Was as Narrow as the One of a Bus and the Windows as Small as a Passport. In Exchange, the Passengers Arrived in New York Earlier Than They Had Left Paris, by the Clock on the Wall." },
};

static const KitRule concordeRules[] = {
    { CONCORDE_NOSE, KIND(NOSE), ANY }, { CONCORDE_ELEVONS, KIND(AILERON) | KIND(ELEVATOR), ANY }, { CONCORDE_FIN, KIND(RUDDER), ANY }, { CONCORDE_GEAR, KIND(GEAR), ANY }, { CONCORDE_COCKPIT, KIND(SEAT) | KIND(COCKPIT), ANY }, { CONCORDE_ENGINES, KIND(NOZZLE), ANY },
    { CONCORDE_BOXES, HULL(1) | HULL(2), ANY }, { CONCORDE_COCKPIT, HULL(0) | KIND(OTHER) | KIND(WING), 0, 1.8f, -9, 9, -99, -22.05f }, { CONCORDE_FIN, KIND(WING), 0, 0.6f, 0.0f, 99, 9, 99 }, { CONCORDE_FIN, KIND(OTHER), 0, 0.5f, 1.75f, 99, 10, 99 }, { CONCORDE_TAIL, HULL(0) | KIND(OTHER), 0, 1.6f, -9, 9, 13.9f, 99 },
    { CONCORDE_BOXES, KIND(OTHER), 3.9f, 6.9f, -9, -1.12f, 1.2f, 18 }, { CONCORDE_WINGS, KIND(WING), ANY }, { CONCORDE_WINGS, KIND(OTHER), 1.55f, 99, -9, -0.7f, -20, 18 },
};

static void AddConcordeMachines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine olympus = { .fanRadius = 0.58f, .coreRadius = 0.46f, .turbineRadius = 0.52f, .fan = 0.95f, .compressor = 1.05f, .burner = 0.50f, .turbine = 0.50f, .tail = 2.40f,
                                     .fanStages = 5, .compressorStages = 5, .turbineStages = 2, .fanBlades = 24, .afterburner = true, .plain = true, .casing = { 158, 158, 152, 255 } };
    for (int i = 0; i < 4; i++) {
        float s = i < 2 ? 1.0f : -1.0f;
        Place(&pieces[CONCORDE_ENGINES], s * (4.72f + 1.28f * (float)(i % 2)), -1.88f, 8.6f, 1.0f);
        AddTurbine(&pieces[CONCORDE_ENGINES], &olympus);
    }
    Place(&pieces[CONCORDE_RADAR], 0, -0.24f, -29.6f, 1.0f);
    AddRadar(&pieces[CONCORDE_RADAR], 0.40f, 0.80f);
    const Color fuel = { 176, 182, 150, 255 };
    MeshBuilder *tanks = &pieces[CONCORDE_TANKS];
    tanks->transform = MatrixIdentity();
    AddTank(tanks, (Vector3){ 0, -0.95f, -14.2f }, (Vector3){ 2.0f, 0.62f, 6.4f }, fuel);
    AddTank(tanks, (Vector3){ 0, -0.95f, -5.6f }, (Vector3){ 2.0f, 0.62f, 6.4f }, fuel);
    AddTank(tanks, (Vector3){ 0, 0.30f, 18.6f }, (Vector3){ 1.5f, 1.35f, 6.6f }, fuel);
    SetPaint(tanks, (Color){ 168, 172, 178, 255 }, 0.7f);
    for (int side = -1; side <= 1; side += 2) AddTube(tanks, (Vector3){ 0.35f * (float)side, -0.95f, -2.4f }, (Vector3){ 0.35f * (float)side, -0.10f, 15.4f }, 0.07f, 0.07f, 10, true);
    for (int row = 0; row < 25; row++) {
        for (int side = -1; side <= 1; side += 2) {
            Place(&pieces[CONCORDE_SEATS], 0.72f * (float)side, -0.55f, -18.8f + 1.0f * (float)row + (row > 12 ? 1.4f : 0.0f), 1.0f);
            AddSeatRow(&pieces[CONCORDE_SEATS], 2, 0.98f, (Color){ 58, 74, 112, 255 }, true);
        }
    }
    MeshBuilder *seats = &pieces[CONCORDE_SEATS];
    seats->transform = MatrixIdentity();
    SetPaint(seats, (Color){ 88, 94, 104, 255 }, 0.15f);
    AddBox(seats, (Vector3){ 0, -0.58f, -6.0f }, (Vector3){ 2.5f, 0.06f, 27.0f });
}

const KitDef concordeKit = { .maker = "France and the United Kingdom", .firstFlight = "1969",
    .story = "Its Name Means Agreement, Although Both Countries Argued for Years About the Last Letter. Only 20 Were Built. In 1996 One Went From New York to London in 2 Hours, 52 Minutes and 59 Seconds, and No Airliner Has Done It Again.",
    .pieces = concordePieces, .pieceCount = CONCORDE_COUNT, .rules = concordeRules, .ruleCount = COUNT_OF(concordeRules), .cuts = { -22.05f, 13.9f }, .cutCount = 2, .frameGap = 1.8f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddConcordeMachines };

// --- Tupolev Tu-144 --------------------------------------------------------

enum { TU144_CABIN, TU144_NOSE, TU144_RADAR, TU144_COCKPIT, TU144_CANARDS, TU144_ELEVONS, TU144_WINGS, TU144_BOXES, TU144_ENGINES, TU144_FIN, TU144_TAIL, TU144_PARACHUTE, TU144_GEAR, TU144_SEATS, TU144_COUNT };

static const PieceDef tu144Pieces[TU144_COUNT] = {
    [TU144_CABIN] = { .name = "Fuselage", .note = "Longer and Wider Than Concorde",
        .story = "Most of It Is Aluminum, Which Gets Soft With Heat, and So Mach 2.2 Was the Limit. The Air That Had Cooled the Cabin Then Ran Between the Walls to Cool the Skin, and It Made a Lot of Noise." },
    [TU144_NOSE] = { .name = "Droop Nose", .note = "12 Degrees Down to Land", .side = SIDE_BACK, .away = { 0, 0, -8.0f },
        .story = "It Bends for the Same Reason as the One of Concorde. In Cruise It Hides the Windshield, and the Pilots See the Sky Only Through Small Windows on the Sides." },
    [TU144_RADAR] = { .name = "Radar", .note = "For Weather and Maps", .away = { 0, 0, -4.8f },
        .story = "Its Only Route Went From Moscow to Alma-Ata, Some 3,100 km Over Forests, Steppe and Desert. Few People Live There, So the Boom Bothered Almost Nobody." },
    [TU144_COCKPIT] = { .name = "Cockpit Section", .note = "Two Pilots and an Engineer", .side = SIDE_BACK, .away = { 0, 0, -3.0f },
        .story = "The First Prototype Had Ejection Seats for Its Crew, Something Very Rare in an Airliner. They Took Off on the Last Day of 1968 and Won the Race Against Concorde by Two Months." },
    [TU144_CANARDS] = { .name = "Mustache Canards", .note = "They Open Only to Land", .away = { 3.4f, 2.6f, -1.0f }, .pair = true,
        .story = "When the Elevons Go Down to Lift More, the Nose Falls. These Small Wings With Slots Hold It Up, and the Aircraft Can Land More Slowly. After That They Fold Back Into the Roof, Like a Mustache Under a Scarf." },
    [TU144_ELEVONS] = { .name = "Elevons", .note = "Eight, Made of Titanium", .away = { 5.8f, 0, 5.0f }, .pair = true,
        .story = "They Do the Work of the Elevator and of the Ailerons. Two Motors in a Long Cover Move Each One, and the Aircraft Can Fly Home If One of Them Stops." },
    [TU144_WINGS] = { .name = "Double Delta Wings", .note = "Two Angles, 76 and 57 Degrees", .away = { 5.8f, 0, 0 }, .pair = true,
        .story = "Close to the Body the Wing Is Sharp for the Fast Flight, and Farther Out It Opens for the Slow One. The Prototype Had a Curve Like the One of Concorde. This Shape Came Later, and It Works Better." },
    [TU144_BOXES] = { .name = "Engine Boxes", .note = "Moving Ramps Slow Down the Air", .side = SIDE_BACK, .away = { 3.2f, -4.2f, -1.0f }, .pair = true,
        .story = "On the Prototype the Four Engines Were Together in the Middle, and the Heat Punished the Tail. The Next Ones Moved Them Apart. The Main Wheels Fold Into the Narrow Space Between Two of Them." },
    [TU144_ENGINES] = { .name = "Kolesov Engines", .note = "Four RD-36-51, 200 kN Each", .metal = true, .away = { 3.2f, -4.2f, 10.0f }, .pair = true,
        .story = "The First Ones Needed the Afterburner All the Time to Stay at Mach 2 and Drank Too Much. These Do Without It. A Cone in the Middle of the Nozzle Moves and Changes the Size of the Hole." },
    [TU144_FIN] = { .name = "Fin and Rudder", .note = "Two Rudders, One Above the Other", .away = { 0, 5.0f, 3.4f },
        .story = "CCCP Is How SSSR Looks in Russian Letters, the Initials of the Soviet Union. This One, Number 77115, Was the Last to Be Finished, and It Lives at the Airfield of Zhukovsky." },
    [TU144_TAIL] = { .name = "Rear Fuselage", .note = "With Tanks for the Balance", .away = { 0, 0, 5.8f },
        .story = "Past the Speed of Sound the Lift Moves Back, and Pumps Send Fuel to the Tail to Follow It. NASA Rented a Tu-144 in the 1990s as a Laboratory, 20 Years After Its Last Passengers." },
    [TU144_PARACHUTE] = { .name = "Parachute", .note = "To Stop on the Runway", .away = { 0, -2.4f, 9.4f },
        .story = "The Engines Cannot Push Backward. After It Touched the Ground at Over 300 km/h, the Crew Opened a Parachute Behind the Tail. Hardly Any Other Airliner Has Needed One." },
    [TU144_GEAR] = { .name = "Landing Gear", .note = "Eight Wheels on Each Main Leg", .side = SIDE_LEVEL, .metal = true, .away = { 0, -7.0f, 0 },
        .story = "Many Runways in the Soviet Union Had Thin Concrete, So the Weight Is Shared Among Many Small Tires. In 1973 One Aircraft Broke Up at the Paris Air Show, and the Project Never Recovered From It." },
    [TU144_SEATS] = { .name = "Cabin Seats", .note = "Rows of Five", .side = SIDE_LEVEL, .away = { 0, 9.0f, 0 },
        .story = "Only 55 Flights Carried Passengers, Between November 1977 and June 1978. The Noise Was So Loud That People Two Seats Apart Wrote Notes to Each Other." },
};

static const KitRule tu144Rules[] = {
    { TU144_CANARDS, KIND(NOSE), 0, 9, -9, 9, -28.6f, 0 }, { TU144_NOSE, KIND(NOSE), ANY }, { TU144_ELEVONS, KIND(AILERON) | KIND(ELEVATOR), ANY }, { TU144_FIN, KIND(RUDDER), ANY }, { TU144_GEAR, KIND(GEAR), ANY }, { TU144_COCKPIT, KIND(SEAT) | KIND(COCKPIT), ANY }, { TU144_ENGINES, KIND(NOZZLE), ANY },
    { TU144_BOXES, HULL(2), ANY }, { TU144_ENGINES, KIND(OTHER), 1.2f, 4.8f, -3.2f, -1.4f, 16.25f, 19 }, { TU144_COCKPIT, HULL(0) | KIND(OTHER) | KIND(WING), 0, 2.0f, -9, 9, -99, -23.20f }, { TU144_FIN, KIND(WING), 0, 0.7f, 0.9f, 99, 9, 99 }, { TU144_FIN, KIND(OTHER), 0, 0.5f, 1.95f, 99, 12.8f, 99 },
    { TU144_TAIL, HULL(0) | KIND(OTHER), 0, 1.75f, -1.75f, 9, 12.6f, 99 }, { TU144_BOXES, KIND(OTHER), 1.0f, 5.2f, -9, -1.35f, -5.4f, 17 }, { TU144_WINGS, KIND(WING), ANY }, { TU144_WINGS, KIND(OTHER), 1.72f, 99, -9, -0.6f, -20, 18 },
};

static void AddTu144Machines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine kolesov = { .fanRadius = 0.70f, .coreRadius = 0.58f, .turbineRadius = 0.64f, .fan = 0.70f, .compressor = 1.60f, .burner = 0.60f, .turbine = 0.50f, .tail = 1.70f,
                                     .fanStages = 3, .compressorStages = 11, .turbineStages = 3, .fanBlades = 24, .plain = true, .casing = { 160, 158, 150, 255 } };
    for (int i = 0; i < 4; i++) {
        float s = i < 2 ? 1.0f : -1.0f;
        Place(&pieces[TU144_ENGINES], s * (2.12f + 1.76f * (float)(i % 2)), -2.16f, 10.8f, 1.0f);
        AddTurbine(&pieces[TU144_ENGINES], &kolesov);
    }
    Place(&pieces[TU144_RADAR], 0, -1.02f, -35.2f, 1.0f);
    AddRadar(&pieces[TU144_RADAR], 0.34f, 0.80f);
    for (int row = 0; row < 28; row++) {
        float z = -20.2f + 1.0f * (float)row + (row > 10 ? 1.6f : 0.0f);
        Place(&pieces[TU144_SEATS], -0.62f, -0.62f, z, 1.0f);
        AddSeatRow(&pieces[TU144_SEATS], 3, 1.42f, (Color){ 156, 66, 52, 255 }, true);
        Place(&pieces[TU144_SEATS], 0.92f, -0.62f, z, 1.0f);
        AddSeatRow(&pieces[TU144_SEATS], 2, 0.96f, (Color){ 156, 66, 52, 255 }, true);
    }
    MeshBuilder *seats = &pieces[TU144_SEATS];
    seats->transform = MatrixIdentity();
    SetPaint(seats, (Color){ 88, 94, 104, 255 }, 0.15f);
    AddBox(seats, (Vector3){ 0, -0.65f, -5.8f }, (Vector3){ 3.0f, 0.06f, 30.0f });
    // A canopy with twelve cloth panels, its lines and the hook.
    MeshBuilder *cloth = &pieces[TU144_PARACHUTE];
    cloth->transform = MatrixTranslate(0.0f, 0.10f, 21.6f);
    enum { PANELS = 24, STEPS = 6 };
    const float radius = 1.7f;
    for (int i = 0; i < PANELS; i++) {
        float a0 = (float)i / (float)PANELS * 2.0f * PI, a1 = (float)(i + 1) / (float)PANELS * 2.0f * PI;
        SetPaint(cloth, i % 4 < 2 ? (Color){ 226, 112, 44, 255 } : (Color){ 236, 232, 222, 255 }, 0.05f);
        for (int k = 0; k < STEPS; k++) {
            float b0 = 0.16f + (PI * 0.5f - 0.16f) * (float)k / (float)STEPS, b1 = 0.16f + (PI * 0.5f - 0.16f) * (float)(k + 1) / (float)STEPS;
            Vector3 p[4] = { { cosf(a0) * sinf(b0), sinf(a0) * sinf(b0), cosf(b0) }, { cosf(a1) * sinf(b0), sinf(a1) * sinf(b0), cosf(b0) }, { cosf(a1) * sinf(b1), sinf(a1) * sinf(b1), cosf(b1) }, { cosf(a0) * sinf(b1), sinf(a0) * sinf(b1), cosf(b1) } };
            Vector3 out = Vector3Normalize(Vector3Add(p[0], p[2])), q[4];
            for (int n = 0; n < 4; n++) q[n] = (Vector3){ p[n].x * radius, p[n].y * radius, 2.6f + p[n].z * radius * 0.75f };
            AddQuad(cloth, q[0], q[1], q[2], q[3], out);
            AddQuad(cloth, q[0], q[1], q[2], q[3], Vector3Negate(out));
        }
        if (i % 2 == 0) {
            SetPaint(cloth, (Color){ 210, 206, 192, 255 }, 0.1f);
            AddTube(cloth, (Vector3){ cosf(a0) * radius, sinf(a0) * radius, 2.6f }, (Vector3){ 0, 0, 0.2f }, 0.012f, 0.012f, 4, false);
        }
    }
    SetPaint(cloth, (Color){ 150, 154, 160, 255 }, 0.8f);
    AddTube(cloth, (Vector3){ 0, 0, 0.25f }, (Vector3){ 0, 0, -0.35f }, 0.06f, 0.06f, 12, true);
}

const KitDef tu144Kit = { .maker = "Tupolev, Soviet Union", .firstFlight = "1968",
    .story = "The Press Called It Concordski, but Inside It Is Another Aircraft. It Flew First, It Passed the Speed of Sound First and It Retired First: After 102 Trips, Because It Was Expensive, Loud and Broke Down Too Often.",
    .pieces = tu144Pieces, .pieceCount = TU144_COUNT, .rules = tu144Rules, .ruleCount = COUNT_OF(tu144Rules), .cuts = { -23.20f, 12.6f }, .cutCount = 2, .frameGap = 1.8f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 128, 150, 142, 255 }, .addMachines = AddTu144Machines };
