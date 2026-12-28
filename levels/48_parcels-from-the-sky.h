{
    .key = "parcels-from-the-sky", .name = "Parcels From the Sky", .kind = KIND_DELIVERY, .difficulty = 2,
    .briefing = "Five Camps in the Snow Wait for Food. Fly Low, and Each Parcel Drops on Its Own.",
    .map = MAP_ALPS, .timeOfDay = TIME_MORNING,
    .startX = 351.0f, .startHeight = 200.0f, .startZ = 5400.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_CESSNA,
    .medals = { 150.0f, 195.0f, 280.0f },
    .objects = {
        { .type = OBJECT_CLIMBER, .x = 924.0f, .z = 3900.0f }, { .type = OBJECT_CLIMBER, .x = 328.0f, .z = 2300.0f },
        { .type = OBJECT_CLIMBER, .x = 463.0f, .z = 700.0f }, { .type = OBJECT_CLIMBER, .x = -652.0f, .z = -1200.0f },
        { .type = OBJECT_CLIMBER, .x = -438.0f, .z = -2900.0f },
    },
    .tasks = { DROP(924.0f, 3900.0f), DROP(328.0f, 2300.0f), DROP(463.0f, 700.0f), DROP(-652.0f, -1200.0f), DROP(-438.0f, -2900.0f) },
},
