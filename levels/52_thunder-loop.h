{
    .key = "thunder-loop", .name = "Thunder Loop", .kind = KIND_RINGS, .difficulty = 4,
    .briefing = "A Loop More Than Two Kilometers High. Pull, Keep Pulling and Enjoy the View.",
    .map = MAP_VALLEY, .timeOfDay = TIME_SUNSET, .aerobatic = true,
    .startX = 0.0f, .startHeight = 2600.0f, .startZ = 5000.0f,
    .allowed = ALLOW(AIRCRAFT_TYPHOON), .recommended = AIRCRAFT_TYPHOON,
    .medals = { 51.0f, 66.0f, 95.0f },
    .tasks = {
        RING(0.0f, 2623.0f, 4000.0f, 110.0f, 0.0f), RING_TILTED(0.0f, 3532.0f, 2880.0f, 220.0f, 0.0f, 90.0f), RING(0.0f, 4216.0f, 3350.0f, 230.0f, 0.0f),
        RING(0.0f, 1936.0f, 900.0f, 200.0f, 0.0f), RING(0.0f, 1920.0f, -1600.0f, 130.0f, 0.0f),
    },
},
