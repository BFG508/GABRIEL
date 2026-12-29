{
    .key = "operation-inversion", .name = "Operation Inversion", .kind = KIND_RINGS, .difficulty = 4,
    .briefing = "Hold the Nose Up All the Way Over the Top. This Is a Full Loop.",
    .map = MAP_VALLEY, .timeOfDay = TIME_NOON, .aerobatic = true,
    .startX = 0.0f, .startHeight = 260.0f, .startZ = 1400.0f,
    .allowed = ALLOW(AIRCRAFT_EXTRA), .recommended = AIRCRAFT_EXTRA,
    .medals = { 40.0f, 53.0f, 85.0f },
    .tasks = {
        RING(0.0f, 260.0f, 700.0f, 50.0f, 0.0f), RING_TILTED(0.0f, 385.0f, 515.0f, 60.0f, 0.0f, 90.0f),
        RING(0.0f, 475.0f, 590.0f, 65.0f, 0.0f), RING(0.0f, 265.0f, 100.0f, 60.0f, 0.0f),
        RING(0.0f, 260.0f, -900.0f, 50.0f, 0.0f),
    },
},
