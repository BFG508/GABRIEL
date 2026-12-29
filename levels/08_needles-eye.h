{
    .key = "needles-eye", .name = "Needle's Eye", .kind = KIND_RINGS, .difficulty = 3,
    .briefing = "Every Ring Is Smaller Than the Last One.",
    .map = MAP_VALLEY, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startHeight = 120.0f, .startZ = 2200.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_CESSNA,
    .medals = { 83.0f, 109.0f, 165.0f },
    .tasks = {
        RING(0.0f, 120.0f, 1500.0f, 50.0f, 0.0f), RING(40.0f, 130.0f, 750.0f, 40.0f, 0.0f),
        RING(-30.0f, 145.0f, 0.0f, 32.0f, 0.0f), RING(30.0f, 155.0f, -750.0f, 25.0f, 0.0f),
        RING(0.0f, 165.0f, -1500.0f, 19.0f, 0.0f), RING(0.0f, 170.0f, -2300.0f, 14.0f, 0.0f),
    },
},
