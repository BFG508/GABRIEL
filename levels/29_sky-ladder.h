{
    .key = "sky-ladder", .name = "Sky Ladder", .kind = KIND_ALTITUDE, .difficulty = 3,
    .briefing = "A Spiral Staircase Up to 5500 m. Keep the Climb and the Turn Together.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NOON,
    .startX = 3600.0f, .startHeight = 420.0f, .startZ = 5200.0f,
    .allowed = ALLOW_FIGHTERS, .recommended = AIRCRAFT_TYPHOON,
    .medals = { 145.0f, 190.0f, 275.0f },
    .tasks = {
        RING(3600.0f, 688.0f, 3000.0f, 200.0f, 0.0f), RING(2546.0f, 1300.0f, 454.0f, 200.0f, 45.0f), RING(0.0f, 1805.0f, -600.0f, 200.0f, 90.0f),
        RING(-2546.0f, 2500.0f, 454.0f, 200.0f, -45.0f), RING(-3600.0f, 3048.0f, 3000.0f, 200.0f, 0.0f), RING(-2546.0f, 3700.0f, 5546.0f, 200.0f, 45.0f),
        RING(0.0f, 4300.0f, 6600.0f, 200.0f, -90.0f), RING(2546.0f, 4900.0f, 5546.0f, 200.0f, -45.0f), RING(3600.0f, 5488.0f, 3000.0f, 200.0f, 0.0f),
    },
},
