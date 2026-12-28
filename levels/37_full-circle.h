{
    .key = "full-circle", .name = "Full Circle", .kind = KIND_LANDING, .difficulty = 4,
    .briefing = "Take Off From the Carrier, Fly Around It and Catch the Wire Again.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NOON,
    .startX = 0.0f, .startZ = 8630.0f,
    .allowed = ALLOW_FIGHTERS | ALLOW(AIRCRAFT_SPITFIRE), .recommended = AIRCRAFT_TOMCAT,
    .medals = { 160.0f, 205.0f, 295.0f },
    .objects = { { .type = OBJECT_CARRIER, .x = 0.0f, .z = 8500.0f, .motion = MOTION_STRAIGHT, .speed = 9.0f } },
    .tasks = {
        GATE(300.0f, 200.0f, 6300.0f), GATE(2300.0f, 300.0f, 7300.0f), GATE(2500.0f, 320.0f, 9900.0f), GATE(800.0f, 320.0f, 12300.0f), LAND(0.0f, 8500.0f),
    },
},
