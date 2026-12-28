// The pieces of the Fokker Dr.I, the Mi-26 and the Hindenburg, and their stories.
#include <math.h>
#include <stddef.h>

#include "kit_rules.h"

// --- Fokker Dr.I -----------------------------------------------------------

enum { FOKKER_FUSELAGE, FOKKER_PROPELLER, FOKKER_COWLING, FOKKER_ENGINE, FOKKER_TOP, FOKKER_AILERONS, FOKKER_GUNS, FOKKER_MIDDLE, FOKKER_LOWER, FOKKER_RUDDER, FOKKER_TAILPLANE, FOKKER_GEAR, FOKKER_TANK, FOKKER_SEAT, FOKKER_COUNT };

static const PieceDef fokkerPieces[FOKKER_COUNT] = {
    [FOKKER_FUSELAGE] = { .name = "Fuselage", .note = "Cloth Over Steel Tubes",
        .story = "Fokker Welded Thin Tubes Together When Its Rivals Still Used Wood and Wires. It Was Light, Cheap and Quick to Repair. Manfred Von Richthofen Painted His Aircraft Red So That Both Friends and Enemies Would Know Him." },
    [FOKKER_PROPELLER] = { .name = "Propeller", .note = "Layers of Wood", .away = { 0, 0, -1.7f }, .turns = 3.0f,
        .story = "It Is Glued From Many Layers of Walnut and Ash and Carved by Hand. It Turns Together With the Whole Engine, About 1,200 Times Per Minute." },
    [FOKKER_COWLING] = { .name = "Cowling", .note = "It Also Catches the Oil", .side = SIDE_BACK, .away = { 0, 0.5f, -1.2f },
        .story = "The Two Holes Let the Air Reach the Cylinders. Without This Ring, the Oil That the Engine Throws Would Cover the Face of the Pilot. A Part of It Always Got There Anyway." },
    [FOKKER_ENGINE] = { .name = "Rotary Engine", .note = "Oberursel Ur.II, 110 hp", .metal = true, .away = { 0, 0, -0.75f },
        .story = "The Shaft Is Bolted to the Aircraft and the Nine Cylinders Spin Around It, So They Cool Themselves. That Mass Turns Like a Top and Helps the Aircraft to Turn Right Very Quickly, and Very Slowly to the Left." },
    [FOKKER_TOP] = { .name = "Upper Wing", .note = "7.19 Meters", .away = { 0, 1.7f, -0.2f },
        .story = "At the End of 1917 Some of Them Broke in Flight and Two Pilots of the Same Unit Died in Two Days. The Glue Had Suffered From the Damp. Fokker Had to Change Them All, and the Aircraft Lost Three Months." },
    [FOKKER_AILERONS] = { .name = "Ailerons", .note = "Only on the Upper Wing", .away = { 0.9f, 1.9f, 0.7f }, .pair = true,
        .story = "They Are Wider at the Tips, Where a Part of Them Goes in Front of the Hinge. The Wind Pushes on It and Helps the Pilot, Who Had No Other Help Than the Arms." },
    [FOKKER_GUNS] = { .name = "Machine Guns", .note = "Two LMG 08/15", .metal = true, .away = { 0, 1.0f, -0.3f },
        .story = "They Fire Between the Blades of the Propeller. A Cam on the Engine Stops Them Each Time That a Blade Passes in Front. Fokker Had Introduced This System in 1915, and for Months Nobody Could Answer It." },
    [FOKKER_MIDDLE] = { .name = "Middle Wings", .note = "They Hide the View Below", .away = { 1.5f, 0.3f, 0 }, .pair = true,
        .story = "The Idea of the Three Wings Came From the British Sopwith Triplane, Which Surprised Everybody in 1917. Three Short Wings Lift as Much as Two Long Ones, and an Aircraft With Short Wings Turns Better." },
    [FOKKER_LOWER] = { .name = "Lower Wings", .note = "One Hollow Beam Inside Each", .away = { 1.5f, -0.3f, 0 }, .pair = true,
        .story = "The Beam Is a Wooden Box So Strong That the Wings Need No Wires. The First Prototype Did Not Even Have the Struts, but the Wings Shook in the Air and Made the Pilots Nervous." },
    [FOKKER_RUDDER] = { .name = "Rudder", .note = "There Is No Fin", .away = { 0, 0.5f, 1.4f },
        .story = "The Whole Surface Turns, So the Nose Points Where the Pilot Wants in an Instant. The Price Is an Aircraft That Never Flies Straight Alone. It Needed the Hands and the Feet All the Time." },
    [FOKKER_TAILPLANE] = { .name = "Tailplane", .note = "It Pushes the Nose Up", .away = { 0, 0.1f, 1.0f }, .pair = false,
        .story = "The Aircraft Always Wanted to Climb, and the Pilot Had to Push the Stick Forward Even in Level Flight. It Was Tiring, but It Took It to 1,000 Meters in Less Than Three Minutes." },
    [FOKKER_GEAR] = { .name = "Undercarriage", .note = "With a Fourth Small Wing", .side = SIDE_LEVEL, .away = { 0, -1.1f, -0.1f },
        .story = "The Board Around the Axle Has the Shape of a Wing and Lifts Almost the Weight of the Wheels. Bands of Rubber Work as Springs. The Hoops Below the Lower Wings Protect the Tips When It Leans on the Grass." },
    [FOKKER_TANK] = { .name = "Fuel Tank", .note = "72 Liters, for 90 Minutes", .metal = true, .away = { 0, 1.5f, 0.5f },
        .story = "It Stands Between the Guns and the Knees of the Pilot. One Part Holds the Gasoline and the Other Holds Castor Oil, Which the Engine Burns Too. Its Smell and Its Effects on the Stomach Were Famous." },
    [FOKKER_SEAT] = { .name = "Seat", .note = "A Bucket Without a Parachute", .away = { 0, 1.4f, 1.0f },
        .story = "German Pilots Only Received Parachutes in the Last Months of the War. Richthofen Won 80 Fights, 19 of Them in a Triplane, and Died in One on 21 April 1918, From a Single Bullet. He Was 25 Years Old." },
};

