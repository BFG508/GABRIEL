{
    .key = "canyon-sprint", .name = "Canyon Sprint", .kind = KIND_SPEED, .difficulty = 4,
    .briefing = "Twelve Gates on the Floor of the Canyon, and a Jet That Wants to Leave It.",
    .map = MAP_CANYON, .timeOfDay = TIME_MORNING, .followPath = true,
    .startX = 0.0f, .startHeight = 140.0f, .startZ = 6100.0f,
    .allowed = ALLOW(AIRCRAFT_F16) | ALLOW(AIRCRAFT_TYPHOON) | ALLOW(AIRCRAFT_BERKUT), .recommended = AIRCRAFT_BERKUT,
    .medals = { 73.0f, 94.0f, 140.0f },
    .tasks = {
        GATE(0.0f, 110.0f, 5000.0f), GATE(0.0f, 125.0f, 4150.0f), GATE(0.0f, 140.0f, 3300.0f), GATE(0.0f, 110.0f, 2450.0f), GATE(0.0f, 125.0f, 1600.0f),
        GATE(0.0f, 140.0f, 750.0f), GATE(0.0f, 110.0f, -100.0f), GATE(0.0f, 125.0f, -950.0f), GATE(0.0f, 140.0f, -1800.0f), GATE(0.0f, 110.0f, -2650.0f),
        GATE(0.0f, 125.0f, -3500.0f), GATE(0.0f, 140.0f, -4350.0f),
    },
},
