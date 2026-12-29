{
    .key = "flight-training", .name = "Flight Training", .kind = KIND_RINGS, .difficulty = 1,
    .briefing = "Take Off and Fly Through Five Rings in a Straight Line.",
    .map = MAP_VALLEY, .timeOfDay = TIME_NOON,
    .startX = 0.0f, .startZ = 1000.0f,
    .allowed = ALLOW_ALL, .recommended = AIRCRAFT_CESSNA,
    .medals = { 130.0f, 175.0f, 260.0f },
    .tasks = {
        RING(0.0f, 60.0f, -1200.0f, 55.0f, 0.0f), RING(0.0f, 95.0f, -1900.0f, 55.0f, 0.0f),
        RING(0.0f, 125.0f, -2600.0f, 55.0f, 0.0f), RING(0.0f, 140.0f, -3300.0f, 55.0f, 0.0f),
        RING(0.0f, 120.0f, -4000.0f, 55.0f, 0.0f),
    },
},
