{
    .key = "double-loop", .name = "Double Loop", .kind = KIND_RINGS, .difficulty = 4,
    .briefing = "One Loop Is Good. Two in a Row, Through the Same Kind of Rings, Is a Show.",
    .map = MAP_VALLEY, .timeOfDay = TIME_NOON, .aerobatic = true,
    .startX = 0.0f, .startHeight = 280.0f, .startZ = 1900.0f,
    .allowed = ALLOW(AIRCRAFT_EXTRA), .recommended = AIRCRAFT_EXTRA,
    .medals = { 56.0f, 72.0f, 105.0f },
    .tasks = {
        RING(0.0f, 325.0f, 1200.0f, 50.0f, 0.0f), RING_TILTED(0.0f, 452.0f, 1015.0f, 60.0f, 0.0f, 90.0f), RING(0.0f, 544.0f, 1090.0f, 65.0f, 0.0f),
        RING(0.0f, 329.0f, 600.0f, 60.0f, 0.0f), RING_TILTED(0.0f, 451.0f, 415.0f, 60.0f, 0.0f, 90.0f), RING(0.0f, 543.0f, 490.0f, 65.0f, 0.0f),
        RING(0.0f, 324.0f, 0.0f, 60.0f, 0.0f), RING(0.0f, 311.0f, -900.0f, 50.0f, 0.0f),
    },
},
