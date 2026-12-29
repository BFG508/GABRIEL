// The pieces of the Typhoon, the F-14, the Su-47, the B-2, the Falcon 900, Concorde and the Tu-144, and their stories.
#include <math.h>
#include <stddef.h>

#include "kit_rules.h"

// --- Eurofighter Typhoon ---------------------------------------------------

enum { TYPHOON_FUSELAGE, TYPHOON_RADOME, TYPHOON_RADAR, TYPHOON_CANOPY, TYPHOON_SEAT, TYPHOON_CANARDS, TYPHOON_MISSILES, TYPHOON_TANKS, TYPHOON_PODS, TYPHOON_FLAPERONS, TYPHOON_WINGS, TYPHOON_FIN, TYPHOON_INTAKE, TYPHOON_GEAR, TYPHOON_GUN, TYPHOON_ENGINES, TYPHOON_COUNT };

static const PieceDef typhoonPieces[TYPHOON_COUNT] = {
    [TYPHOON_FUSELAGE] = { .name = "Fuselage", .note = "Carbon Fiber on Most of the Skin",
        .story = "Only a small part of the surface is metal. The aircraft is unstable, so a computer has to hold it straight all the time. In exchange, it turns the instant that the pilot asks for it." },
    [TYPHOON_RADOME] = { .name = "Radome", .note = "The Radar Looks Through It", .side = SIDE_BACK, .away = { 0, 0, -5.4f },
        .story = "Radio waves cross its glass fiber almost without a loss. The tube at the tip feels the pressure of the air, and from it the computers work out the speed and the height." },
    [TYPHOON_RADAR] = { .name = "Captor Radar", .note = "An Antenna That Turns", .away = { 0, 0, -2.6f },
        .story = "Motors move the flat antenna so fast that it can follow many targets at once. Newer Typhoons carry one with over a thousand small transmitters, which steers its beam without waiting for any motor." },
    [TYPHOON_CANOPY] = { .name = "Canopy", .note = "One Large Bubble", .away = { 0, 2.8f, -0.4f },
        .story = "The pilot sits high to see behind the tail. The helmet draws the speed and the targets on its glass, so the pilot can aim a missile by looking at something, even at one side." },
    [TYPHOON_SEAT] = { .name = "Ejection Seat", .note = "Martin-Baker Mk 16", .away = { 0, 4.6f, 0.4f },
        .story = "Martin-Baker is a British company that has saved more than 7,700 lives with its seats. Whoever leaves an aircraft with one of them can join a club, which gives a tie to its members." },
    [TYPHOON_CANARDS] = { .name = "Canards", .note = "Small Wings in Front", .away = { 1.9f, 0.4f, -1.6f }, .pair = true,
        .story = "They push the nose up instead of pushing the tail down, and so they also help to lift. After landing they point down and hold back the aircraft like two hands in the wind." },
    [TYPHOON_MISSILES] = { .name = "Missiles", .note = "AMRAAM and IRIS-T", .metal = true, .away = { 3.6f, -2.3f, -1.4f }, .pair = true,
        .story = "The four long ones hide half of their body in the belly, where they disturb the air less. Each one has its own small radar. The short ones feel heat and turn much more tightly than any aircraft." },
    [TYPHOON_TANKS] = { .name = "Drop Tanks", .note = "1,000 Liters Each", .away = { 2.6f, -2.0f, 1.8f }, .pair = true,
        .story = "They give one more hour of flight or the trip to a far base. These can fly faster than sound with the aircraft, something that few tanks can do." },
    [TYPHOON_PODS] = { .name = "Wingtip Pods", .note = "The Ears of the Typhoon", .away = { 3.8f, 0, 0.4f }, .pair = true,
        .story = "They listen for the radars of others and answer with false echoes. The right one also keeps two decoys on long cables, and a missile that arrives prefers to follow them." },
    [TYPHOON_FLAPERONS] = { .name = "Flaperons", .note = "The Whole Rear Edge", .away = { 2.4f, 0, 2.0f }, .pair = true,
        .story = "A delta wing has no tailplane, so its rear edge does the job of the flaps, the ailerons and the elevator. The computer moves the four of them a little many times per second." },
    [TYPHOON_WINGS] = { .name = "Delta Wings", .note = "The Right One Comes From Spain", .away = { 2.4f, 0, 0 }, .pair = true,
        .story = "Four countries share the work. The left wing comes from Italy and the right one from Spain, and they meet for the first time on the assembly line. A triangle is strong, thin and full of fuel." },
    [TYPHOON_FIN] = { .name = "Fin and Rudder", .note = "With the Cross of Saint Andrew", .away = { 0, 2.8f, 1.8f },
        .story = "The black cross on white marks the military aircraft of Spain since 1936. At the base, a mouth takes cold air for the systems that keep the pilot and the computers fresh." },
    [TYPHOON_INTAKE] = { .name = "Air Intake", .note = "It Looks Like a Smile", .side = SIDE_BACK, .away = { 0, -2.0f, -1.0f },
        .story = "Its lower lip opens a little when the aircraft flies slowly with the nose high, and more air enters. A wall in the middle divides it, so that a problem in one engine does not reach the other." },
    [TYPHOON_GEAR] = { .name = "Landing Gear", .note = "Made for Short Runways", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.6f, 0.4f },
        .story = "With a parachute at the base of the fin and carbon brakes, the Typhoon stops in about 700 meters. It was asked to work from damaged bases, where only a piece of the runway might be left." },
    [TYPHOON_GUN] = { .name = "Mauser Cannon", .note = "BK-27, One Barrel, 27 mm", .away = { 3.0f, 2.2f, -0.8f },
        .story = "Its drum turns like the one of a revolver and it fires 28 shots per second. The United Kingdom wanted to save money and leave it out, and then found out that removing its weight would cost even more." },
    [TYPHOON_ENGINES] = { .name = "Engines", .note = "Two Eurojet EJ200, 90 kN Each", .metal = true, .away = { 0, 0, 5.8f },
        .story = "Each one has a third fewer parts than the engine of the Tornado, which is as large, and gives more thrust. Without the afterburner they can already take the Typhoon past the speed of sound." },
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
    .story = "France left the project because it wanted a smaller aircraft for its carriers, and made the Rafale. The other four went on together. The Typhoon guards the sky of Spain from bases in Albacete, Gran Canaria and Seville.",
    .pieces = typhoonPieces, .pieceCount = TYPHOON_COUNT, .rules = typhoonRules, .ruleCount = COUNT_OF(typhoonRules), .cuts = { -6.75f }, .cutCount = 1, .frameGap = 0.85f, .openFrom = -6.0f, .openTo = -3.2f, .lining = { 158, 164, 92, 255 }, .addMachines = AddTyphoonMachines };

