{
    .key = "the-red-baron", .name = "The Red Baron", .kind = KIND_RINGS, .difficulty = 3,
    .briefing = "Your Triplane Turns Like Nothing Else. Weave Through the Rings and Come Back.",
    .map = MAP_VALLEY, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startHeight = 130.0f, .startZ = 1500.0f,
    .allowed = ALLOW(AIRCRAFT_FOKKER), .recommended = AIRCRAFT_FOKKER,
    .medals = { 120.0f, 160.0f, 230.0f },
    .tasks = {
        RING(0.0f, 120.0f, 1000.0f, 32.0f, 0.0f), RING(140.0f, 125.0f, 650.0f, 32.0f, -35.0f), RING(-120.0f, 130.0f, 250.0f, 32.0f, 40.0f),
        RING(140.0f, 135.0f, -150.0f, 32.0f, -40.0f), RING(-60.0f, 140.0f, -520.0f, 32.0f, 40.0f), RING(-330.0f, 140.0f, -760.0f, 34.0f, 90.0f),
        RING(-560.0f, 130.0f, -520.0f, 34.0f, 0.0f), RING(-420.0f, 120.0f, -120.0f, 32.0f, 35.0f), RING(-600.0f, 115.0f, 280.0f, 32.0f, -30.0f),
        RING(-420.0f, 110.0f, 700.0f, 32.0f, 25.0f),
    },
},
