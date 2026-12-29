{
    .key = "the-orbit", .name = "The Orbit", .kind = KIND_RINGS, .difficulty = 1,
    .briefing = "One Wide Circle to the Left, Back to Where You Started.",
    .map = MAP_VALLEY, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startHeight = 180.0f, .startZ = 900.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_CESSNA,
    .medals = { 115.0f, 150.0f, 230.0f },
    .tasks = {
        RING(0.0f, 180.0f, 0.0f, 55.0f, 0.0f), RING(-700.0f, 180.0f, -700.0f, 55.0f, 90.0f),
        RING(-1400.0f, 180.0f, 0.0f, 55.0f, 0.0f), RING(-700.0f, 180.0f, 700.0f, 55.0f, 90.0f),
        RING(0.0f, 180.0f, 0.0f, 55.0f, 0.0f),
    },
},