// --- F-14 Tomcat -----------------------------------------------------------

enum { TOMCAT_FUSELAGE, TOMCAT_RADOME, TOMCAT_RADAR, TOMCAT_CANOPY, TOMCAT_SEATS, TOMCAT_WINGS, TOMCAT_FLAPS, TOMCAT_FINS, TOMCAT_STABILATORS, TOMCAT_PHOENIX, TOMCAT_MISSILES, TOMCAT_INTAKES, TOMCAT_BOX, TOMCAT_GEAR, TOMCAT_GUN, TOMCAT_ENGINES, TOMCAT_COUNT };

static const PieceDef tomcatPieces[TOMCAT_COUNT] = {
    [TOMCAT_FUSELAGE] = { .name = "Fuselage", .note = "Two Engines Far Apart",
        .story = "The flat space between the engines, which the crews called the tunnel, gives a good part of the lift. The long hook at the back catches a steel cable on the deck and stops the aircraft in two seconds." },
    [TOMCAT_RADOME] = { .name = "Radome", .note = "The Largest Nose of a Fighter", .side = SIDE_BACK, .away = { 0, 0, -6.0f },
        .story = "The Tomcat was designed around the radar that goes in here. On a carrier it folds upward, because the elevators and the hangar have no centimeter to give away." },
    [TOMCAT_RADAR] = { .name = "AWG-9 Radar", .note = "It Sees Over 150 km", .away = { 0, 0, -3.0f },
        .story = "In 1973 one Tomcat fired six missiles at six targets in 38 seconds, more than 80 km away. Four of them hit. No other fighter of its time could guide more than one of them at once." },
    [TOMCAT_CANOPY] = { .name = "Canopy", .note = "For Two People", .away = { 0, 3.0f, -0.4f },
        .story = "Both seats share one long window, and an explosive charge throws it away before they leave. The film Top Gun shows what may happen when it does not fly far enough." },
    [TOMCAT_SEATS] = { .name = "Ejection Seats", .note = "Pilot and Radar Officer", .away = { 0, 5.0f, 0.4f },
        .story = "The officer behind has no controls to fly. That person works the radar, the radio and the navigation, and looks back in a fight. The rear seat goes out first, so that the fire of the front one does not burn it." },
    [TOMCAT_WINGS] = { .name = "Swing Wings", .note = "From 20 to 68 Degrees", .away = { 4.0f, 0, 0 }, .pair = true,
        .story = "Open they land slowly on a ship, and closed they fly at twice the speed of sound. A computer moves them as the speed changes, and its chip was one of the first microprocessors. Its designers could not tell anybody until 1998." },
    [TOMCAT_FLAPS] = { .name = "Flaps", .note = "Almost the Whole Wing", .away = { 4.4f, 0, 2.6f }, .pair = true,
        .story = "There is no room for ailerons, since the flaps take all of the rear edge. To roll, small plates rise above one wing, and at high speed the two halves of the tail do it alone." },
    [TOMCAT_FINS] = { .name = "Fins and Rudders", .note = "With a Famous Skull", .away = { 1.0f, 3.0f, 2.2f }, .pair = true,
        .story = "Two low fins fit under the roof of the hangar of a ship, and one tall fin would not. The skull and the crossed bones belong to the Jolly Rogers, a squadron that has used them since 1943." },
    [TOMCAT_STABILATORS] = { .name = "Stabilators", .note = "They Also Roll the Aircraft", .away = { 2.6f, 0, 3.4f }, .pair = true,
        .story = "They were the first part of a production aircraft made with fibers of boron. The material is stiff and light, and so expensive that few aircraft have used it again." },
    [TOMCAT_PHOENIX] = { .name = "Phoenix Missiles", .note = "AIM-54, Four Meters Long", .metal = true, .away = { 0, -3.4f, -2.2f },
        .story = "Each one weighs 450 kg, climbs over 24 km high and falls on a target more than 130 km away. They were made to stop bombers before those could fire at the fleet. Nobody carried anything like them." },
    [TOMCAT_MISSILES] = { .name = "Sparrow and Sidewinder", .note = "For the Shorter Distances", .metal = true, .away = { 3.0f, -1.8f, -2.4f }, .pair = true,
        .story = "The Sparrow follows the echo of the radar, so the Tomcat must keep looking at the target. The Sidewinder follows heat, and once it leaves, the crew can forget it." },
    [TOMCAT_INTAKES] = { .name = "Intakes and Nacelles", .note = "With Moving Ramps", .side = SIDE_BACK, .away = { 1.5f, -1.5f, 0.2f }, .pair = true,
        .story = "An engine cannot swallow air that arrives faster than sound. Three ramps on the roof of each intake move with the speed, slow the air down in steps and let the rest escape above." },
    [TOMCAT_BOX] = { .name = "Wing Box", .note = "Titanium, Joined in a Vacuum", .metal = true, .away = { 0, 3.4f, 0.6f },
        .story = "It is the bridge that holds both wings by their two big bolts. Its 33 parts of titanium were welded with a beam of electrons, inside a chamber without air. It survives when other parts are already tired." },
    [TOMCAT_GEAR] = { .name = "Landing Gear", .note = "Made to Hit the Deck", .side = SIDE_LEVEL, .metal = true, .away = { 0, -4.4f, 1.0f },
        .story = "Nobody lands softly on a ship. The legs take a fall of seven meters per second, day after day. A bar in the nose leg hooks to the catapult, which throws 30 tonnes to 250 km/h in two seconds." },
    [TOMCAT_GUN] = { .name = "Vulcan Cannon", .note = "M61A1, 675 Rounds", .away = { -3.0f, 1.8f, -1.4f },
        .story = "The fighter before this one, the Phantom, was born without a gun, because everybody thought that missiles would be enough. The war in Vietnam showed the mistake, and the Tomcat has one on the left of its nose." },
    [TOMCAT_ENGINES] = { .name = "Engines", .note = "Two Pratt & Whitney TF30", .metal = true, .away = { 0, 0, 6.6f },
        .story = "They were made for another aircraft and did not like quick movements of the throttle. The Secretary of the Navy called it the worst match of an engine and an aircraft in years. The later F-14D received better ones." },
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
    .story = "The first one crashed on its second flight, and both men escaped. The Navy flew 632 of them, until 2006. Iran bought 79 before its revolution, and kept some in the air for decades by making the spare parts itself.",
    .pieces = tomcatPieces, .pieceCount = TOMCAT_COUNT, .rules = tomcatRules, .ruleCount = COUNT_OF(tomcatRules), .cuts = { -8.10f }, .cutCount = 1, .frameGap = 0.95f, .openFrom = -7.2f, .openTo = -3.4f, .lining = { 158, 164, 92, 255 }, .addMachines = AddTomcatMachines };

