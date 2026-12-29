{
    .key = "against-the-wind", .name = "Against the Wind", .kind = KIND_RESTRICTED, .difficulty = 4,
    .briefing = "A Storm From the Side and an Airship as Long as a Street. Stay on the Marked Route.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_STORM,
    .weather = { .wind = { 10.0f, 0.0f, -4.0f }, .gusts = 6.0f, .turbulence = 0.4f },
    .startX = 0.0f, .startHeight = 300.0f, .startZ = 10000.0f, .startYaw = 18.0f,
    .allowed = ALLOW(AIRCRAFT_HINDENBURG), .recommended = AIRCRAFT_HINDENBURG,
    .corridor = 300.0f,
    .medals = { 235.0f, 300.0f, 435.0f },
    .tasks = {
        GATE(0.0f, 280.0f, 8900.0f), GATE(-500.0f, 280.0f, 7800.0f), GATE(-1500.0f, 300.0f, 6900.0f), GATE(-2700.0f, 330.0f, 6500.0f),
        GATE(-3900.0f, 320.0f, 6000.0f),
    },
},
