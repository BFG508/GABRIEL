{
    .key = "night-carrier", .name = "Night Carrier", .kind = KIND_LANDING, .difficulty = 5,
    .briefing = "Find the Lights of the Carrier in the Dark and Land on It.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_NIGHT,
    .weather = { .wind = { 4.0f, 0.0f, 3.0f }, .turbulence = 0.1f },
    .startX = 1200.0f, .startHeight = 320.0f, .startZ = 14600.0f,
    .allowed = FIT_SMALL | ALLOW_FIGHTERS | ALLOW(AIRCRAFT_A320), .recommended = AIRCRAFT_F16,
    .medals = { 55.0f, 105.0f, 185.0f },
    .objects = {
        { .type = OBJECT_CARRIER, .x = 0.0f, .z = 9800.0f, .motion = MOTION_STRAIGHT, .speed = 14.0f },
        { .type = OBJECT_FRIGATE, .x = 420.0f, .z = 9300.0f, .motion = MOTION_STRAIGHT, .speed = 14.0f },
    },
    .tasks = { LAND(0.0f, 9800.0f) },
},
