# Missions

Each file in this folder is one mission. [all.h](all.h) lists them in the order of the game. The menu, the charts, the tables of times and the tests adapt to that list.

## Add a mission

1. Copy the file of a similar mission and give it a new name, such as `sunset-loop.h`.
2. Change its `key`, `name` and `briefing`, and then its data. Write the texts in Title Case, like the example below. The key must be new and short, with only lowercase letters, digits and hyphens, because it also names the file of its times.
3. Add its line to [all.h](all.h), in the place where you want it:

   ```c
   #include "sunset-loop.h"
   ```

4. Let the computer pilot fly it. It shows its time with each aircraft, which helps you choose the medals:

   ```sh
   make fly LEVEL=sunset-loop
   ```

5. Run `make test` to check every mission, and `make run` to play it.

**Never change the key of a published mission**, because the saved times use it. You can move its line in `all.h` at any time. If you remove a mission, the file with its times stays on the computer of the player, and the times return if the mission does.

## Example

```c
{
    .key = "sunset-loop", .name = "Sunset Loop", .kind = KIND_RINGS, .difficulty = 2,
    .briefing = "Three Rings Over the Sea, and Back to the Runway.",
    .map = MAP_ISLANDS, .timeOfDay = TIME_SUNSET,
    .startX = 0.0f, .startZ = 850.0f,
    .allowed = FIT_SMALL, .recommended = AIRCRAFT_EXTRA,
    .medals = { 140.0f, 180.0f, 260.0f },
    .tasks = {
        RING(0.0f, 80.0f, -1300.0f, 55.0f, 0.0f), RING(700.0f, 120.0f, -2200.0f, 55.0f, -60.0f),
        RING(1500.0f, 120.0f, -1300.0f, 55.0f, 0.0f), LAND(0.0f, 0.0f),
    },
},
```

The file ends with a comma, because it is one element of a list.

## Coordinates

Distances are in meters and angles in degrees. North is `-Z` and east is `+X`. The terrain goes from -10240 to 10240 on both axes. Heights start at the ground, or at the sea.

With `.followPath = true`, X is the distance from the center line of the valley, the canyon or the pass.

## Fields

| Field | Meaning |
|:---|:---|
| `key`, `name`, `briefing` | The permanent key, and the two texts that the player reads |
| `kind` | Icon of the mission: `KIND_RINGS`, `KIND_LANDING`, `KIND_RESTRICTED`, `KIND_RESCUE`, `KIND_DELIVERY` or `KIND_FINAL` |
| `difficulty` | 1 to 5 |
| `map` | `MAP_VALLEY`, `MAP_ISLANDS`, `MAP_CANYON` or `MAP_ALPS` |
| `timeOfDay` | `TIME_NOON`, `TIME_MORNING`, `TIME_SUNSET`, `TIME_NIGHT`, `TIME_STORM` or `TIME_SNOWFALL` |
| `weather` | `wind` in m/s, `gusts` in m/s, `turbulence` from 0 to 1, and `visibility` in meters |
| `startX`, `startHeight`, `startZ`, `startYaw` | Where the flight starts. Without a height, the aircraft waits on the ground |
| `allowed`, `recommended` | `ALLOW_ALL`, `ALLOW_AIRPLANES`, `ALLOW_HELICOPTERS`, `ALLOW_LIGHT`, `FIT_SMALL`, or some `ALLOW(AIRCRAFT_F16)` joined with a vertical bar |
| `medals` | Gold, silver and bronze times in seconds |
| `corridor`, `ceiling` | Half the width of the allowed route, and its highest height above the ground |
| `radars` | Up to 6 zones that see the player: `{ x, z, radius }` |
| `timeLimit` | Seconds until the mission fails |
| `aerobatic`, `engineFailure` | Lets the assisted mode fly loops, or starts without an engine |
| `objects` | Up to 8 extra objects, such as an `OBJECT_CARRIER` that moves or an `OBJECT_CLIMBER` |
| `tasks` | Up to 20 tasks, in order |

A field that you leave out is off.

## Tasks

| Task | What the player does |
|:---|:---|
| `RING(x, height, z, radius, yaw)` | Fly through a ring. With a yaw of 0 it faces north and south |
| `RING_TILTED(x, height, z, radius, yaw, pitch)` | The same, with a ring that leans |
| `GATE(x, height, z)` | Pass near a point of the route |
| `LAND(x, z)` | Stop on the runway, pad or ship nearest to that point |
| `HOVER(x, z)` | Hold a helicopter still above that point |

The game has room for 100 missions. Raise `MAX_LEVELS` in [include/levels.h](../include/levels.h) if you need more.
