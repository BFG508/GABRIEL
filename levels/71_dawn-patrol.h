{
    .key = "dawn-patrol", .name = "Dawn Patrol", .kind = KIND_TAKEOFF, .difficulty = 3,
    .briefing = "Up at First Light From 150 m of Grass, a Look at the River and Back for Breakfast.",
    .map = MAP_VALLEY, .timeOfDay = TIME_MORNING,
    .startX = 420.0f, .startZ = 1365.0f,
    .allowed = ALLOW(AIRCRAFT_FOKKER) | ALLOW(AIRCRAFT_CESSNA), .recommended = AIRCRAFT_FOKKER,
    .medals = { 205.0f, 265.0f, 380.0f },
    .objects = {
        { .type = OBJECT_RUNWAY, .x = 420.0f, .z = 1300.0f, .length = 150.0f, .width = 20.0f },
        { .type = OBJECT_HANGAR, .x = 510.0f, .z = 1330.0f, .yaw = 90.0f }, { .type = OBJECT_WINDSOCK, .x = 385.0f, .z = 1270.0f },
    },
    .tasks = {
        RING(420.0f, 45.0f, 900.0f, 35.0f, 0.0f), RING(100.0f, 90.0f, 250.0f, 35.0f, 45.0f), RING(-700.0f, 100.0f, -100.0f, 35.0f, 90.0f),
        RING(-1100.0f, 90.0f, 600.0f, 35.0f, 0.0f), RING(-800.0f, 100.0f, 1500.0f, 35.0f, -50.0f), LAND(420.0f, 1300.0f),
    },
},