static const KitRule fokkerRules[] = {
    { FOKKER_PROPELLER, KIND(PROPELLER), ANY }, { FOKKER_AILERONS, KIND(AILERON), ANY }, { FOKKER_RUDDER, KIND(RUDDER), ANY }, { FOKKER_TAILPLANE, KIND(ELEVATOR), ANY }, { FOKKER_SEAT, KIND(SEAT), ANY }, { FOKKER_COWLING, HULL(1), ANY },
    { -1, KIND(OTHER), 0, 0.46f, -0.5f, -0.02f, -2.1f, -1.99f }, { FOKKER_COWLING, KIND(OTHER), 0, 0.55f, -0.55f, 0.55f, -2.1f, -1.40f },
    { FOKKER_GEAR, KIND(OTHER) | KIND(WING), 0, 1.1f, -2, -0.52f, -1.5f, -0.2f }, { FOKKER_GUNS, KIND(OTHER), 0.05f, 0.33f, 0.46f, 0.75f, -1.7f, 0.05f }, { FOKKER_TOP, KIND(WING) | KIND(OTHER), 0, 4, 0.88f, 1.2f, -1.4f, 0.1f }, { FOKKER_TOP, KIND(OTHER), 0.35f, 4, 0.55f, 1.3f, -1.4f, 0.1f },
    { FOKKER_MIDDLE, KIND(WING), 0.2f, 3.6f, 0.18f, 0.88f, -1.2f, 0.4f }, { FOKKER_LOWER, KIND(WING), 0.2f, 3, -0.6f, 0.18f, -1, 0.6f }, { FOKKER_LOWER, KIND(OTHER), 2.3f, 3, -0.7f, -0.2f, -1, 0.6f },
    { FOKKER_TAILPLANE, KIND(WING), 0, 1.4f, 0.1f, 0.4f, 2.1f, 4 }, { FOKKER_TAILPLANE, KIND(OTHER), 0.35f, 1.4f, -0.1f, 0.4f, 2.1f, 4 },
};

static void AddFokkerMachines(MeshBuilder *pieces, const ShapeLog *log) {
    Place(&pieces[FOKKER_ENGINE], 0, 0, -2.03f, 1.0f);
    AddRotaryEngine(&pieces[FOKKER_ENGINE]);
    MeshBuilder *tank = &pieces[FOKKER_TANK];
    tank->transform = MatrixIdentity();
    AddTank(tank, (Vector3){ 0, 0.10f, -0.42f }, (Vector3){ 0.52f, 0.46f, 0.62f }, (Color){ 176, 164, 132, 255 });
    SetPaint(tank, (Color){ 206, 172, 92, 255 }, 0.8f);
    AddTube(tank, (Vector3){ 0.12f, 0.30f, -0.30f }, (Vector3){ 0.12f, 0.42f, -0.30f }, 0.045f, 0.045f, 16, true);
    AddTube(tank, (Vector3){ -0.12f, 0.30f, -0.52f }, (Vector3){ -0.12f, 0.42f, -0.52f }, 0.035f, 0.035f, 16, true);
    AddSeats(&pieces[FOKKER_SEAT], log, (Color){ 116, 84, 54, 255 }, SEAT_METAL);
}

