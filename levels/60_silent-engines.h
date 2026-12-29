{
    .key = "silent-engines", .name = "Silent Engines", .kind = KIND_LANDING, .difficulty = 4,
    .briefing = "Out of Fuel at 1300 m With a Full Airliner. You Have One Try.",
    .map = MAP_VALLEY, .timeOfDay = TIME_SUNSET, .engineFailure = true,
    .startX = 600.0f, .startHeight = 1250.0f, .startZ = 13500.0f,
    .allowed = ALLOW(AIRCRAFT_FALCON) | ALLOW(AIRCRAFT_A320) | ALLOW(AIRCRAFT_BELUGA) | ALLOW(AIRCRAFT_JUMBO), .recommended = AIRCRAFT_JUMBO,
    .medals = { 125.0f, 160.0f, 230.0f },
    .tasks = { LAND(0.0f, 0.0f) },
},
