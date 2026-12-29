{
    .key = "coffee-at-mach-2", .name = "Coffee at Mach 2", .kind = KIND_SPEED, .difficulty = 3,
    .briefing = "The Passengers Are at 16000 m. Take Them to Twice the Speed of Sound.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_SUNSET,
    .startX = 0.0f, .startHeight = 15500.0f, .startZ = 14000.0f, .startSpeed = 490.0f,
    .allowed = ALLOW(AIRCRAFT_CONCORDE) | ALLOW(AIRCRAFT_TU144), .recommended = AIRCRAFT_CONCORDE,
    .medals = { 135.0f, 175.0f, 250.0f },
    .tasks = { SPEED(0.0f, 9000.0f, 520.0f), SPEED(0.0f, 0.0f, 555.0f), SPEED(0.0f, -12000.0f, 590.0f) },
},