const KitDef fokkerKit = { .maker = "Fokker, Germany", .firstFlight = "1917",
    .story = "Only 320 Were Built, and No Original One Is Left. It Was Slower Than Its Enemies, but It Climbed Like an Elevator and Turned Inside Anything. The Names of Its Pilots, Above All the Red Baron, Made It the Most Famous Fighter of That War.",
    .pieces = fokkerPieces, .pieceCount = FOKKER_COUNT, .rules = fokkerRules, .ruleCount = COUNT_OF(fokkerRules), .cuts = { 0 }, .cutCount = 0, .frameGap = 0.52f, .openFrom = -0.9f, .openTo = 1.1f, .lining = { 122, 128, 122, 255 }, .addMachines = AddFokkerMachines };

// --- Mil Mi-26 -------------------------------------------------------------

enum { MI26_CABIN, MI26_ROTOR, MI26_COCKPIT, MI26_FAN, MI26_COVERS, MI26_ENGINES, MI26_TAIL_ROTOR, MI26_FIN, MI26_STABILIZER, MI26_BOOM, MI26_GEAR, MI26_SEATS, MI26_TRUCK, MI26_GEARBOX, MI26_COUNT };

static const PieceDef mi26Pieces[MI26_COUNT] = {
    [MI26_CABIN] = { .name = "Cargo Cabin", .note = "12 Meters Long and 3 Meters Tall",
        .story = "It Is About as Large as the One of a Hercules, a Transport Aircraft With Four Engines. It Takes 80 Soldiers, 60 Stretchers or a Truck, Up to 20 Tonnes. One Flew With 124 People Who Escaped From a War." },
    [MI26_ROTOR] = { .name = "Main Rotor", .note = "Eight Blades, 32 Meters", .away = { 0, 6.5f, 0 }, .turns = 1.0f,
        .story = "Before It, Nobody Had Made a Rotor With Eight Blades Work. The Hub Is Titanium. Its Circle Covers More Ground Than Three Tennis Courts, and It Turns Only 132 Times Per Minute, Because the Tips Must Stay Below the Speed of Sound." },
    [MI26_COCKPIT] = { .name = "Cockpit Section", .note = "Windows Down to the Knees", .side = SIDE_BACK, .away = { 0, 0, -4.8f },
        .story = "Below the Hull There Are Mirrors and Cameras, and a Station at the Back From Where a Third Pilot Can Fly While Looking at the Load. That Way 20 Tonnes Come Down on a Small Mark." },
    [MI26_FAN] = { .name = "Cooling Fan", .note = "It Cools the Oil", .metal = true, .away = { 0, 3.4f, -4.2f },
        .story = "The Gearbox Moves So Much Power That Its Friction Alone Would Heat Several Houses. This Fan Sends Air Through the Radiators of the Oil and Also Through the Filters of the Engines." },
    [MI26_COVERS] = { .name = "Engine Covers", .note = "Their Doors Are Also Stairs", .away = { 0, 2.6f, 1.6f },
        .story = "The Doors Fold Down and Hold Several Mechanics, So Nobody Needs a Crane in the Taiga. Along the Roof There Is Even a Corridor Inside, and They Can Reach the Tail Walking Through It." },
    [MI26_ENGINES] = { .name = "Engines", .note = "Two D-136, 8,500 kW Each", .metal = true, .away = { 3.4f, 3.4f, -2.2f }, .pair = true,
        .story = "They Are the Most Powerful Engines on Any Helicopter, and They Come From the Core of an Aircraft Engine of Ukraine. If One Stops, the Other One Gives More, and the Mi-26 Can Go on With Its Load." },
    [MI26_TAIL_ROTOR] = { .name = "Tail Rotor", .note = "Five Blades, 7.6 Meters", .away = { 4.0f, 0, 0 }, .turns = 2.0f,
        .story = "It Is as Large as the Main Rotor of Some Small Helicopters. Without It, the Body Would Spin in the Opposite Direction to the Blades. It Uses a Tenth of All the Power Only to Push to One Side." },
    [MI26_FIN] = { .name = "Fin", .note = "One Side Is Rounder", .away = { 0, 2.2f, 4.2f },
        .story = "It Has the Shape of a Wing That Stands Up, and It Pulls to One Side When the Helicopter Flies Fast. The Tail Rotor Can Then Rest and Leaves More Power for the Main One." },
    [MI26_STABILIZER] = { .name = "Stabilizer", .note = "It Levels the Body", .away = { 2.2f, 0.4f, 2.8f }, .pair = true,
        .story = "In Cruise It Pushes the Tail Down a Little, and the Cabin Stays Level Even When the Nose Wants to Drop. The Mechanics Set Its Angle on the Ground, and It Does Not Move in Flight." },
    [MI26_BOOM] = { .name = "Tail Boom", .note = "With a Shaft on Its Back", .away = { 0, 0, 3.4f },
        .story = "A Shaft of More Than 15 Meters Takes the Power to the Tail. It Is Made of Short Pieces With Flexible Joints, Because in Flight the Boom Bends and a Single Bar Would Break." },
    [MI26_GEAR] = { .name = "Landing Gear", .note = "It Can Change Its Height", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.4f, 0 },
        .story = "The Pilots Can Lower the Tail to Load a Truck, or Raise the Body to Leave a Box Below. The Legs Also Weigh the Helicopter, and a Dial Shows Whether It Is Too Heavy to Take Off." },
    [MI26_SEATS] = { .name = "Crew Seats", .note = "For Five People", .away = { 0, 4.4f, -3.0f },
        .story = "Two Pilots, a Navigator, a Flight Engineer and a Loadmaster Share the Front. For the Long Trips of Siberia There Is Another Cabin Behind Them, With Four Seats, a Stove and a Toilet." },
    [MI26_TRUCK] = { .name = "Truck", .note = "One of Its Usual Loads", .away = { 0, 0, 14.5f },
        .story = "It Drives in Through the Doors at the Back. A Mi-26 Has Carried Excavators to a Dam After an Earthquake, Other Helicopters That Could Not Fly, and a Mammoth Inside a Block of Frozen Earth of 23 Tonnes." },
    [MI26_GEARBOX] = { .name = "Main Gearbox", .note = "3.6 Tonnes of Gears", .away = { 0, 4.4f, 1.8f },
        .story = "The Engines Turn 8,300 Times Per Minute and the Rotor 132. Nobody Dared to Make a Gearbox for So Much Power, So the Mil Factory Did It by Itself, and Shared the Force Among Many Small Wheels." },
};

