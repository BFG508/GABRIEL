{
    .key = "mountain-rescue", .name = "Mountain Rescue", .kind = KIND_RESCUE, .difficulty = 4,
    .briefing = "Hover Over Each Climber Until Aboard, Then Reach the Hospital.",
    .map = MAP_ALPS, .timeOfDay = TIME_MORNING,
    .weather = { .wind = { 4.0f, 0.0f, 2.0f }, .gusts = 2.0f, .turbulence = 0.2f },
    .startX = 60.0f, .startZ = 420.0f,
    .allowed = ALLOW_SMALL_HELICOPTERS, .recommended = AIRCRAFT_H145,
    .medals = { 310.0f, 400.0f, 530.0f },
    .objects = {
        { .type = OBJECT_CLIMBER, .x = -1250.0f, .z = -300.0f }, { .type = OBJECT_CLIMBER, .x = -900.0f, .z = -1900.0f },
        { .type = OBJECT_CLIMBER, .x = 1100.0f, .z = -1700.0f },
    },
    .tasks = { HOVER(-1250.0f, -300.0f), HOVER(-900.0f, -1900.0f), HOVER(1100.0f, -1700.0f), LAND(190.0f, 420.0f) },
},
