{
    .key = "miracle-on-the-river", .name = "Miracle on the River", .kind = KIND_LANDING, .difficulty = 5,
    .briefing = "Both Engines Are Gone and No Runway Is Close. The River Is Long and Straight.",
    .map = MAP_VALLEY, .timeOfDay = TIME_MORNING, .engineFailure = true, .ditching = true,
    .startX = -900.0f, .startHeight = 380.0f, .startZ = 5400.0f,
    .allowed = ALLOW(AIRCRAFT_A320), .recommended = AIRCRAFT_A320,
    .medals = { 91.0f, 120.0f, 175.0f },
    .tasks = { DITCH(-1000.0f, 400.0f, 0.0f) },
},