static const KitRule mi26Rules[] = {
    { MI26_ROTOR, KIND(ROTOR), ANY }, { MI26_TAIL_ROTOR, KIND(TAIL_ROTOR), ANY }, { MI26_SEATS, KIND(SEAT) | KIND(COCKPIT), ANY }, { MI26_FAN, KIND(OTHER), 0, 0.60f, 2.4f, 3.7f, -8.8f, -7.2f }, { MI26_COVERS, HULL(1), ANY }, { MI26_GEARBOX, KIND(OTHER), 0, 0.6f, 3.6f, 9, -0.6f, 0.6f },
    { MI26_COCKPIT, HULL(0) | KIND(OTHER), 0, 9, -9, 2.0f, -99, -9.7f }, { MI26_BOOM, HULL(0), 0, 9, -9, 9, 6.4f, 99 },
    { MI26_STABILIZER, KIND(WING) | KIND(OTHER), 0.55f, 9, 2.2f, 2.9f, 15.4f, 19 }, { MI26_FIN, KIND(WING) | KIND(OTHER), 0, 1, 1.9f, 9, 16.9f, 99 }, { MI26_FIN, KIND(WING), 0, 1, 1.0f, 9, 14, 99 },
    { MI26_GEAR, KIND(OTHER), 1.95f, 9, -9, 0.7f, 0, 4 }, { MI26_GEAR, KIND(OTHER), 0, 0.8f, -9, -2.30f, -8, -5 }, { MI26_COVERS, KIND(OTHER), 0, 9, 1.75f, 9, -9.3f, 7.4f }, { MI26_BOOM, KIND(OTHER), 0, 9, -9, 9, 6.0f, 99 },
};

