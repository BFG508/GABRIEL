{
    .key = "wave-skimmer", .name = "Wave Skimmer", .kind = KIND_RESTRICTED, .difficulty = 4,
    .briefing = "Under 100 m the Radar Sees Only Waves. Race Across the Bay at 1000 km/h.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_SUNSET,
    .startX = 1300.0f, .startHeight = 60.0f, .startZ = 14600.0f,
    .allowed = ALLOW_FIGHTERS, .recommended = AIRCRAFT_TOMCAT,
    .ceiling = 100.0f,
    .medals = { 58.0f, 75.0f, 110.0f },
    .tasks = {
        GATE(1300.0f, 55.0f, 12600.0f), GATE(700.0f, 55.0f, 10700.0f), GATE(1200.0f, 55.0f, 9000.0f), GATE(1000.0f, 55.0f, 7200.0f),
        SPEED(1200.0f, 5500.0f, 278.0f),
    },
},
