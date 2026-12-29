{
    .key = "cliffhanger", .name = "Cliffhanger", .kind = KIND_TAKEOFF, .difficulty = 3,
    .briefing = "The Strip Is 170 m Long and Ends at the Rim of the Canyon. Then, Down You Go.",
    .map = MAP_CANYON, .timeOfDay = TIME_MORNING,
    .startX = -414.0f, .startZ = 1800.0f, .startYaw = -90.0f,
    .allowed = ALLOW_LIGHT, .recommended = AIRCRAFT_EXTRA,
    .medals = { 79.0f, 102.0f, 150.0f },
    .objects = { { .type = OBJECT_RUNWAY, .x = -344.0f, .z = 1800.0f, .yaw = -90.0f, .length = 170.0f, .width = 22.0f } },
    .tasks = {
        RING(-84.0f, 45.0f, 1800.0f, 45.0f, 90.0f), RING(518.0f, 210.0f, 1150.0f, 45.0f, -5.0f), RING(382.0f, 130.0f, 300.0f, 45.0f, 24.0f),
        RING(-146.0f, 110.0f, -500.0f, 45.0f, 38.0f), RING(-696.0f, 110.0f, -1300.0f, 45.0f, 25.0f), RING(-755.0f, 260.0f, -2300.0f, 50.0f, -18.0f),
    },
},
