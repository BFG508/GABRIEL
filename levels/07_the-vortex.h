{
    .key = "the-vortex", .name = "The Vortex", .kind = KIND_RINGS, .difficulty = 3,
    .briefing = "A Long Spiral Down to the Sea. Keep the Turn Steady.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_SUNSET,
    .startX = 700.0f, .startHeight = 620.0f, .startZ = 9400.0f,
    .allowed = FIT_SMALL | ALLOW(AIRCRAFT_F16), .recommended = AIRCRAFT_EXTRA,
    .medals = { 115.0f, 155.0f, 220.0f },
    .tasks = {
        RING(700.0f, 600.0f, 8600.0f, 60.0f, 0.0f), RING(0.0f, 540.0f, 7900.0f, 60.0f, 90.0f),
        RING(-700.0f, 480.0f, 8600.0f, 60.0f, 0.0f), RING(0.0f, 420.0f, 9300.0f, 60.0f, 90.0f),
        RING(700.0f, 350.0f, 8600.0f, 55.0f, 0.0f), RING(0.0f, 280.0f, 7900.0f, 55.0f, 90.0f),
        RING(-700.0f, 210.0f, 8600.0f, 50.0f, 0.0f), RING(0.0f, 140.0f, 9300.0f, 50.0f, 90.0f),
    },
},
