{
    .key = "shuttle-carrier", .name = "Shuttle Carrier", .kind = KIND_RINGS, .difficulty = 3,
    .briefing = "Six Engines and a Spacecraft Made of Air on Your Back. Fly One Wide Circuit and Land.",
    .map = MAP_CANYON, .timeOfDay = TIME_NOON,
    .startX = 3600.0f, .startZ = 1400.0f,
    .allowed = ALLOW_LARGE, .recommended = AIRCRAFT_MRIYA,
    .medals = { 405.0f, 525.0f, 765.0f },
    .tasks = {
        RING(3600.0f, 200.0f, -3200.0f, 90.0f, 0.0f), RING(1500.0f, 442.0f, -7200.0f, 100.0f, 60.0f), RING(-2500.0f, 549.0f, -7200.0f, 100.0f, -60.0f),
        RING(-4700.0f, 552.0f, -3200.0f, 100.0f, 0.0f), RING(-4300.0f, 564.0f, 3000.0f, 100.0f, 0.0f), RING(-3150.0f, 403.0f, 7400.0f, 110.0f, 45.0f),
        RING(-350.0f, 623.0f, 8800.0f, 110.0f, 90.0f), RING(2450.0f, 408.0f, 7700.0f, 110.0f, -45.0f), RING(3600.0f, 335.0f, 5200.0f, 110.0f, 0.0f),
        LAND(3600.0f, 0.0f),
    },
},
