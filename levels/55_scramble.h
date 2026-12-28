{
    .key = "scramble", .name = "Scramble", .kind = KIND_FORMATION, .difficulty = 4,
    .briefing = "An Airliner Does Not Answer the Radio. Take Off, Find It and Stay Close Behind It.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startZ = 850.0f,
    .allowed = ALLOW_FIGHTERS, .recommended = AIRCRAFT_TYPHOON,
    .medals = { 165.0f, 215.0f, 310.0f },
    .objects = {
        { .type = OBJECT_AIRPLANE, .x = -2500.0f, .z = -9000.0f, .height = 2600.0f, .yaw = -60.0f, .motion = MOTION_CIRCLE, .speed = 150.0f, .circleRadius = 6500.0f },
    },
    .tasks = { CLIMB(0.0f, 1500.0f, -3000.0f), FOLLOW(-2500.0f, -9000.0f) },
},
