{
    .key = "rookie-trail", .name = "Rookie Trail", .kind = KIND_RINGS, .difficulty = 1,
    .briefing = "A Relaxed Trail Over the Islands With Gentle Turns.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NOON,
    .startX = 0.0f, .startZ = 850.0f,
    .allowed = ALLOW_ALL & ~ALLOW_AIRLINERS, .recommended = AIRCRAFT_EXTRA,
    .medals = { 92.0f, 124.0f, 185.0f },
    .tasks = {
        RING(0.0f, 165.0f, -1400.0f, 62.0f, 0.0f), RING(70.0f, 140.0f, -2200.0f, 62.0f, -5.0f),
        RING(140.0f, 115.0f, -3000.0f, 62.0f, -1.0f), RING(110.0f, 130.0f, -3850.0f, 62.0f, 5.0f),
        RING(5.0f, 125.0f, -4700.0f, 62.0f, 8.0f), RING(-120.0f, 160.0f, -5500.0f, 62.0f, 9.0f),
    },
},