static void AddMi26Machines(MeshBuilder *pieces, const ShapeLog *log) {
    (void)log;
    static const Turbine d136 = { .fanRadius = 0.36f, .coreRadius = 0.36f, .turbineRadius = 0.34f, .fan = 0.16f, .compressor = 1.10f, .burner = 0.42f, .turbine = 0.62f, .tail = 0.70f,
                                  .fanStages = 0, .compressorStages = 10, .turbineStages = 3, .fanBlades = 0, .casing = { 158, 160, 156, 255 } };
    for (int side = -1; side <= 1; side += 2) {
        Place(&pieces[MI26_ENGINES], 0.78f * (float)side, 2.62f, -7.2f, 1.25f);
        AddTurbine(&pieces[MI26_ENGINES], &d136);
        for (int row = 0; row < 2; row++) {
            pieces[MI26_SEATS].transform = MatrixIdentity();
            AddPilotSeat(&pieces[MI26_SEATS], (Vector3){ 0.68f * (float)side, 0.98f, -11.2f + 1.35f * (float)row }, (Color){ 84, 92, 104, 255 }, SEAT_METAL);
        }
    }
    MeshBuilder *fan = &pieces[MI26_FAN];
    SetPaint(fan, (Color){ 158, 164, 170, 255 }, 0.7f);
    for (int i = 0; i < 14; i++) {
        fan->transform = MatrixMultiply(MatrixMultiply(MatrixRotateX(35.0f * DEG2RAD), MatrixTranslate(0, 0.27f, 0)), MatrixMultiply(MatrixRotateZ((float)i / 14.0f * 2.0f * PI), MatrixTranslate(0, 3.12f, -8.42f)));
        AddBox(fan, (Vector3){ 0, 0, 0 }, (Vector3){ 0.025f, 0.26f, 0.13f });
    }
    fan->transform = MatrixIdentity();
    AddTube(fan, (Vector3){ 0, 3.12f, -8.60f }, (Vector3){ 0, 3.12f, -8.34f }, 0.09f, 0.15f, 20, true);
    AddPilotSeat(&pieces[MI26_SEATS], (Vector3){ 0, 0.98f, -8.7f }, (Color){ 84, 92, 104, 255 }, SEAT_METAL);
    Place(&pieces[MI26_GEARBOX], 0, 1.95f, 0.0f, 2.35f);
    AddGearbox(&pieces[MI26_GEARBOX], 0.42f, 0.62f, 0.95f, 0.34f);
    Place(&pieces[MI26_TRUCK], 0, -2.45f, -2.4f, 1.0f);
    AddTruck(&pieces[MI26_TRUCK], (Color){ 86, 98, 72, 255 }, (Color){ 112, 118, 92, 255 });
}

const KitDef mi26Kit = { .maker = "Mil, Soviet Union", .firstFlight = "1977",
    .story = "No Helicopter in Series Is Larger or Lifts More. In 1982 One Took Off With a Total Weight of 56 Tonnes and Climbed to 2,000 Meters. In 1986 Several of Them Flew Over the Reactor of Chernobyl, With Lead Plates Below the Seats of the Crew.",
    .pieces = mi26Pieces, .pieceCount = MI26_COUNT, .rules = mi26Rules, .ruleCount = COUNT_OF(mi26Rules), .cuts = { -9.7f, 6.4f }, .cutCount = 2, .frameGap = 1.35f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 122, 146, 122, 255 }, .addMachines = AddMi26Machines };

// --- LZ 129 Hindenburg -----------------------------------------------------

enum { AIRSHIP_SKIN, AIRSHIP_BOW, AIRSHIP_CELLS, AIRSHIP_GONDOLA, AIRSHIP_CARS, AIRSHIP_PROPELLERS, AIRSHIP_DIESELS, AIRSHIP_RUDDERS, AIRSHIP_FINS, AIRSHIP_PLANES, AIRSHIP_STERN, AIRSHIP_DECKS, AIRSHIP_KEEL, AIRSHIP_COUNT };