// --- Su-47 Berkut ----------------------------------------------------------

enum { BERKUT_FUSELAGE, BERKUT_RADOME, BERKUT_CANOPY, BERKUT_SEAT, BERKUT_CANARDS, BERKUT_WINGS, BERKUT_FLAPS, BERKUT_STABILATORS, BERKUT_FINS, BERKUT_INTAKES, BERKUT_BOOMS, BERKUT_BAY, BERKUT_GEAR, BERKUT_ENGINES, BERKUT_COUNT };

static const PieceDef berkutPieces[BERKUT_COUNT] = {
    [BERKUT_FUSELAGE] = { .name = "Fuselage", .note = "Aluminum, Titanium and Steel",
        .story = "To save money, Sukhoi took the front of the Su-27 family and built the rest around it. The money of the state had ended with the Soviet Union, and the company paid for the aircraft itself." },
    [BERKUT_RADOME] = { .name = "Radome", .note = "The Only White Part", .side = SIDE_BACK, .away = { 0, 0, -5.0f },
        .story = "There is room inside for a radar, but this aircraft was made to try a wing. The long tube measures the air before the nose disturbs it, and its small vanes show the angle of the flight." },
    [BERKUT_CANOPY] = { .name = "Canopy", .note = "The Same as on a Su-27", .away = { 0, 3.0f, -0.4f },
        .story = "The glass ball in front of it, a little to the right, finds other aircraft by their heat. Igor Votintsev sat behind this glass on the first flight, on 25 September 1997." },
    [BERKUT_SEAT] = { .name = "Ejection Seat", .note = "Its Back Leans 30 Degrees", .away = { 0, 4.8f, 0.4f },
        .story = "In a turn at 9 g the blood weighs as much as iron and leaves the head. A pilot who lies back a little has the heart closer to the eyes and stays awake for longer." },
    [BERKUT_CANARDS] = { .name = "Canards", .note = "The First of Three Surfaces", .away = { 2.4f, 0.4f, -1.6f }, .pair = true,
        .story = "Canards, wing and tail work together, one behind the other. The canards move whole, they lift the nose without pushing the tail down, and they keep the air attached to the root of the wing." },
    [BERKUT_WINGS] = { .name = "Forward-Swept Wings", .note = "20 Degrees, the Other Way", .away = { 3.6f, 0, 0 }, .pair = true,
        .story = "The air slides toward the body and not toward the tips, so the ailerons work when another wing has already stalled. But the tips want to twist until they break. Layers of carbon fiber, placed at an angle, twist them back." },
    [BERKUT_FLAPS] = { .name = "Flaps and Ailerons", .note = "Along the Whole Rear Edge", .away = { 4.0f, 0, 2.6f }, .pair = true,
        .story = "In most aircraft the tips stall first and take the ailerons with them. Here they stall last. The Berkut could point its nose far away from its path and still roll as the pilot wanted." },
    [BERKUT_STABILATORS] = { .name = "Stabilators", .note = "Swept Like an Arrow", .away = { 2.6f, 0, 3.4f }, .pair = true,
        .story = "They are small, because the canards do part of their work. They move whole and can also turn one against the other, to help the aircraft roll at high speed." },
    [BERKUT_FINS] = { .name = "Fins and Rudders", .note = "They Lean Out", .away = { 1.0f, 3.0f, 2.2f }, .pair = true,
        .story = "They also come from the Su-27, with the tips in white. Leaning them out sends the echo of a radar to another place, and it keeps them away from the whirls of the canards." },
    [BERKUT_INTAKES] = { .name = "Air Intakes", .note = "Hidden Below the Wing", .side = SIDE_BACK, .away = { 1.6f, -1.8f, -1.0f }, .pair = true,
        .story = "They have the shape of a quarter of a circle and no moving ramps. The tunnel behind them bends like an S, so a radar cannot see the fast blades of the engine through the hole." },
    [BERKUT_BOOMS] = { .name = "Tail Booms", .note = "One Is Longer Than the Other", .away = { 1.4f, -0.4f, 4.6f }, .pair = true,
        .story = "One has room for a radar that looks back, and the other for the parachute that brakes on the runway. It is one of the few aircraft in the world with a different tail on each side." },
    [BERKUT_BAY] = { .name = "Weapons Bay", .note = "Tried Here for the Su-57", .metal = true, .away = { 0, -3.4f, -0.6f },
        .story = "A missile under a wing shines on any radar. In 2006 and 2007 this aircraft opened and closed the doors of a bay in flight, to learn how to hide them inside the next fighter of Russia." },
    [BERKUT_GEAR] = { .name = "Landing Gear", .note = "Borrowed From the Su-27", .side = SIDE_LEVEL, .metal = true, .away = { 0, -4.4f, 0.8f },
        .story = "The navy wanted this fighter for its carriers for a while, and strong legs were part of the plan. They fold forward, so the wind helps to open them if the hydraulics fail." },
    [BERKUT_ENGINES] = { .name = "Engines", .note = "Two D-30F6, From the MiG-31", .metal = true, .away = { 0, 0, 6.4f },
        .story = "Nobody had money for new engines, so it uses the ones of the fastest fighter of Russia. Each one pushes with 15 tonnes. Their family began on an airliner, the Tu-134." },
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
    .story = "Berkut means golden eagle. Only one was built, with the number 01. Its wing shines near the speed of sound, but a normal one is better above it, and the Su-57 took its place. It showed itself again at an air show in 2019.",
    .pieces = berkutPieces, .pieceCount = BERKUT_COUNT, .rules = berkutRules, .ruleCount = COUNT_OF(berkutRules), .cuts = { -11.60f }, .cutCount = 1, .frameGap = 0.95f, .openFrom = -10.4f, .openTo = -7.6f, .lining = { 128, 150, 142, 255 }, .addMachines = AddBerkutMachines };

