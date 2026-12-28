{
    .key = "halo-drop", .name = "Halo Drop", .kind = KIND_RINGS, .difficulty = 2,
    .briefing = "Start High Above the Peaks and Dive Through the Rings.",
    .map = MAP_ALPS, .timeOfDay = TIME_NOON, .followPath = true,
    .startX = 0.0f, .startHeight = 1500.0f, .startZ = 5000.0f,
    .allowed = FIT_SMALL | ALLOW(AIRCRAFT_A320), .recommended = AIRCRAFT_EXTRA,
    .medals = { 70.0f, 95.0f, 175.0f },
    .tasks = {
        RING_TILTED(0.0f, 1250.0f, 3900.0f, 70.0f, 0.0f, -20.0f), RING_TILTED(0.0f, 950.0f, 2700.0f, 70.0f, 0.0f, -20.0f),
        RING_TILTED(0.0f, 650.0f, 1500.0f, 70.0f, 0.0f, -20.0f), RING_TILTED(0.0f, 360.0f, 300.0f, 65.0f, 0.0f, -18.0f),
        RING(0.0f, 170.0f, -1000.0f, 60.0f, 0.0f),
    },
},