static const PieceDef airshipPieces[AIRSHIP_COUNT] = {
    [AIRSHIP_SKIN] = { .name = "Skin and Rings", .note = "Cotton With Aluminum Powder",
        .story = "At 245 Meters, Nothing That Flies Has Ever Been Longer. The Cloth Is Painted Four Times, and the Aluminum in the Paint Sends the Heat of the Sun Away. Inside, Rings of Light Metal With Steel Wires Hold the Shape." },
    [AIRSHIP_BOW] = { .name = "Bow", .note = "The Cone That Joins the Mast", .side = SIDE_BACK, .away = { 0, 0, -45.0f },
        .story = "To Land, the Crew Dropped Ropes From Here and About 200 People on the Ground Pulled. Then the Cone Locked Into a Mast and the Ship Turned Around It With the Wind, Like a Flag." },
    [AIRSHIP_CELLS] = { .name = "Gas Cells", .note = "Sixteen, 200,000 Cubic Meters", .away = { 0, 62.0f, 0 },
        .story = "They Were Designed for Helium, Which Does Not Burn. Only the United States Had Enough of It, and a Law Did Not Let It Leave the Country. They Were Filled With Hydrogen, Which Lifts a Little More and Burns With a Spark." },
    [AIRSHIP_GONDOLA] = { .name = "Control Car", .note = "The Bridge of the Ship", .away = { 0, -22.0f, -12.0f },
        .story = "One Person Steered With a Wheel and Another One Held the Height With a Second Wheel, Looking at the Horizon. A Change of a Few Degrees Was Enough to Spill the Glasses in the Dining Room, So They Did It With Great Care." },
    [AIRSHIP_CARS] = { .name = "Engine Cars", .note = "With a Mechanic in Each One", .away = { 22.0f, -10.0f, 0 }, .pair = true,
        .story = "A Mechanic Stood Beside Each Engine for the Whole Trip, in Shifts of Two or Three Hours, With a Deafening Noise. To Get There, That Person Climbed Down a Ladder in the Open Air Above the Ocean." },
    [AIRSHIP_PROPELLERS] = { .name = "Propellers", .note = "Four Blades of Wood", .away = { 22.0f, -10.0f, 12.0f }, .pair = true,
        .story = "They Push From Behind and Measure Six Meters. To Brake, the Crew Stopped the Engine and Started It Again in the Opposite Direction, Since the Blades Could Not Change Their Angle." },
    [AIRSHIP_DIESELS] = { .name = "Diesel Engines", .note = "DB 602, 16 Cylinders, 1,200 hp", .metal = true, .away = { 22.0f, -10.0f, -11.0f }, .pair = true,
        .story = "Diesel Oil Is Hard to Set on Fire, and That Was a Relief Below So Much Hydrogen. The Same Family of Engines Moved Fast Boats. With the Four of Them the Ship Reached 135 km/h." },
    [AIRSHIP_RUDDERS] = { .name = "Rudders and Elevators", .note = "As Large as Apartments", .away = { 0, 0, 44.0f },
        .story = "Cables of More Than 100 Meters Join Them to the Wheels of the Bridge, With Electric Motors That Help. If the Cables Broke, the Crew Could Move Them by Hand From a Post Inside the Lower Fin." },
#if defined(GABRIEL_HISTORICAL)
    [AIRSHIP_FINS] = { .name = "Vertical Fins", .note = "With the Flag of 1936", .away = { 0, 0, 27.0f },
        .story = "Germany Made Its Aircraft Wear This Flag From 1935, and the Nazi Regime Used the Ship for Its Propaganda. The Swastika Is Here Because the Real One Had It. It Is the Emblem of a Dictatorship That Murdered Millions of People." },
#else
    [AIRSHIP_FINS] = { .name = "Vertical Fins", .note = "Without Their Flag of 1936", .away = { 0, 0, 27.0f },
        .story = "Germany Made Its Aircraft Wear the Flag of the Nazi Regime From 1935, and Used the Ship for Its Propaganda. This Edition of the Game Leaves the Swastika Out. It Is the Emblem of a Dictatorship That Murdered Millions of People." },
#endif
    [AIRSHIP_PLANES] = { .name = "Horizontal Fins", .note = "Hollow and Thick", .away = { 26.0f, 0, 12.0f }, .pair = true,
        .story = "They Are So Thick That People Could Walk Inside. With the Nose a Little Up, the Whole Body Lifts Like a Wing, and That Made Up for the Weight of the Rain on the Cloth." },
    [AIRSHIP_STERN] = { .name = "Stern", .note = "Where the Fire Began", .side = SIDE_BACK, .away = { 0, 0, 30.0f },
        .story = "On 6 May 1937, at Lakehurst, a Flame Appeared Near the Upper Fin, Probably From Hydrogen That Escaped and a Static Spark. It Burned in 34 Seconds. 36 People Died, and 62 of the 97 on Board Survived." },
    [AIRSHIP_DECKS] = { .name = "Passenger Decks", .note = "A Hotel for 50 People", .away = { 0, -48.0f, 0 },
        .story = "There Were Cabins With Beds, a Dining Room, a Room to Write and a Piano of Aluminum. The Smoking Room Had a Double Door and a Higher Pressure, So That No Gas Could Enter, and the Only Lighter on Board." },
    [AIRSHIP_KEEL] = { .name = "Keel", .note = "Fuel, Water and a Corridor", .away = { 0, -28.0f, 14.0f },
        .story = "A Narrow Walkway Runs From One End to the Other Between the Tanks. The Ship Got Lighter as It Burned Its Fuel, So It Collected the Rain From the Roof to Stay Heavy, and in Other Cases It Let Gas Go." },
};

static const KitRule airshipRules[] = {
    { AIRSHIP_PROPELLERS, KIND(PROPELLER), ANY }, { AIRSHIP_RUDDERS, KIND(RUDDER) | KIND(ELEVATOR), ANY }, { AIRSHIP_CARS, HULL(2), ANY }, { AIRSHIP_GONDOLA, HULL(1), ANY },
    { AIRSHIP_BOW, HULL(0) | KIND(OTHER), 0, 30, -30, 30, -999, -100.0f }, { AIRSHIP_STERN, HULL(0), 0, 30, -30, 30, 64.0f, 999 },
    { AIRSHIP_FINS, KIND(WING), 0, 2.0f, -30, 30, 60, 130 }, { AIRSHIP_PLANES, KIND(WING), 2.0f, 40, -9, 9, 60, 130 }, { AIRSHIP_STERN, KIND(OTHER), 0, 30, -30, 30, 64.0f, 999 },
    { AIRSHIP_GONDOLA, KIND(OTHER), 0, 3, -30, -20.6f, -80, -64 }, { AIRSHIP_CARS, KIND(OTHER), 12.0f, 30, -18, -6.0f, -9, 44 },
};

