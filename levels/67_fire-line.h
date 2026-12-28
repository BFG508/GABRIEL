{
    .key = "fire-line", .name = "Fire Line", .kind = KIND_RESCUE, .difficulty = 3,
    .briefing = "Six Fires Are Coming Down the Valley. Fly Low Over Each One and Let the Water Go.",
    .map = MAP_VALLEY, .timeOfDay = TIME_SUNSET,
    .startX = 110.0f, .startZ = 300.0f,
    .allowed = ALLOW_HELICOPTERS | ALLOW_LIGHT, .recommended = AIRCRAFT_MI26,
    .load = "Water",
    .medals = { 135.0f, 175.0f, 255.0f },
    .objects = {
        { .type = OBJECT_FIRE, .x = 1150.0f, .z = -900.0f }, { .type = OBJECT_FIRE, .x = 1500.0f, .z = -1700.0f },
        { .type = OBJECT_FIRE, .x = 1250.0f, .z = -2600.0f }, { .type = OBJECT_FIRE, .x = -150.0f, .z = -3300.0f },
        { .type = OBJECT_FIRE, .x = -450.0f, .z = -2300.0f }, { .type = OBJECT_FIRE, .x = 150.0f, .z = -1500.0f },
    },
    .tasks = {
        DROP(1150.0f, -900.0f), DROP(1500.0f, -1700.0f), DROP(1250.0f, -2600.0f), DROP(-150.0f, -3300.0f), DROP(-450.0f, -2300.0f), DROP(150.0f, -1500.0f),
    },
},
