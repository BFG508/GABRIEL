{
    .key = "touch-and-go", .name = "Touch and Go", .kind = KIND_LANDING, .difficulty = 4,
    .briefing = "Three Islands and Three Runways. Touch Each One and Climb Away Without Stopping.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NOON,
    .startX = 0.0f, .startZ = -500.0f, .startYaw = 180.0f,
    .allowed = ALLOW_LIGHT, .recommended = AIRCRAFT_SPITFIRE,
    .medals = { 270.0f, 355.0f, 510.0f },
    .tasks = { TOUCH(3000.0f, 3900.0f), TOUCH(0.0f, 0.0f), TOUCH(-3500.0f, -3300.0f) },
},
