{
    .key = "silent-valley", .name = "Silent Valley", .kind = KIND_RESTRICTED, .difficulty = 3,
    .briefing = "Cross the Valley Between the Radar Zones Without Being Seen.",
    .map = MAP_VALLEY, .timeOfDay = TIME_NIGHT,
    .startX = 300.0f, .startHeight = 200.0f, .startZ = 7600.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_SPITFIRE,
    .medals = { 110.0f, 150.0f, 210.0f },
    .radars = {
        { -350.0f, 5600.0f, 900.0f }, { 1500.0f, 3500.0f, 900.0f }, { -650.0f, 1700.0f, 900.0f },
        { 1300.0f, -500.0f, 950.0f }, { -600.0f, -2700.0f, 900.0f },
    },
    .tasks = {
        GATE(900.0f, 200.0f, 5400.0f), GATE(250.0f, 200.0f, 3500.0f), GATE(650.0f, 200.0f, 1700.0f),
        GATE(0.0f, 200.0f, -500.0f), GATE(650.0f, 200.0f, -2700.0f), GATE(0.0f, 200.0f, -5000.0f),
    },
},
