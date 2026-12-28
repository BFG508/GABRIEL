{
    .key = "dead-stick", .name = "Dead Stick", .kind = KIND_LANDING, .difficulty = 4,
    .briefing = "The Engine Has Failed. Trade Height for Speed and Reach the Runway.",
    .map = MAP_VALLEY, .timeOfDay = TIME_SUNSET, .engineFailure = true,
    .startX = 900.0f, .startHeight = 750.0f, .startZ = 5200.0f,
    .allowed = ALLOW_LIGHT, .recommended = AIRCRAFT_CESSNA,
    .medals = { 145.0f, 165.0f, 200.0f },
    .tasks = { LAND(0.0f, 0.0f) },
},
