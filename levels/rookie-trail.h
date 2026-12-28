{
    .key = "rookie-trail", .name = "Rookie Trail", .kind = KIND_RINGS, .difficulty = 1,
    .briefing = "A Relaxed Trail Over the Islands With Gentle Turns.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NOON,
    .startX = 0.0f, .startZ = 850.0f,
    .allowed = ALLOW_ALL & ~ALLOW(AIRCRAFT_A320), .recommended = AIRCRAFT_EXTRA,
    .medals = { 85.0f, 115.0f, 170.0f },
    .tasks = {
        RING(0.0f, 60.0f, -1300.0f, 55.0f, 0.0f), RING(180.0f, 100.0f, -2100.0f, 55.0f, -12.0f),
        RING(420.0f, 70.0f, -2900.0f, 55.0f, -15.0f), RING(180.0f, 130.0f, -3800.0f, 55.0f, 18.0f),
        RING(-250.0f, 110.0f, -4600.0f, 55.0f, 25.0f), RING(-500.0f, 90.0f, -5500.0f, 55.0f, 10.0f),
    },
},
