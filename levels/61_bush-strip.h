{
    .key = "bush-strip", .name = "Bush Strip", .kind = KIND_LANDING, .difficulty = 4,
    .briefing = "The Doctor Must Reach a Village With 240 m of Grass Between the Trees.",
    .map = MAP_ALPS, .timeOfDay = TIME_MORNING,
    .weather = { .wind = { 3.0f, 0.0f, 1.0f }, .gusts = 2.0f, .turbulence = 0.15f },
    .startX = 0.0f, .startZ = 850.0f,
    .allowed = ALLOW(AIRCRAFT_CESSNA) | ALLOW(AIRCRAFT_EXTRA) | ALLOW(AIRCRAFT_FOKKER), .recommended = AIRCRAFT_CESSNA,
    .medals = { 175.0f, 225.0f, 325.0f },
    .objects = {
        { .type = OBJECT_RUNWAY, .x = -361.0f, .z = -4200.0f, .yaw = -7.0f, .length = 240.0f, .width = 20.0f },
        { .type = OBJECT_HOUSE, .x = -271.0f, .z = -4170.0f, .yaw = 15.0f }, { .type = OBJECT_HOUSE, .x = -261.0f, .z = -4230.0f, .yaw = 60.0f },
    },
    .tasks = { GATE(-200.0f, 130.0f, -1200.0f), LAND(-361.0f, -4200.0f) },
},
