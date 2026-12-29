{
    .key = "island-courier", .name = "Island Courier", .kind = KIND_DELIVERY, .difficulty = 3,
    .briefing = "Three Islands, Three Parcels. Come to a Full Stop at Each Airstrip.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_MORNING,
    .startX = 0.0f, .startZ = -500.0f, .startYaw = 180.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_SPITFIRE,
    .timeLimit = 900.0f, .medals = { 440.0f, 580.0f, 775.0f },
    .tasks = { LAND(3000.0f, 3900.0f), LAND(-3000.0f, 3300.0f), LAND(-3500.0f, -3300.0f) },
},
