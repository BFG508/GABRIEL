{
    .key = "postage-stamp", .name = "Postage Stamp", .kind = KIND_LANDING, .difficulty = 3,
    .briefing = "A Strip of 280 m on Top of an Island. Come in Slowly and Touch Down Early.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 7000.0f, .startHeight = 380.0f, .startZ = 5600.0f,
    .allowed = ALLOW(AIRCRAFT_CESSNA) | ALLOW(AIRCRAFT_EXTRA) | ALLOW(AIRCRAFT_FOKKER), .recommended = AIRCRAFT_CESSNA,
    .medals = { 97.0f, 129.0f, 185.0f },
    .objects = {
        { .type = OBJECT_RUNWAY, .x = 7000.0f, .z = 1300.0f, .length = 280.0f, .width = 22.0f }, { .type = OBJECT_WINDSOCK, .x = 6960.0f, .z = 1240.0f },
    },
    .tasks = { LAND(7000.0f, 1300.0f) },
},
