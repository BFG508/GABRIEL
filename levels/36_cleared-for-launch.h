{
    .key = "cleared-for-launch", .name = "Cleared for Launch", .kind = KIND_TAKEOFF, .difficulty = 3,
    .briefing = "The Deck Is Short and the Sea Is Close. Full Throttle, and Up to 2500 m.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startZ = 9130.0f,
    .allowed = ALLOW_FIGHTERS | ALLOW(AIRCRAFT_SPITFIRE), .recommended = AIRCRAFT_TOMCAT,
    .medals = { 53.0f, 69.0f, 99.0f },
    .objects = {
        { .type = OBJECT_CARRIER, .x = 0.0f, .z = 9000.0f, .motion = MOTION_STRAIGHT, .speed = 12.0f },
        { .type = OBJECT_FRIGATE, .x = 500.0f, .z = 8400.0f, .motion = MOTION_STRAIGHT, .speed = 12.0f },
    },
    .tasks = { RING(0.0f, 130.0f, 6900.0f, 70.0f, 0.0f), RING(-500.0f, 500.0f, 5200.0f, 80.0f, 20.0f), CLIMB(-1500.0f, 2500.0f, 0.0f) },
},