// --- B-2 Spirit ------------------------------------------------------------

enum { B2_BODY, B2_COCKPIT, B2_SEATS, B2_RADAR, B2_COVERS, B2_ENGINES, B2_RUDDERS, B2_ELEVONS, B2_WINGS, B2_TAIL, B2_LAUNCHERS, B2_GEAR, B2_COUNT };

static const PieceDef b2Pieces[B2_COUNT] = {
    [B2_BODY] = { .name = "Center Body", .note = "No Tail and No Straight Corners",
        .story = "A radar sees best what reflects like a mirror. Here every edge runs in one of a few directions and every surface bends, so the waves go somewhere else. On a screen, the whole bomber looks as small as a bird." },
    [B2_COCKPIT] = { .name = "Cockpit Section", .note = "Four Large Windows", .side = SIDE_BACK, .away = { 0, 1.2f, -5.2f },
        .story = "The windows look small only because the aircraft is so large. Thin metal in the glass stops the radar, which would otherwise find the many corners of the cockpit." },
    [B2_SEATS] = { .name = "Crew Seats", .note = "For Pilot and Mission Commander", .away = { 0, 5.4f, -3.6f },
        .story = "Two people fly missions that last more than a day. In 2001 one crew spent 44 hours in the air. Behind the seats there is room to lie down, a toilet and a small oven." },
    [B2_RADAR] = { .name = "Hidden Radar", .note = "AN/APQ-181, One on Each Side", .away = { 2.2f, 0.4f, -4.8f }, .pair = true,
        .story = "Its two flat antennas hide behind the front edge. They look at the ground in short bursts that are hard to notice, and draw a map to avoid the mountains and find the target." },
    [B2_COVERS] = { .name = "Engine Covers", .note = "Air Enters Above the Wing", .away = { 3.0f, 3.2f, 0 }, .pair = true,
        .story = "The mouth has teeth, and its channel bends like an S, so nobody can see the engines from the front. The gas leaves over a wide plate and cools down before a sensor below could notice its heat." },
    [B2_ENGINES] = { .name = "Engines", .note = "Four General Electric F118", .metal = true, .away = { 5.4f, 2.4f, 5.8f }, .pair = true,
        .story = "They come from the same family as the one of the F-16, but without an afterburner, because its flame would give the bomber away. A B-2 never flies faster than sound, and it does not need to." },
    [B2_RUDDERS] = { .name = "Split Rudders", .note = "They Open Like a Mouth", .away = { 6.4f, 0, 4.0f }, .pair = true,
        .story = "Without a fin, something has to turn the nose. Each of these splits into two plates that brake on one side, and the aircraft turns toward them. When both open, they slow it down for landing." },
    [B2_ELEVONS] = { .name = "Elevons", .note = "Along the Teeth of the Rear Edge", .away = { 4.2f, 0, 4.8f }, .pair = true,
        .story = "They climb, dive and roll the aircraft at the same time. A flying wing is hard to hold, and in 1949 a crew could barely do it with the YB-49. Computers finally solved the problem." },
    [B2_WINGS] = { .name = "Wings", .note = "Span of 52.4 Meters", .away = { 4.2f, 0, 0 }, .pair = true,
        .story = "Jack Northrop dreamed of an aircraft that was only a wing, and saw his own cancelled. In 1980, old and ill, he received permission to see a secret model of the B-2. Its span is the one of his last wing." },
    [B2_TAIL] = { .name = "Beaver Tail", .note = "A Tail That Calms the Flight", .side = SIDE_BACK, .away = { 0, 0, 5.4f },
        .story = "The point in the middle also moves. When the bomber flies low and the air is rough, it answers each gust by itself, and the crew does not get tired so soon." },
    [B2_LAUNCHERS] = { .name = "Rotary Launchers", .note = "Eight Weapons on Each One", .metal = true, .away = { 0, -3.4f, 0 },
        .story = "They turn like the drum of a revolver and bring the next weapon to the door. Everything travels inside, since anything below the wing would shine on a radar. The doors open for a few seconds only." },
    [B2_GEAR] = { .name = "Landing Gear", .note = "From an Airliner", .side = SIDE_LEVEL, .metal = true, .away = { 0, -5.6f, 0 },
        .story = "To save time and money, its legs come from the design of the Boeing 757 and 767. The doors have teeth on their edges too, so that their gaps do not reflect a radar." },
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
    .story = "Only 21 left the factory, and with all the research each one cost about two billion dollars. They sleep in hangars with cooled air to protect their skin. Nearly all of them carry the name of a state, and this one got the name of the whole country.",
    .pieces = b2Pieces, .pieceCount = B2_COUNT, .rules = b2Rules, .ruleCount = COUNT_OF(b2Rules), .cuts = { -5.0f, 5.6f }, .cutCount = 2, .frameGap = 1.2f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 122, 130, 96, 255 }, .addMachines = AddB2Machines };

