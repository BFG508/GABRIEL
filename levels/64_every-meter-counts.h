{
    .key = "every-meter-counts", .name = "Every Meter Counts", .kind = KIND_TAKEOFF, .difficulty = 3,
    .briefing = "The Largest Aircraft Ever Built, on a Strip Made for Small Ones.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NOON,
    .startX = 3480.0f, .startZ = 4177.0f, .startYaw = 60.0f,
    .allowed = ALLOW_LARGE | ALLOW(AIRCRAFT_FALCON), .recommended = AIRCRAFT_MRIYA,
    .medals = { 115.0f, 145.0f, 210.0f },
    .tasks = { RING(1000.0f, 170.0f, 2750.0f, 90.0f, 60.0f), GATE(-2600.0f, 420.0f, 1500.0f), GATE(-6000.0f, 500.0f, 2600.0f) },
},
