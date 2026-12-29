{
    .key = "night-mail", .name = "Night Mail", .kind = KIND_DELIVERY, .difficulty = 3,
    .briefing = "A Bag of Letters, a Dark Pass and a Row of Lamps at the End of It.",
    .map = MAP_ALPS, .timeOfDay = TIME_NIGHT,
    .startX = 0.0f, .startZ = 850.0f,
    .allowed = ALLOW_LIGHT, .recommended = AIRCRAFT_SPITFIRE,
    .timeLimit = 720.0f, .medals = { 240.0f, 310.0f, 450.0f },
    .objects = {
        { .type = OBJECT_RUNWAY, .x = -297.0f, .z = -5600.0f, .yaw = -15.0f, .length = 1000.0f, .width = 30.0f },
        { .type = OBJECT_HOUSE, .x = -147.0f, .z = -5540.0f, .yaw = -15.0f },
    },
    .tasks = { LAND(-297.0f, -5600.0f), LAND(0.0f, 0.0f) },
},
