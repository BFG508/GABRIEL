{
    .key = "the-corkscrew", .name = "The Corkscrew", .kind = KIND_RINGS, .difficulty = 4,
    .briefing = "Three Turns Around the Tower, and Each One Higher Than the Last.",
    .map = MAP_VALLEY, .timeOfDay = TIME_MORNING,
    .startX = 320.0f, .startHeight = 260.0f, .startZ = 1200.0f,
    .allowed = ALLOW_LIGHT | ALLOW_SMALL_HELICOPTERS, .recommended = AIRCRAFT_EXTRA,
    .medals = { 110.0f, 145.0f, 210.0f },
    .tasks = {
        RING(320.0f, 286.0f, 600.0f, 38.0f, 0.0f), RING(0.0f, 330.0f, 280.0f, 38.0f, 90.0f), RING(-320.0f, 393.0f, 600.0f, 38.0f, 0.0f),
        RING(0.0f, 451.0f, 920.0f, 38.0f, 90.0f), RING(320.0f, 506.0f, 600.0f, 38.0f, 0.0f), RING(0.0f, 550.0f, 280.0f, 38.0f, 90.0f),
        RING(-320.0f, 613.0f, 600.0f, 38.0f, 0.0f), RING(0.0f, 671.0f, 920.0f, 38.0f, 90.0f), RING(320.0f, 726.0f, 600.0f, 38.0f, 0.0f),
        RING(0.0f, 770.0f, 280.0f, 38.0f, 90.0f), RING(-320.0f, 833.0f, 600.0f, 38.0f, 0.0f), RING(0.0f, 891.0f, 920.0f, 38.0f, 90.0f),
    },
},
