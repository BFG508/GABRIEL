{
    .key = "ridge-runner", .name = "Ridge Runner", .kind = KIND_RINGS, .difficulty = 3,
    .briefing = "Jump From One Side of the Pass to the Other, Close to the Snow.",
    .map = MAP_ALPS, .timeOfDay = TIME_MORNING, .followPath = true,
    .startX = 0.0f, .startHeight = 420.0f, .startZ = 6200.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_SPITFIRE,
    .medals = { 115.0f, 150.0f, 215.0f },
    .tasks = {
        RING(500.0f, 386.0f, 5000.0f, 60.0f, -25.0f), RING(850.0f, 399.0f, 4000.0f, 60.0f, -12.0f), RING(300.0f, 470.0f, 2900.0f, 60.0f, 28.0f),
        RING(-450.0f, 505.0f, 1900.0f, 60.0f, 35.0f), RING(-900.0f, 548.0f, 800.0f, 60.0f, 15.0f), RING(-500.0f, 578.0f, -300.0f, 60.0f, -25.0f),
        RING(150.0f, 509.0f, -1300.0f, 60.0f, -32.0f), RING(500.0f, 612.0f, -2400.0f, 60.0f, -10.0f), RING(100.0f, 501.0f, -3600.0f, 60.0f, 20.0f),
        RING(-300.0f, 357.0f, -4800.0f, 60.0f, 20.0f),
    },
},
