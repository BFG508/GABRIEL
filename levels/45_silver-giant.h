{
    .key = "silver-giant", .name = "Silver Giant", .kind = KIND_RINGS, .difficulty = 2,
    .briefing = "An Airship Longer Than Three Jumbos. Start Every Turn Long Before You Need It.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 300.0f, .startHeight = 260.0f, .startZ = 9900.0f,
    .allowed = ALLOW(AIRCRAFT_HINDENBURG), .recommended = AIRCRAFT_HINDENBURG,
    .medals = { 260.0f, 340.0f, 490.0f },
    .tasks = {
        RING(300.0f, 250.0f, 9100.0f, 90.0f, 0.0f), RING(100.0f, 270.0f, 8100.0f, 90.0f, 25.0f), RING(-600.0f, 290.0f, 7300.0f, 90.0f, 60.0f),
        RING(-2300.0f, 280.0f, 7300.0f, 90.0f, -80.0f), RING(-3414.0f, 260.0f, 8076.0f, 90.0f, -30.0f), RING(-3700.0f, 250.0f, 9900.0f, 90.0f, 0.0f),
    },
},