// --- Dassault Falcon 900 ---------------------------------------------------

enum { FALCON_CABIN, FALCON_RADOME, FALCON_RADAR, FALCON_COCKPIT, FALCON_AILERONS, FALCON_FLAPS, FALCON_WINGS, FALCON_NACELLES, FALCON_ENGINES, FALCON_DUCT, FALCON_CENTER, FALCON_FIN, FALCON_TAILPLANE, FALCON_REAR, FALCON_GEAR, FALCON_SEATS, FALCON_COUNT };

static const PieceDef falconPieces[FALCON_COUNT] = {
    [FALCON_CABIN] = { .name = "Fuselage", .note = "Twelve Windows on Each Side",
        .story = "Dassault took the Falcon 50, made the cabin longer and wider and kept the three engines. Up to 19 people fit inside, but most owners prefer a dozen armchairs and a sofa." },
    [FALCON_RADOME] = { .name = "Radome", .note = "The Radar Looks Through It", .side = SIDE_BACK, .away = { 0, 0, -4.4f },
        .story = "Metal would stop the waves of the radar, so the tip of the nose is a shell of fiber. The small bent tubes behind it measure the speed." },
    [FALCON_RADAR] = { .name = "Weather Radar", .note = "It Draws the Rain Ahead", .away = { 0, 0, -2.4f },
        .story = "Drops of water send back an echo, and the screen shows them in green, yellow and red. A small aircraft feels a storm more than an airliner, so its pilots look at this picture often." },
    [FALCON_COCKPIT] = { .name = "Cockpit Section", .note = "Two Pilots", .side = SIDE_BACK, .away = { 0, 0, -2.0f },
        .story = "Dassault also makes the Mirage and the Rafale, and its test pilots fly both families. That is why a Falcon answers to the hand more like a fighter than like an airliner." },
    [FALCON_AILERONS] = { .name = "Ailerons", .note = "Hydraulics Move Them", .away = { 3.4f, 0, 2.4f }, .pair = true,
        .story = "In most business jets of its time the pilot moved them with the arms, through cables. Here hydraulics do it, as in a fighter, and a spring gives back to the hand the feeling of the air." },
    [FALCON_FLAPS] = { .name = "Flaps", .note = "With Slats in Front of the Wing", .away = { 2.6f, 0, 3.4f }, .pair = true,
        .story = "The slats open in front and the flaps behind, and the Falcon can land as slowly as a propeller aircraft. Many small airports near a city are open to it and closed to an airliner." },
    [FALCON_WINGS] = { .name = "Wings", .note = "Swept Like the One of a Fighter", .away = { 3.0f, 0, 0 }, .pair = true,
        .story = "The angle changes after the first third. The inner part is deep and carries the wheels and much of the fuel, and the outer one is thin and fast. The Spanish roundel is on the left above and on the right below." },
    [FALCON_NACELLES] = { .name = "Nacelles", .note = "They Open Like a Book", .side = SIDE_BACK, .away = { 2.2f, 0.4f, -0.6f }, .pair = true,
        .story = "With the engines behind the cabin, the noise stays behind too. It also leaves the wing clean and the stairs short, so the aircraft needs no help at an airport to let its passengers out." },
    [FALCON_ENGINES] = { .name = "Side Engines", .note = "Garrett TFE731, With a Gear", .metal = true, .away = { 3.4f, 1.0f, 1.8f }, .pair = true,
        .story = "A turbine likes to turn fast and a fan likes to turn slowly. A set of gears between them lets each one have what it wants. The Airbus A320 waited until 2016 to use the same idea." },
    [FALCON_DUCT] = { .name = "S-Duct", .note = "Air for the Third Engine", .side = SIDE_BACK, .away = { 0, 2.6f, -0.4f },
        .story = "The air enters above the cabin and goes down in the shape of an S to the engine in the tail. A fin with an engine in the middle would be heavier. The Boeing 727 and the TriStar did the same." },
    [FALCON_CENTER] = { .name = "Center Engine", .note = "The Same as the Other Two", .metal = true, .away = { 0, -1.2f, 4.6f },
        .story = "With two engines, an aircraft had to stay near an airport in case one failed. With three, a Falcon could cross the ocean in a straight line, and it can take off with two from a shorter runway." },
    [FALCON_FIN] = { .name = "Fin and Rudder", .note = "With the Cross of Saint Andrew", .away = { 0, 2.8f, 1.8f },
        .story = "The black cross on the rudder marks the military aircraft of Spain. The five Falcon 900 of the 45th Wing carry the king, the prime minister and the government, from the base of Torrejon." },
    [FALCON_TAILPLANE] = { .name = "Tailplane", .note = "It Points Down", .away = { 0, 3.4f, 3.8f },
        .story = "It crosses the fin in the middle, away from the hot air of the engines. The tips hang lower than the root, a habit of the house that the Falcons have kept for decades." },
    [FALCON_REAR] = { .name = "Rear Fuselage", .note = "It Holds Three Engines", .away = { 0, 0, 3.0f },
        .story = "Three engines, a fin and a tailplane hang from this short piece. A small turbine inside it gives light and cold air on the ground, so the aircraft can wait for its passengers anywhere." },
    [FALCON_GEAR] = { .name = "Landing Gear", .note = "Two Wheels on Each Leg", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.4f, 0 },
        .story = "The main legs fold toward the middle, into the bulge below the wing. On the first trip to the United States, in 1985, the prototype flew from Paris to Little Rock without a stop." },
    [FALCON_SEATS] = { .name = "Cabin Seats", .note = "Armchairs That Face Each Other", .side = SIDE_LEVEL, .away = { 0, 5.2f, 0 },
        .story = "The cabin has a zone to work, one to eat and one to sleep. Nobody chooses a seat by its number. The air is renewed every few minutes and everything can be changed, also the color of the carpet." },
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
    .story = "The maker of the Mirage also builds aircraft for presidents and companies, and over 500 of this one have left its factory. This is one of the five that carry the government of Spain.",
    .pieces = falconPieces, .pieceCount = FALCON_COUNT, .rules = falconRules, .ruleCount = COUNT_OF(falconRules), .cuts = { -8.95f, -6.62f, 4.65f }, .cutCount = 3, .frameGap = 0.75f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddFalconMachines };

