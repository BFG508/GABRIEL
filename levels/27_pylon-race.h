{
    .key = "pylon-race", .name = "Pylon Race", .kind = KIND_SPEED, .difficulty = 3,
    .briefing = "Two Laps Around Six Pylons, Low Over the Sea. Never Above 120 m.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NOON,
    .startX = 900.0f, .startHeight = 60.0f, .startZ = 9700.0f,
    .allowed = ALLOW_LIGHT | ALLOW(AIRCRAFT_F16) | ALLOW(AIRCRAFT_TYPHOON), .recommended = AIRCRAFT_EXTRA,
    .ceiling = 120.0f,
    .medals = { 180.0f, 235.0f, 340.0f },
    .tasks = {
        GATE(900.0f, 60.0f, 7700.0f), GATE(0.0f, 60.0f, 6900.0f), GATE(-900.0f, 60.0f, 7700.0f), GATE(-900.0f, 60.0f, 9000.0f), GATE(0.0f, 60.0f, 9800.0f),
        GATE(900.0f, 60.0f, 9000.0f), GATE(900.0f, 60.0f, 7700.0f), GATE(0.0f, 60.0f, 6900.0f), GATE(-900.0f, 60.0f, 7700.0f), GATE(-900.0f, 60.0f, 9000.0f),
        GATE(0.0f, 60.0f, 9800.0f), GATE(900.0f, 60.0f, 9000.0f),
    },
},
