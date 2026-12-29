{
    .key = "heavy-arrival", .name = "Heavy Arrival", .kind = KIND_LANDING, .difficulty = 2,
    .briefing = "A Long Runway for a Very Large Aircraft. Slow Down Early and Keep the Wings Level.",
    .map = MAP_CANYON, .timeOfDay = TIME_NOON,
    .startX = 3600.0f, .startHeight = 480.0f, .startZ = 8800.0f,
    .allowed = ALLOW_LARGE | ALLOW(AIRCRAFT_FALCON), .recommended = AIRCRAFT_JUMBO,
    .medals = { 86.0f, 116.0f, 160.0f },
    .tasks = { LAND(3600.0f, 0.0f) },
},
