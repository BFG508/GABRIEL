{
    .key = "atlantic-crossing", .name = "Atlantic Crossing", .kind = KIND_ALTITUDE, .difficulty = 3,
    .briefing = "Take Off, Climb Out Over the Sea and Leave the Sound Behind You.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startZ = 880.0f,
    .allowed = ALLOW(AIRCRAFT_CONCORDE) | ALLOW(AIRCRAFT_TU144), .recommended = AIRCRAFT_CONCORDE,
    .medals = { 155.0f, 200.0f, 290.0f },
    .tasks = { RING(0.0f, 160.0f, -2600.0f, 90.0f, 0.0f), CLIMB(0.0f, 5000.0f, -9000.0f), SPEED(0.0f, -14000.0f, 400.0f) },
},
