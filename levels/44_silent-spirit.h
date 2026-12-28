{
    .key = "silent-spirit", .name = "Silent Spirit", .kind = KIND_RESTRICTED, .difficulty = 3,
    .briefing = "A Bomber That Nobody Sees, If You Stay Between the Radars.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NIGHT,
    .startX = 0.0f, .startHeight = 500.0f, .startZ = 14600.0f,
    .allowed = ALLOW(AIRCRAFT_B2) | ALLOW(AIRCRAFT_F16) | ALLOW(AIRCRAFT_TYPHOON) | ALLOW(AIRCRAFT_TOMCAT), .recommended = AIRCRAFT_B2,
    .medals = { 135.0f, 170.0f, 250.0f },
    .radars = {
        { -1500.0f, 9800.0f, 1300.0f }, { 2600.0f, 7600.0f, 1300.0f }, { -600.0f, 4300.0f, 1300.0f },
        { 3300.0f, 2600.0f, 1300.0f }, { -1000.0f, -900.0f, 1200.0f }, { 3300.0f, -3700.0f, 1200.0f },
    },
    .tasks = {
        GATE(0.0f, 480.0f, 11500.0f), GATE(700.0f, 480.0f, 8300.0f), GATE(1500.0f, 480.0f, 5100.0f), GATE(1300.0f, 480.0f, 1800.0f),
        GATE(700.0f, 480.0f, -1600.0f), GATE(1600.0f, 480.0f, -5000.0f), GATE(2700.0f, 480.0f, -8800.0f),
    },
},
