{
    .key = "thirsty-spirit", .name = "Thirsty Spirit", .kind = KIND_FORMATION, .difficulty = 4,
    .briefing = "Twenty Hours in the Air and Little Fuel Left. Hold Your Place Behind the Tanker.",
    .map = MAP_CANYON, .timeOfDay = TIME_SUNSET,
    .startX = 0.0f, .startHeight = 1900.0f, .startZ = 9000.0f,
    .allowed = ALLOW(AIRCRAFT_B2) | ALLOW(AIRCRAFT_F16) | ALLOW(AIRCRAFT_TYPHOON) | ALLOW(AIRCRAFT_TOMCAT), .recommended = AIRCRAFT_B2,
    .medals = { 105.0f, 135.0f, 195.0f },
    .objects = {
        { .type = OBJECT_AIRPLANE, .x = 300.0f, .z = 6300.0f, .length = 30.0f, .height = 2200.0f, .motion = MOTION_CIRCLE, .speed = 140.0f, .circleRadius = 6000.0f },
    },
    .tasks = { FOLLOW(300.0f, 6300.0f) },
},
