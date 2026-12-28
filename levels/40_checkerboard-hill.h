{
    .key = "checkerboard-hill", .name = "Checkerboard Hill", .kind = KIND_LANDING, .difficulty = 4,
    .briefing = "Aim at the Hill, Turn Right at the Last Moment and Find the Runway, as in Old Hong Kong.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_SUNSET,
    .weather = { .wind = { 5.0f, 0.0f, 2.0f }, .gusts = 3.0f, .turbulence = 0.15f },
    .startX = -5300.0f, .startHeight = 480.0f, .startZ = 10500.0f, .startYaw = -44.0f,
    .allowed = ALLOW_LARGE | ALLOW(AIRCRAFT_FALCON), .recommended = AIRCRAFT_JUMBO,
    .corridor = 500.0f,
    .medals = { 120.0f, 155.0f, 220.0f },
    .tasks = {
        GATE(-3900.0f, 440.0f, 9100.0f), GATE(-2500.0f, 380.0f, 7600.0f), GATE(-1000.0f, 320.0f, 6000.0f), GATE(-60.0f, 280.0f, 4500.0f), LAND(0.0f, 0.0f),
    },
},
