// The pieces of the Fokker Dr.I, the Mi-26 and the Hindenburg, and their stories.
#include <math.h>
#include <stddef.h>

#include "kit_rules.h"

// --- Fokker Dr.I -----------------------------------------------------------

enum { FOKKER_FUSELAGE, FOKKER_PROPELLER, FOKKER_COWLING, FOKKER_ENGINE, FOKKER_TOP, FOKKER_AILERONS, FOKKER_GUNS, FOKKER_MIDDLE, FOKKER_LOWER, FOKKER_RUDDER, FOKKER_TAILPLANE, FOKKER_GEAR, FOKKER_TANK, FOKKER_SEAT, FOKKER_COUNT };

static const PieceDef fokkerPieces[FOKKER_COUNT] = {
    [FOKKER_FUSELAGE] = { .name = "Fuselage", .note = "Cloth Over Steel Tubes",
        .story = "Fokker welded thin tubes together when its rivals still used wood and wires. It was light, cheap and quick to repair. Manfred von Richthofen painted his aircraft red so that both friends and enemies would know him." },
    [FOKKER_PROPELLER] = { .name = "Propeller", .note = "Layers of Wood", .away = { 0, 0, -1.7f }, .turns = 3.0f,
        .story = "It is glued from many layers of walnut and ash and carved by hand. It turns together with the whole engine, about 1,200 times per minute." },
    [FOKKER_COWLING] = { .name = "Cowling", .note = "It Also Catches the Oil", .side = SIDE_BACK, .away = { 0, 0.5f, -1.2f },
        .story = "The two holes let the air reach the cylinders. Without this ring, the oil that the engine throws would cover the face of the pilot. A part of it always got there anyway." },
    [FOKKER_ENGINE] = { .name = "Rotary Engine", .note = "Oberursel Ur.II, 110 hp", .metal = true, .away = { 0, 0, -0.75f },
        .story = "The shaft is bolted to the aircraft and the nine cylinders spin around it, so they cool themselves. That mass turns like a top and helps the aircraft to turn right very quickly, and very slowly to the left." },
    [FOKKER_TOP] = { .name = "Upper Wing", .note = "7.19 Meters", .away = { 0, 1.7f, -0.2f },
        .story = "At the end of 1917 some of them broke in flight and two pilots of the same unit died in two days. The glue had suffered from the damp. Fokker had to change them all, and the aircraft lost three months." },
    [FOKKER_AILERONS] = { .name = "Ailerons", .note = "Only on the Upper Wing", .away = { 0.9f, 1.9f, 0.7f }, .pair = true,
        .story = "They are wider at the tips, where a part of them goes in front of the hinge. The wind pushes on it and helps the pilot, who had no other help than the arms." },
    [FOKKER_GUNS] = { .name = "Machine Guns", .note = "Two LMG 08/15", .metal = true, .away = { 0, 1.0f, -0.3f },
        .story = "They fire between the blades of the propeller. A cam on the engine stops them each time that a blade passes in front. Fokker had introduced this system in 1915, and for months nobody could answer it." },
    [FOKKER_MIDDLE] = { .name = "Middle Wings", .note = "They Hide the View Below", .away = { 1.5f, 0.3f, 0 }, .pair = true,
        .story = "The idea of the three wings came from the British Sopwith Triplane, which surprised everybody in 1917. Three short wings lift as much as two long ones, and an aircraft with short wings turns better." },
    [FOKKER_LOWER] = { .name = "Lower Wings", .note = "One Hollow Beam Inside Each", .away = { 1.5f, -0.3f, 0 }, .pair = true,
        .story = "The beam is a wooden box so strong that the wings need no wires. The first prototype did not even have the struts, but the wings shook in the air and made the pilots nervous." },
    [FOKKER_RUDDER] = { .name = "Rudder", .note = "There Is No Fin", .away = { 0, 0.5f, 1.4f },
        .story = "The whole surface turns, so the nose points where the pilot wants in an instant. The price is an aircraft that never flies straight alone. It needed the hands and the feet all the time." },
    [FOKKER_TAILPLANE] = { .name = "Tailplane", .note = "It Pushes the Nose Up", .away = { 0, 0.1f, 1.0f }, .pair = false,
        .story = "The aircraft always wanted to climb, and the pilot had to push the stick forward even in level flight. It was tiring, but it took it to 1,000 meters in less than three minutes." },
    [FOKKER_GEAR] = { .name = "Undercarriage", .note = "With a Fourth Small Wing", .side = SIDE_LEVEL, .away = { 0, -1.1f, -0.1f },
        .story = "The board around the axle has the shape of a wing and lifts almost the weight of the wheels. Bands of rubber work as springs. The hoops below the lower wings protect the tips when it leans on the grass." },
    [FOKKER_TANK] = { .name = "Fuel Tank", .note = "72 Liters, for 90 Minutes", .metal = true, .away = { 0, 1.5f, 0.5f },
        .story = "It stands between the guns and the knees of the pilot. One part holds the gasoline and the other holds castor oil, which the engine burns too. Its smell and its effects on the stomach were famous." },
    [FOKKER_SEAT] = { .name = "Seat", .note = "A Bucket Without a Parachute", .away = { 0, 1.4f, 1.0f },
        .story = "German pilots only received parachutes in the last months of the war. Richthofen won 80 fights, 19 of them in a triplane, and died in one on 21 April 1918, from a single bullet. He was 25 years old." },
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
    .story = "Only 320 were built, and no original one is left. It was slower than its enemies, but it climbed like an elevator and turned inside anything. The names of its pilots, above all the Red Baron, made it the most famous fighter of that war.",
    .pieces = fokkerPieces, .pieceCount = FOKKER_COUNT, .rules = fokkerRules, .ruleCount = COUNT_OF(fokkerRules), .cuts = { 0 }, .cutCount = 0, .frameGap = 0.52f, .openFrom = -0.9f, .openTo = 1.1f, .lining = { 122, 128, 122, 255 }, .addMachines = AddFokkerMachines };