static float GetShipRadius(const ShapeLog *log, float z) { return log->hullCount > 0 ? GetHullPoint(log->hulls[0].sections, log->hulls[0].count, z, 0.0f).x : 1.0f; }

static void AddDecks(MeshBuilder *b) {
    const Color floor = { 122, 116, 104, 255 }, wall = { 222, 216, 200, 255 }, cloth = { 176, 64, 52, 255 }, wood = { 128, 86, 52, 255 }, white = { 240, 238, 232, 255 };
    b->transform = MatrixIdentity();
    for (int deck = 0; deck < 2; deck++) {
        float y = deck == 0 ? -13.2f : -16.4f, half = deck == 0 ? 12.0f : 9.0f;
        SetPaint(b, floor, 0.2f);
        AddBox(b, (Vector3){ 0, y - 0.10f, -37.5f }, (Vector3){ half * 2.0f, 0.20f, 16.0f });
        SetPaint(b, wall, 0.2f);
        int rooms = deck == 0 ? 5 : 4;
        for (int i = 0; i <= rooms; i++) AddBox(b, (Vector3){ 0, y + 1.15f, -45.0f + 15.0f * (float)i / (float)rooms }, (Vector3){ deck == 0 ? 9.6f : 13.0f, 2.3f, 0.08f });
        for (int k = 0; k < 5; k++) if (k != 2 || deck == 1) AddBox(b, (Vector3){ (deck == 0 ? 2.4f : 3.25f) * (float)(k - 2), y + 1.15f, -37.5f }, (Vector3){ 0.08f, 2.3f, 15.0f });
        for (int i = 0; i < rooms; i++) {
            for (int k = 0; k < 4; k++) {       // Two beds in each cabin, one above the other.
                float x = (deck == 0 ? 2.4f : 3.25f) * ((float)k - 1.5f), z = -45.0f + 15.0f * ((float)i + 0.28f) / (float)rooms;
                for (int bed = 0; bed < 2; bed++) {
                    SetPaint(b, white, 0.1f);
                    AddBox(b, (Vector3){ x, y + 0.45f + 1.0f * (float)bed, z }, (Vector3){ 1.95f, 0.16f, 0.75f });
                    SetPaint(b, cloth, 0.1f);
                    AddBox(b, (Vector3){ x + 0.3f, y + 0.55f + 1.0f * (float)bed, z }, (Vector3){ 1.30f, 0.08f, 0.77f });
                }
            }
        }
        if (deck == 1) continue;
        for (int side = -1; side <= 1; side += 2) {
            for (int i = 0; i < 6; i++) {       // Tables with their chairs on both sides, next to the windows.
                Vector3 at = { 7.4f * (float)side, y, -43.8f + 2.5f * (float)i };
                SetPaint(b, side > 0 ? white : wood, 0.3f);
                AddTube(b, (Vector3){ at.x, y + 0.72f, at.z }, (Vector3){ at.x, y + 0.78f, at.z }, 0.62f, 0.62f, 20, true);
                AddTube(b, (Vector3){ at.x, y, at.z }, (Vector3){ at.x, y + 0.72f, at.z }, 0.05f, 0.05f, 8, false);
                SetPaint(b, cloth, 0.2f);
                for (int k = 0; k < 4; k++) {
                    float a = PI * (0.25f + 0.5f * (float)k);
                    AddBox(b, (Vector3){ at.x + cosf(a) * 1.05f, y + 0.44f, at.z + sinf(a) * 1.05f }, (Vector3){ 0.44f, 0.08f, 0.44f });
                    AddBox(b, (Vector3){ at.x + cosf(a) * 1.28f, y + 0.72f, at.z + sinf(a) * 1.05f }, (Vector3){ 0.06f, 0.50f, 0.44f });
                }
            }
            SetPaint(b, wall, 0.3f);        // The rail in front of the windows.
            for (int i = 0; i < 16; i++) AddTube(b, (Vector3){ 9.6f * (float)side, y, -45.0f + (float)i }, (Vector3){ 9.6f * (float)side, y + 0.95f, -45.0f + (float)i }, 0.03f, 0.03f, 6, false);
            AddTube(b, (Vector3){ 9.6f * (float)side, y + 0.95f, -45.0f }, (Vector3){ 9.6f * (float)side, y + 0.95f, -30.0f }, 0.05f, 0.05f, 8, true);
        }
    }
    // The piano, covered with yellow leather.
    SetPaint(b, (Color){ 214, 186, 112, 255 }, 0.4f);
    AddBox(b, (Vector3){ -6.2f, -12.35f, -30.6f }, (Vector3){ 1.45f, 0.30f, 1.20f });
    AddTube(b, (Vector3){ -6.2f, -12.50f, -31.2f }, (Vector3){ -6.2f, -12.20f, -31.2f }, 0.62f, 0.62f, 22, true);
    SetPaint(b, white, 0.6f);
    AddBox(b, (Vector3){ -6.2f, -12.30f, -29.92f }, (Vector3){ 1.25f, 0.05f, 0.18f });
    SetPaint(b, (Color){ 168, 172, 178, 255 }, 0.7f);
    for (int k = 0; k < 3; k++) AddTube(b, (Vector3){ -6.2f + (k == 0 ? 0.55f : k == 1 ? -0.55f : 0.0f), -13.2f, k < 2 ? -30.2f : -31.5f }, (Vector3){ -6.2f + (k == 0 ? 0.55f : k == 1 ? -0.55f : 0.0f), -12.5f, k < 2 ? -30.2f : -31.5f }, 0.05f, 0.05f, 8, false);
}

