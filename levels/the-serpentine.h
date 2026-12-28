{
    .key = "the-serpentine", .name = "The Serpentine", .kind = KIND_RINGS, .difficulty = 2,
    .briefing = "Swing Left and Right Without Losing Your Rhythm.",
    .map = MAP_VALLEY, .timeOfDay = TIME_SUNSET,
    .startX = 0.0f, .startHeight = 150.0f, .startZ = 1500.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_EXTRA,
    .medals = { 80.0f, 110.0f, 160.0f },
    .tasks = {
        RING(0.0f, 150.0f, 800.0f, 50.0f, 0.0f), RING(220.0f, 150.0f, 100.0f, 50.0f, -30.0f),
        RING(-220.0f, 150.0f, -650.0f, 50.0f, 35.0f), RING(220.0f, 150.0f, -1400.0f, 50.0f, -35.0f),
        RING(-220.0f, 150.0f, -2150.0f, 50.0f, 35.0f), RING(220.0f, 150.0f, -2900.0f, 50.0f, -30.0f),
        RING(0.0f, 150.0f, -3700.0f, 50.0f, 0.0f),
    },
},
