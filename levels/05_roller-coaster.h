{
    .key = "roller-coaster", .name = "Roller Coaster", .kind = KIND_RINGS, .difficulty = 2,
    .briefing = "Up, Down and Up Again. Watch Your Speed on the Climbs.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 1100.0f, .startHeight = 200.0f, .startZ = 9000.0f,
    .allowed = FIT_SMALL | ALLOW(AIRCRAFT_F16), .recommended = AIRCRAFT_EXTRA,
    .medals = { 62.0f, 85.0f, 130.0f },
    .tasks = {
        RING(1100.0f, 200.0f, 8300.0f, 55.0f, 0.0f), RING(1000.0f, 90.0f, 7500.0f, 55.0f, 5.0f),
        RING(850.0f, 260.0f, 6600.0f, 55.0f, 8.0f), RING(650.0f, 90.0f, 5700.0f, 55.0f, 10.0f),
        RING(400.0f, 280.0f, 4800.0f, 55.0f, 12.0f), RING(100.0f, 110.0f, 3900.0f, 55.0f, 12.0f),
    },
},