static void AddAirshipMachines(MeshBuilder *pieces, const ShapeLog *log) {
    enum { CELLS = 16 };
    const float from = -114.0f, to = 106.0f, room = (to - from) / (float)CELLS;
    for (int i = 0; i < CELLS; i++) {
        float z = from + room * (float)i;
        pieces[AIRSHIP_CELLS].transform = MatrixTranslate(0, 0, z + 0.5f);
        AddGasCell(&pieces[AIRSHIP_CELLS], room - 1.0f, GetShipRadius(log, z + 0.5f) * 0.88f, GetShipRadius(log, z + room - 0.5f) * 0.88f);
    }
    for (int i = 0; i < 4; i++) {
        float s = i % 2 == 0 ? 1.0f : -1.0f;
        Vector3 at = i < 2 ? (Vector3){ s * 19.4f, -13.6f, -4.0f } : (Vector3){ s * 16.6f, -13.9f, 37.0f };
        pieces[AIRSHIP_DIESELS].transform = MatrixMultiply(MatrixMultiply(MatrixScale(1.7f, 1.7f, 1.7f), MatrixRotateY(PI)), MatrixTranslate(at.x, at.y + 0.1f, at.z + 2.3f));
        AddVeeEngine(&pieces[AIRSHIP_DIESELS], 8);
    }
    AddDecks(&pieces[AIRSHIP_DECKS]);
    MeshBuilder *keel = &pieces[AIRSHIP_KEEL];
    keel->transform = MatrixIdentity();
    SetPaint(keel, (Color){ 150, 156, 162, 255 }, 0.5f);
    AddBox(keel, (Vector3){ 0, -16.6f, 18.0f }, (Vector3){ 1.2f, 0.12f, 88.0f });
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 23; i++) {
            float z = -25.0f + 3.9f * (float)i;
            bool water = i % 5 == 4;
            SetPaint(keel, water ? (Color){ 74, 128, 176, 255 } : (Color){ 186, 190, 192, 255 }, 0.5f);
            AddTube(keel, (Vector3){ 1.9f * (float)side, -15.6f, z }, (Vector3){ 1.9f * (float)side, -15.6f, z + 3.0f }, 0.85f, 0.85f, 18, true);
        }
        SetPaint(keel, (Color){ 120, 126, 132, 255 }, 0.5f);
        AddTube(keel, (Vector3){ 0.6f * (float)side, -15.5f, -26.0f }, (Vector3){ 0.6f * (float)side, -15.5f, 62.0f }, 0.05f, 0.05f, 6, true);
        for (int i = 0; i < 24; i++) {
            float z = -26.0f + 3.8f * (float)i;
            AddTube(keel, (Vector3){ 0.6f * (float)side, -16.6f, z }, (Vector3){ 3.1f * (float)side, -13.9f, z }, 0.09f, 0.09f, 6, false);
            AddTube(keel, (Vector3){ 3.1f * (float)side, -13.9f, z }, (Vector3){ 0, -13.2f, z }, 0.09f, 0.09f, 6, false);
        }
    }
}

const KitDef hindenburgKit = { .maker = "Luftschiffbau Zeppelin, Germany", .firstFlight = "1936",
    .story = "It Crossed the Atlantic in Two Days and a Half, When a Ship Needed Five. In Its First Year It Made 17 Round Trips and Nobody Got Hurt. Its Accident Was Filmed, and Those Images Ended the Age of the Passenger Airships.",
    .pieces = airshipPieces, .pieceCount = AIRSHIP_COUNT, .rules = airshipRules, .ruleCount = COUNT_OF(airshipRules), .cuts = { -100.0f, 64.0f }, .cutCount = 2, .frameGap = 15.0f, .openFrom = -999.0f, .openTo = -998.0f, .lining = { 150, 156, 162, 255 }, .addMachines = AddAirshipMachines };