// --- Concorde --------------------------------------------------------------

enum { CONCORDE_CABIN, CONCORDE_NOSE, CONCORDE_RADAR, CONCORDE_COCKPIT, CONCORDE_ELEVONS, CONCORDE_WINGS, CONCORDE_BOXES, CONCORDE_ENGINES, CONCORDE_FIN, CONCORDE_TAIL, CONCORDE_TANKS, CONCORDE_GEAR, CONCORDE_SEATS, CONCORDE_COUNT };

static const PieceDef concordePieces[CONCORDE_COUNT] = {
    [CONCORDE_CABIN] = { .name = "Fuselage", .note = "It Grows in Flight",
        .story = "At twice the speed of sound the air heats the skin to more than 90 degrees, and the aircraft becomes some 20 centimeters longer. A gap opened next to the engineer, and on their last flights some of them left a cap in it." },
    [CONCORDE_NOSE] = { .name = "Droop Nose", .note = "12.5 Degrees Down to Land", .side = SIDE_BACK, .away = { 0, 0, -8.0f },
        .story = "A delta wing lands with the nose so high that it hides the runway. The solution was to bend the nose. A glass visor rises in front of the windows for the fast part of the trip and takes the heat." },
    [CONCORDE_RADAR] = { .name = "Weather Radar", .note = "To See the Storms Below", .away = { 0, 0, -4.8f },
        .story = "Concorde flew up to 18 km high, above nearly all the clouds, and the sky looked dark blue at noon. The radar was more useful on the way up and on the way down." },
    [CONCORDE_COCKPIT] = { .name = "Cockpit Section", .note = "Two Pilots and an Engineer", .side = SIDE_BACK, .away = { 0, 0, -3.0f },
        .story = "The engineer sat sideways, in front of a wall of dials, and moved the fuel and the doors of the intakes. There were more people who had been in space than people with a license to fly Concorde." },
    [CONCORDE_ELEVONS] = { .name = "Elevons", .note = "Six Along the Rear Edge", .away = { 5.4f, 0, 5.0f }, .pair = true,
        .story = "They replace the elevator, the ailerons and the flaps. The orders of the pilots traveled by wire in 1969, almost 20 years before any other airliner did it." },
    [CONCORDE_WINGS] = { .name = "Ogival Wings", .note = "A Curve Between Slow and Fast", .away = { 5.4f, 0, 0 }, .pair = true,
        .story = "It took over 5,000 hours in the wind tunnels to find this curve. At low speed the front edge makes a whirl above the wing that sucks it up, and so it lands without flaps." },
    [CONCORDE_BOXES] = { .name = "Engine Boxes", .note = "From Mach 2 to Mach 0.5", .side = SIDE_BACK, .away = { 5.0f, -3.6f, -1.0f }, .pair = true,
        .story = "In less than five meters, the ramps inside slow the air down from twice to half the speed of sound. The air pushes the walls forward as it stops, and this gives most of the thrust in cruise." },
    [CONCORDE_ENGINES] = { .name = "Olympus Engines", .note = "Four, of 169 kN Each", .metal = true, .away = { 5.0f, -3.6f, 10.0f }, .pair = true,
        .story = "Their grandfather moved the Vulcan bomber. They are the only engines of an airliner with an afterburner that worked every day, for the takeoff and to pass the speed of sound. Standing in line they burned two tonnes of fuel." },
    [CONCORDE_FIN] = { .name = "Fin and Rudder", .note = "Two Rudders, One Above the Other", .away = { 0, 4.6f, 3.4f },
        .story = "A pair of systems moves each half, so one can fail. At the end of the 1980s some of the panels got lost in flight, and the aircraft landed without any problem. Passengers noticed little more than a shake." },
    [CONCORDE_TAIL] = { .name = "Rear Fuselage", .note = "With a Small Wheel Below", .away = { 0, 0, 5.4f },
        .story = "The nose rises so much on takeoff that the tail could touch the ground. A wheel protects it. This is also the place of the tank that balances the aircraft in the fast part of the flight." },
    [CONCORDE_TANKS] = { .name = "Balance Tanks", .note = "33 Tonnes of Moving Fuel", .away = { 0, 4.8f, 0 },
        .story = "Above the speed of sound the lift moves back and the nose wants to fall. Another aircraft would correct it with the tail and lose speed. Concorde pumped its fuel to the back, and before landing it pumped it forward again." },
    [CONCORDE_GEAR] = { .name = "Landing Gear", .note = "Tall Legs and Carbon Brakes", .side = SIDE_LEVEL, .metal = true, .away = { 0, -6.0f, 0 },
        .story = "It takes off at 400 km/h, so its tires suffer more than any others. In the year 2000 a strip of metal on the runway cut one of them in Paris, a piece hit a tank, and 113 people died. It flew again, but only until 2003." },
    [CONCORDE_SEATS] = { .name = "Cabin Seats", .note = "One Hundred, Two and Two", .side = SIDE_LEVEL, .away = { 0, 8.6f, 0 },
        .story = "The cabin was as narrow as the one of a bus and the windows as small as a passport. In exchange, the passengers arrived in New York earlier than they had left Paris, by the clock on the wall." },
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
    .story = "Its name means agreement, although both countries argued for years about the last letter. Only 20 were built. In 1996 one went from New York to London in 2 hours, 52 minutes and 59 seconds, and no airliner has done it again.",
    .pieces = concordePieces, .pieceCount = CONCORDE_COUNT, .rules = concordeRules, .ruleCount = COUNT_OF(concordeRules), .cuts = { -22.05f, 13.9f }, .cutCount = 2, .frameGap = 1.8f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 158, 164, 92, 255 }, .addMachines = AddConcordeMachines };

