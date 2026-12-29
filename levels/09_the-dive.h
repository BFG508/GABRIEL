{
    .key = "the-dive", .name = "The Dive", .kind = KIND_RINGS, .difficulty = 3,
    .briefing = "Drop Into the Canyon, Follow the Floor and Climb Back Out.",
    .map = MAP_CANYON, .timeOfDay = TIME_NOON, .followPath = true,
    .startX = 0.0f, .startHeight = 700.0f, .startZ = 4600.0f,
    .allowed = FIT_SMALL & ~ALLOW(AIRCRAFT_MI26), .recommended = AIRCRAFT_SPITFIRE,
    .medals = { 74.0f, 102.0f, 150.0f },
    .tasks = {
        RING_TILTED(0.0f, 560.0f, 3900.0f, 65.0f, 0.0f, -15.0f), RING_TILTED(0.0f, 340.0f, 3000.0f, 60.0f, 0.0f, -15.0f),
        RING(0.0f, 150.0f, 2100.0f, 55.0f, 0.0f), RING(0.0f, 90.0f, 1200.0f, 50.0f, 0.0f),
        RING(0.0f, 90.0f, 400.0f, 50.0f, 0.0f), RING(0.0f, 120.0f, -400.0f, 50.0f, 0.0f),
        RING_TILTED(0.0f, 420.0f, -2000.0f, 65.0f, 0.0f, 15.0f),
    },
},
