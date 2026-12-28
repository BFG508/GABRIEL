{
    .key = "deck-hopper", .name = "Deck Hopper", .kind = KIND_DELIVERY, .difficulty = 4,
    .briefing = "Spare Parts for Two Frigates and a Carrier, and None of Them Waits for You.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_SUNSET,
    .startX = 105.0f, .startZ = 260.0f,
    .allowed = ALLOW_SMALL_HELICOPTERS, .recommended = AIRCRAFT_APACHE,
    .medals = { 285.0f, 370.0f, 535.0f },
    .objects = {
        { .type = OBJECT_FRIGATE, .x = 1200.0f, .z = 6500.0f, .yaw = 30.0f, .motion = MOTION_STRAIGHT, .speed = 4.0f },
        { .type = OBJECT_FRIGATE, .x = -900.0f, .z = 7600.0f, .motion = MOTION_CIRCLE, .speed = 5.0f, .circleRadius = 600.0f },
        { .type = OBJECT_CARRIER, .x = 200.0f, .z = 9300.0f, .yaw = -90.0f, .motion = MOTION_STRAIGHT, .speed = 6.0f },
    },
    .tasks = { LAND(1200.0f, 6500.0f), LAND(-900.0f, 7600.0f), LAND(200.0f, 9300.0f) },
},
