{
    .key = "the-edge-of-space", .name = "The Edge of Space", .kind = KIND_ALTITUDE, .difficulty = 3,
    .briefing = "Climb Until the Sky Turns Black Above You. Speed First, and Then Height.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startHeight = 12000.0f, .startZ = 13000.0f,
    .allowed = ALLOW(AIRCRAFT_SR71), .recommended = AIRCRAFT_SR71,
    .medals = { 128.0f, 165.0f, 240.0f },
    .tasks = { CLIMB(0.0f, 16500.0f, 3000.0f), CLIMB(0.0f, 20000.0f, -4000.0f), CLIMB(0.0f, 23000.0f, -13000.0f) },
},
