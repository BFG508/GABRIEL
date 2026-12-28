{
    .key = "pinpoint-operation", .name = "Pinpoint Operation", .kind = KIND_LANDING, .difficulty = 2,
    .briefing = "Set the Helicopter Down on the Pad Beside the Tower.",
    .map = MAP_VALLEY, .timeOfDay = TIME_MORNING,
    .startX = 900.0f, .startHeight = 150.0f, .startZ = 1900.0f, .startYaw = 25.0f,
    .allowed = ALLOW_HELICOPTERS, .recommended = AIRCRAFT_H145,
    .medals = { 58.0f, 80.0f, 120.0f },
    .tasks = { LAND(110.0f, 300.0f) },
},
