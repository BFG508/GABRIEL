{
    .key = "heavy-lifting", .name = "Heavy Lifting", .kind = KIND_DELIVERY, .difficulty = 2,
    .briefing = "Three Loads for Three Building Sites Across the River. Stop at Each Pad.",
    .map = MAP_VALLEY, .timeOfDay = TIME_NOON,
    .startX = 110.0f, .startZ = 300.0f,
    .allowed = ALLOW_HELICOPTERS, .recommended = AIRCRAFT_MI26,
    .medals = { 235.0f, 305.0f, 445.0f },
    .objects = {
        { .type = OBJECT_HELIPAD, .x = 1300.0f, .z = -1900.0f, .width = 44.0f }, { .type = OBJECT_HELIPAD, .x = -1750.0f, .z = -1100.0f, .width = 44.0f },
        { .type = OBJECT_HELIPAD, .x = -1550.0f, .z = 1900.0f, .width = 44.0f },
    },
    .tasks = { LAND(1300.0f, -1900.0f), LAND(-1750.0f, -1100.0f), LAND(-1550.0f, 1900.0f) },
},
