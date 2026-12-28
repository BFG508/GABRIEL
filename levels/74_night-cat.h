{
    .key = "night-cat", .name = "Night Cat", .kind = KIND_LANDING, .difficulty = 5,
    .briefing = "A Tomcat, a Dark Sea and a Small Row of Lights. Twice.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NIGHT,
    .weather = { .wind = { 3.0f, 0.0f, 3.0f }, .turbulence = 0.1f },
    .startX = 0.0f, .startZ = 9630.0f,
    .allowed = ALLOW_FIGHTERS, .recommended = AIRCRAFT_TOMCAT,
    .medals = { 140.0f, 180.0f, 260.0f },
    .objects = {
        { .type = OBJECT_CARRIER, .x = 0.0f, .z = 9500.0f, .motion = MOTION_STRAIGHT, .speed = 8.0f },
        { .type = OBJECT_FRIGATE, .x = 450.0f, .z = 9000.0f, .motion = MOTION_STRAIGHT, .speed = 8.0f },
    },
    .tasks = {
        RING(0.0f, 260.0f, 7000.0f, 100.0f, 0.0f), RING(-1700.0f, 400.0f, 5300.0f, 120.0f, 90.0f), RING(-3400.0f, 460.0f, 7000.0f, 120.0f, 0.0f),
        RING(-3400.0f, 460.0f, 10400.0f, 120.0f, 0.0f), RING(-1700.0f, 420.0f, 12300.0f, 120.0f, 90.0f), LAND(0.0f, 9500.0f),
    },
},
