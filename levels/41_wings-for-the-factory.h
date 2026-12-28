{
    .key = "wings-for-the-factory", .name = "Wings for the Factory", .kind = KIND_DELIVERY, .difficulty = 3,
    .briefing = "Two Wings of an Airliner Travel in Your Head. The Factory Is Across the Canyon.",
    .map = MAP_CANYON, .timeOfDay = TIME_MORNING,
    .startX = 3600.0f, .startZ = 1350.0f,
    .allowed = ALLOW_AIRLINERS, .recommended = AIRCRAFT_BELUGA,
    .medals = { 180.0f, 230.0f, 335.0f },
    .objects = {
        { .type = OBJECT_RUNWAY, .x = -5400.0f, .z = -6000.0f, .yaw = 90.0f, .length = 2600.0f, .width = 60.0f },
        { .type = OBJECT_HANGAR, .x = -5300.0f, .z = -6170.0f }, { .type = OBJECT_HANGAR, .x = -5370.0f, .z = -6170.0f },
        { .type = OBJECT_TOWER, .x = -5150.0f, .z = -6150.0f },
    },
    .tasks = { GATE(3600.0f, 260.0f, -2800.0f), LAND(-5400.0f, -6000.0f) },
},