// --- Mil Mi-26 -------------------------------------------------------------

enum { MI26_CABIN, MI26_ROTOR, MI26_COCKPIT, MI26_FAN, MI26_COVERS, MI26_ENGINES, MI26_TAIL_ROTOR, MI26_FIN, MI26_STABILIZER, MI26_BOOM, MI26_GEAR, MI26_SEATS, MI26_TRUCK, MI26_GEARBOX, MI26_COUNT };

static const PieceDef mi26Pieces[MI26_COUNT] = {
    [MI26_CABIN] = { .name = "Cargo Cabin", .note = "12 Meters Long and 3 Meters Tall",
        .story = "It is about as large as the one of a Hercules, a transport aircraft with four engines. It takes 80 soldiers, 60 stretchers or a truck, up to 20 tonnes. One flew with 124 people who escaped from a war." },
    [MI26_ROTOR] = { .name = "Main Rotor", .note = "Eight Blades, 32 Meters", .away = { 0, 6.5f, 0 }, .turns = 1.0f,
        .story = "Before it, nobody had made a rotor with eight blades work. The hub is titanium. Its circle covers more ground than three tennis courts, and it turns only 132 times per minute, because the tips must stay below the speed of sound." },
    [MI26_COCKPIT] = { .name = "Cockpit Section", .note = "Windows Down to the Knees", .side = SIDE_BACK, .away = { 0, 0, -4.8f },
        .story = "Below the hull there are mirrors and cameras, and a station at the back from where a third pilot can fly while looking at the load. That way 20 tonnes come down on a small mark." },
    [MI26_FAN] = { .name = "Cooling Fan", .note = "It Cools the Oil", .metal = true, .away = { 0, 3.4f, -4.2f },
        .story = "The gearbox moves so much power that its friction alone would heat several houses. This fan sends air through the radiators of the oil and also through the filters of the engines." },
    [MI26_COVERS] = { .name = "Engine Covers", .note = "Their Doors Are Also Stairs", .away = { 0, 2.6f, 1.6f },
        .story = "The doors fold down and hold several mechanics, so nobody needs a crane in the taiga. Along the roof there is even a corridor inside, and they can reach the tail walking through it." },
    [MI26_ENGINES] = { .name = "Engines", .note = "Two D-136, 8,500 kW Each", .metal = true, .away = { 3.4f, 3.4f, -2.2f }, .pair = true,
        .story = "They are the most powerful engines on any helicopter, and they come from the core of an aircraft engine of Ukraine. If one stops, the other one gives more, and the Mi-26 can go on with its load." },
    [MI26_TAIL_ROTOR] = { .name = "Tail Rotor", .note = "Five Blades, 7.6 Meters", .away = { 4.0f, 0, 0 }, .turns = 2.0f,
        .story = "It is as large as the main rotor of some small helicopters. Without it, the body would spin in the opposite direction to the blades. It uses a tenth of all the power only to push to one side." },
    [MI26_FIN] = { .name = "Fin", .note = "One Side Is Rounder", .away = { 0, 2.2f, 4.2f },
        .story = "It has the shape of a wing that stands up, and it pulls to one side when the helicopter flies fast. The tail rotor can then rest and leaves more power for the main one." },
    [MI26_STABILIZER] = { .name = "Stabilizer", .note = "It Levels the Body", .away = { 2.2f, 0.4f, 2.8f }, .pair = true,
        .story = "In cruise it pushes the tail down a little, and the cabin stays level even when the nose wants to drop. The mechanics set its angle on the ground, and it does not move in flight." },
    [MI26_BOOM] = { .name = "Tail Boom", .note = "With a Shaft on Its Back", .away = { 0, 0, 3.4f },
        .story = "A shaft of more than 15 meters takes the power to the tail. It is made of short pieces with flexible joints, because in flight the boom bends and a single bar would break." },
    [MI26_GEAR] = { .name = "Landing Gear", .note = "It Can Change Its Height", .side = SIDE_LEVEL, .metal = true, .away = { 0, -3.4f, 0 },
        .story = "The pilots can lower the tail to load a truck, or raise the body to leave a box below. The legs also weigh the helicopter, and a dial shows whether it is too heavy to take off." },
    [MI26_SEATS] = { .name = "Crew Seats", .note = "For Five People", .away = { 0, 4.4f, -3.0f },
        .story = "Two pilots, a navigator, a flight engineer and a loadmaster share the front. For the long trips of Siberia there is another cabin behind them, with four seats, a stove and a toilet." },
    [MI26_TRUCK] = { .name = "Truck", .note = "One of Its Usual Loads", .away = { 0, 0, 14.5f },
        .story = "It drives in through the doors at the back. A Mi-26 has carried excavators to a dam after an earthquake, other helicopters that could not fly, and a mammoth inside a block of frozen earth of 23 tonnes." },
    [MI26_GEARBOX] = { .name = "Main Gearbox", .note = "3.6 Tonnes of Gears", .away = { 0, 4.4f, 1.8f },
        .story = "The engines turn 8,300 times per minute and the rotor 132. Nobody dared to make a gearbox for so much power, so the Mil factory did it by itself, and shared the force among many small wheels." },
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
    .story = "No helicopter in series is larger or lifts more. In 1982 one took off with a total weight of 56 tonnes and climbed to 2,000 meters. In 1986 several of them flew over the reactor of Chernobyl, with lead plates below the seats of the crew.",
    .pieces = mi26Pieces, .pieceCount = MI26_COUNT, .rules = mi26Rules, .ruleCount = COUNT_OF(mi26Rules), .cuts = { -9.7f, 6.4f }, .cutCount = 2, .frameGap = 1.35f, .openFrom = -99.0f, .openTo = -98.0f, .lining = { 122, 146, 122, 255 }, .addMachines = AddMi26Machines };