// --- Tupolev Tu-144 --------------------------------------------------------

enum { TU144_CABIN, TU144_NOSE, TU144_RADAR, TU144_COCKPIT, TU144_CANARDS, TU144_ELEVONS, TU144_WINGS, TU144_BOXES, TU144_ENGINES, TU144_FIN, TU144_TAIL, TU144_PARACHUTE, TU144_GEAR, TU144_SEATS, TU144_COUNT };

static const PieceDef tu144Pieces[TU144_COUNT] = {
    [TU144_CABIN] = { .name = "Fuselage", .note = "Longer and Wider Than Concorde",
        .story = "Most of it is aluminum, which gets soft with heat, and so Mach 2.2 was the limit. The air that had cooled the cabin then ran between the walls to cool the skin, and it made a lot of noise." },
    [TU144_NOSE] = { .name = "Droop Nose", .note = "12 Degrees Down to Land", .side = SIDE_BACK, .away = { 0, 0, -8.0f },
        .story = "It bends for the same reason as the one of Concorde. In cruise it hides the windshield, and the pilots see the sky only through small windows on the sides." },
    [TU144_RADAR] = { .name = "Radar", .note = "For Weather and Maps", .away = { 0, 0, -4.8f },
        .story = "Its only route went from Moscow to Alma-Ata, some 3,100 km over forests, steppe and desert. Few people live there, so the boom bothered almost nobody." },
    [TU144_COCKPIT] = { .name = "Cockpit Section", .note = "Two Pilots and an Engineer", .side = SIDE_BACK, .away = { 0, 0, -3.0f },
        .story = "The first prototype had ejection seats for its crew, something very rare in an airliner. They took off on the last day of 1968 and won the race against Concorde by two months." },
    [TU144_CANARDS] = { .name = "Mustache Canards", .note = "They Open Only to Land", .away = { 3.4f, 2.6f, -1.0f }, .pair = true,
        .story = "When the elevons go down to lift more, the nose falls. These small wings with slots hold it up, and the aircraft can land more slowly. After that they fold back into the roof, like a mustache under a scarf." },
    [TU144_ELEVONS] = { .name = "Elevons", .note = "Eight, Made of Titanium", .away = { 5.8f, 0, 5.0f }, .pair = true,
        .story = "They do the work of the elevator and of the ailerons. Two motors in a long cover move each one, and the aircraft can fly home if one of them stops." },
    [TU144_WINGS] = { .name = "Double Delta Wings", .note = "Two Angles, 76 and 57 Degrees", .away = { 5.8f, 0, 0 }, .pair = true,
        .story = "Close to the body the wing is sharp for the fast flight, and farther out it opens for the slow one. The prototype had a curve like the one of Concorde. This shape came later, and it works better." },
    [TU144_BOXES] = { .name = "Engine Boxes", .note = "Moving Ramps Slow Down the Air", .side = SIDE_BACK, .away = { 3.2f, -4.2f, -1.0f }, .pair = true,
        .story = "On the prototype the four engines were together in the middle, and the heat punished the tail. The next ones moved them apart. The main wheels fold into the narrow space between two of them." },
    [TU144_ENGINES] = { .name = "Kolesov Engines", .note = "Four RD-36-51, 200 kN Each", .metal = true, .away = { 3.2f, -4.2f, 10.0f }, .pair = true,
        .story = "The first ones needed the afterburner all the time to stay at Mach 2 and drank too much. These do without it. A cone in the middle of the nozzle moves and changes the size of the hole." },
    [TU144_FIN] = { .name = "Fin and Rudder", .note = "Two Rudders, One Above the Other", .away = { 0, 5.0f, 3.4f },
        .story = "CCCP is how SSSR looks in Russian letters, the initials of the Soviet Union. This one, number 77115, was the last to be finished, and it lives at the airfield of Zhukovsky." },
    [TU144_TAIL] = { .name = "Rear Fuselage", .note = "With Tanks for the Balance", .away = { 0, 0, 5.8f },
        .story = "Past the speed of sound the lift moves back, and pumps send fuel to the tail to follow it. NASA rented a Tu-144 in the 1990s as a laboratory, 20 years after its last passengers." },
    [TU144_PARACHUTE] = { .name = "Parachute", .note = "To Stop on the Runway", .away = { 0, -2.4f, 9.4f },
        .story = "The engines cannot push backward. After it touched the ground at over 300 km/h, the crew opened a parachute behind the tail. Hardly any other airliner has needed one." },
    [TU144_GEAR] = { .name = "Landing Gear", .note = "Eight Wheels on Each Main Leg", .side = SIDE_LEVEL, .metal = true, .away = { 0, -7.0f, 0 },
        .story = "Many runways in the Soviet Union had thin concrete, so the weight is shared among many small tires. In 1973 one aircraft broke up at the Paris air show, and the project never recovered from it." },
    [TU144_SEATS] = { .name = "Cabin Seats", .note = "Rows of Five", .side = SIDE_LEVEL, .away = { 0, 9.0f, 0 },
        .story = "Only 55 flights carried passengers, between November 1977 and June 1978. The noise was so loud that people two seats apart wrote notes to each other." },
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
    .story = "The press called it Concordski, but inside it is another aircraft. It flew first, it passed the speed of sound first and it retired first: after 102 trips, because it was expensive, loud and broke down too often.",
    .pieces = tu144Pieces, .pieceCount = TU144_COUNT, .rules = tu144Rules, .ruleCount = COUNT_OF(tu144Rules), .cuts = { -23.20f, 12.6f }, .cutCount = 2, .frameGap = 1.8f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 128, 150, 142, 255 }, .addMachines = AddTu144Machines };