// --- LZ 129 Hindenburg -----------------------------------------------------

enum { AIRSHIP_SKIN, AIRSHIP_BOW, AIRSHIP_CELLS, AIRSHIP_GONDOLA, AIRSHIP_CARS, AIRSHIP_PROPELLERS, AIRSHIP_DIESELS, AIRSHIP_RUDDERS, AIRSHIP_FINS, AIRSHIP_PLANES, AIRSHIP_STERN, AIRSHIP_DECKS, AIRSHIP_KEEL, AIRSHIP_COUNT };

static const PieceDef airshipPieces[AIRSHIP_COUNT] = {
    [AIRSHIP_SKIN] = { .name = "Skin and Rings", .note = "Cotton With Aluminum Powder",
        .story = "At 245 meters, nothing that flies has ever been longer. The cloth is painted four times, and the aluminum in the paint sends the heat of the sun away. Inside, rings of light metal with steel wires hold the shape." },
    [AIRSHIP_BOW] = { .name = "Bow", .note = "The Cone That Joins the Mast", .side = SIDE_BACK, .away = { 0, 0, -45.0f },
        .story = "To land, the crew dropped ropes from here and about 200 people on the ground pulled. Then the cone locked into a mast and the ship turned around it with the wind, like a flag." },
    [AIRSHIP_CELLS] = { .name = "Gas Cells", .note = "Sixteen, 200,000 Cubic Meters", .away = { 0, 62.0f, 0 },
        .story = "They were designed for helium, which does not burn. Only the United States had enough of it, and a law did not let it leave the country. They were filled with hydrogen, which lifts a little more and burns with a spark." },
    [AIRSHIP_GONDOLA] = { .name = "Control Car", .note = "The Bridge of the Ship", .away = { 0, -22.0f, -12.0f },
        .story = "One person steered with a wheel and another one held the height with a second wheel, looking at the horizon. A change of a few degrees was enough to spill the glasses in the dining room, so they did it with great care." },
    [AIRSHIP_CARS] = { .name = "Engine Cars", .note = "With a Mechanic in Each One", .away = { 22.0f, -10.0f, 0 }, .pair = true,
        .story = "A mechanic stood beside each engine for the whole trip, in shifts of two or three hours, with a deafening noise. To get there, that person climbed down a ladder in the open air above the ocean." },
    [AIRSHIP_PROPELLERS] = { .name = "Propellers", .note = "Four Blades of Wood", .away = { 22.0f, -10.0f, 12.0f }, .pair = true,
        .story = "They push from behind and measure six meters. To brake, the crew stopped the engine and started it again in the opposite direction, since the blades could not change their angle." },
    [AIRSHIP_DIESELS] = { .name = "Diesel Engines", .note = "DB 602, 16 Cylinders, 1,200 hp", .metal = true, .away = { 22.0f, -10.0f, -11.0f }, .pair = true,
        .story = "Diesel oil is hard to set on fire, and that was a relief below so much hydrogen. The same family of engines moved fast boats. With the four of them the ship reached 135 km/h." },
    [AIRSHIP_RUDDERS] = { .name = "Rudders and Elevators", .note = "As Large as Apartments", .away = { 0, 0, 44.0f },
        .story = "Cables of more than 100 meters join them to the wheels of the bridge, with electric motors that help. If the cables broke, the crew could move them by hand from a post inside the lower fin." },
#if defined(GABRIEL_HISTORICAL)
    [AIRSHIP_FINS] = { .name = "Vertical Fins", .note = "With the Flag of 1936", .away = { 0, 0, 27.0f },
        .story = "Germany made its aircraft wear this flag from 1935, and the Nazi regime used the ship for its propaganda. The swastika is here because the real one had it. It is the emblem of a dictatorship that murdered millions of people.",
        .plainNote = "Without Their Flag of 1936",
        .plainStory = "Germany made its aircraft wear the flag of the Nazi regime from 1935, and used the ship for its propaganda. The settings leave the swastika out now, and they can bring it back. It is the emblem of a dictatorship that murdered millions of people." },
#else
    [AIRSHIP_FINS] = { .name = "Vertical Fins", .note = "Without Their Flag of 1936", .away = { 0, 0, 27.0f },
        .story = "Germany made its aircraft wear the flag of the Nazi regime from 1935, and used the ship for its propaganda. This edition of the game leaves the swastika out. It is the emblem of a dictatorship that murdered millions of people." },
#endif
    [AIRSHIP_PLANES] = { .name = "Horizontal Fins", .note = "Hollow and Thick", .away = { 26.0f, 0, 12.0f }, .pair = true,
        .story = "They are so thick that people could walk inside. With the nose a little up, the whole body lifts like a wing, and that made up for the weight of the rain on the cloth." },
    [AIRSHIP_STERN] = { .name = "Stern", .note = "Where the Fire Began", .side = SIDE_BACK, .away = { 0, 0, 30.0f },
        .story = "On 6 May 1937, at Lakehurst, a flame appeared near the upper fin, probably from hydrogen that escaped and a static spark. It burned in 34 seconds. 36 people died, and 62 of the 97 on board survived." },
    [AIRSHIP_DECKS] = { .name = "Passenger Decks", .note = "A Hotel for 50 People", .away = { 0, -48.0f, 0 },
        .story = "There were cabins with beds, a dining room, a room to write and a piano of aluminum. The smoking room had a double door and a higher pressure, so that no gas could enter, and the only lighter on board." },
    [AIRSHIP_KEEL] = { .name = "Keel", .note = "Fuel, Water and a Corridor", .away = { 0, -28.0f, 14.0f },
        .story = "A narrow walkway runs from one end to the other between the tanks. The ship got lighter as it burned its fuel, so it collected the rain from the roof to stay heavy, and in other cases it let gas go." },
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
    .story = "It crossed the Atlantic in two days and a half, when a ship needed five. In its first year it made 17 round trips and nobody got hurt. Its accident was filmed, and those images ended the age of the passenger airships.",
    .pieces = airshipPieces, .pieceCount = AIRSHIP_COUNT, .rules = airshipRules, .ruleCount = COUNT_OF(airshipRules), .cuts = { -100.0f, 64.0f }, .cutCount = 2, .frameGap = 15.0f, .openFrom = -999.0f, .openTo = -998.0f, .lining = { 150, 156, 162, 255 }, .addMachines = AddAirshipMachines };
