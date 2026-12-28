<p><img src=".github/assets/social-preview.png" alt="GABRIEL, a flight game in C and raylib. An SR-71 Blackbird with its afterburners on flies toward a gold ring in front of an island" width="100%"></p>

# GABRIEL

GABRIEL is a flight game for Windows, Linux and Android, written in C with [raylib](https://github.com/raysan5/raylib). The name means **G**eneral **A**viation & **B**asic **R**aylib **I**nteractive **E**ngine **L**ayer. You fly 8 aircraft through 25 missions, with a keyboard, a gamepad or a touch screen.

**The game uses no external assets.** Its own C code makes every model, map, texture, sound, song and letter. Each system gets one file of less than 3 MB, with the whole game inside.

| | |
|:---:|:---:|
| ![An SR-71 Blackbird banks through a gold ring over the sea](brand/screenshots/blackbird.png) | ![A Spitfire banks inside a canyon at sunset](brand/screenshots/canyon.png) |
| ![A rescue helicopter approaches an aircraft carrier](brand/screenshots/carrier.png) | ![An Extra 300 dives toward a ring above a snowy airfield](brand/screenshots/mountains.png) |
| ![The mission screen, with the chart of a canyon route](brand/screenshots/missions.png) | ![The hangar, with the SR-71 Blackbird in pieces](brand/screenshots/hangar.png) |

## What it does

| Area | Contents |
|:---|:---|
| Flight | Airplanes and helicopters, each in an assisted and a realistic model |
| Missions | Ring races, landings, flights below the radar, a mountain rescue, island deliveries and a final trial |
| Maps | A green valley, an island chain, a desert canyon and a snowy mountain range, each 20 km wide |
| Weather and light | Noon, morning, sunset, night, storm and snowfall, with wind, gusts and turbulence |
| Times | Gold, silver and bronze medals, and the ten best times of each mission for each flight model |
| Cameras | Chase, far and cockpit, all with free look |
| Sound | Engines that follow power and speed, wind, rain, warnings and three quiet, ambient pieces of music |
| Hangar | Take each aircraft apart, look at its pieces from any side and read their stories, 120 in all |
| Autopilot | Wins the gold medal of any mission while you watch which controls it uses |
| Settings | Graphics quality, frames per second, resolution, full screen or window, reduced motion, units, volumes, interface size, sensitivity, and the size, side and opacity of the touch controls |

## Watch the autopilot

Choose a mission and then **Watch the Autopilot**. It flies the whole mission without a penalty and wins the gold medal. You touch nothing. The screen shows the exact controls that it uses, on the device that you play with:

| Keyboard | Gamepad |
|:---:|:---:|
| ![The autopilot turns between two rings, and a small keyboard lights up the keys that it holds](brand/screenshots/autopilot-keyboard.gif) | ![The autopilot dives into a canyon, and a drawn gamepad moves its stick and its triggers](brand/screenshots/autopilot-gamepad.gif) |

| Phone |
|:---:|
| ![The autopilot lands on a moving ship, and the stick and the throttle of the phone move by themselves](brand/screenshots/autopilot-touch.gif) |

The autopilot flies with those controls and nothing else, and its hands have the limits of a person, so you can copy the flight. It reacts in 0.2 seconds, holds each key for at least a tenth of a second, never makes a stick jump, and uses two thumbs on a phone. It uses the recommended aircraft and assisted flight. Its time is not saved.

Assisted flight is something else. There you fly, and the aircraft helps you. The section [Flight models](#flight-models) explains it.

## Aircraft

![The eight aircraft: Cessna 172, Extra 300, Spitfire, F-16, SR-71 Blackbird, Airbus A320, AH-64 Apache and H145](brand/screenshots/aircraft.png)

| Aircraft | Type | Mass | Top speed | What to expect |
|:---|:---|---:|---:|:---|
| Cessna 172 | Trainer | 1,000 kg | 259 km/h | Slow and stable. Start here |
| Extra 300 | Aerobatics | 870 kg | 396 km/h | Rolls at 330° per second |
| Spitfire | Classic fighter | 3,000 kg | 630 km/h | Fast, and still turns well |
| F-16 | Jet fighter | 11,500 kg | 1,512 km/h | More thrust than weight |
| SR-71 Blackbird | Extreme speed | 42,000 kg | 3,240 km/h | Needs the most room to turn |
| Airbus A320 | Airliner | 60,000 kg | 900 km/h | Answers slowly, so plan each turn early |
| AH-64 Apache | Attack helicopter | 7,500 kg | 288 km/h | The quicker of the two helicopters |
| H145 | Rescue helicopter | 3,500 kg | 252 km/h | The steadier one in a hover |

These are the numbers that the game uses. Each mission lists which aircraft it accepts.

### Hangar

![The Spitfire comes apart in the hangar. The pointer chooses its engine, comes nearer and turns it, and then the aircraft goes back together](brand/screenshots/hangar.gif)

Open **Hangar** in the main menu and choose an aircraft. **Take Apart** separates it into 12 to 16 pieces, from the wings to what the skin hides: engines, radars, guns, tanks and seats. Choose a piece on the stage or in the list to see it alone. Each aircraft and each piece has a short story about the real one.

| Action | Mouse | Keyboard | Gamepad | Touch |
|:---|:---|:---|:---|:---|
| Turn | Drag | W, A, S, D | Right stick | Drag |
| Zoom | Wheel | Q, E | Triggers | Two fingers |
| Choose | Click | Arrow keys and Enter | Left stick and the confirm button | Tap |
| Go back a step | Back | Escape | Circle or B | Back |

## Flight models

Each flight model has its own table of times.

- **Assisted.** The aircraft levels itself, coordinates its turns and avoids stalls. Helicopters hover when you let go.
- **Realistic.** You control every axis. Airplanes stall, drift in crosswinds and need the rudder. Helicopters need the pedals to hold their heading.

## Missions

| Missions | Job |
|:---|:---|
| 1 to 10 | Fly through rings against the clock |
| 11 to 15 | Land on a runway, a pad or a moving ship |
| 16 to 20 | Follow a narrow route, below the radar or through bad weather |
| 21, Dead Stick | Glide to the runway without an engine |
| 22, Mountain Rescue | Hover over the climbers and take them to the hospital |
| 23, Island Courier | Deliver cargo to three islands before time runs out |
| 24, Night Carrier | Land on a moving carrier in the dark |
| 25, Gabriel's Trial | Rings, low flight and a landing in one mission |

Before each mission you see a chart, drawn from the same terrain that you fly over.

Each mission is one small file in `levels/`. To add your own, copy one, change it and add its name to a list. The [mission guide](levels/README.md) explains every field and has a complete example.

## Install

| System | File | Steps |
|:---|:---|:---|
| Windows | `GABRIEL.exe` | Double-click it. There is nothing to install |
| Linux on a PC | `GABRIEL.x86_64` | Run `chmod +x GABRIEL.x86_64` once, then open it |
| Linux on ARM, such as a Raspberry Pi | `GABRIEL.aarch64` | Run `chmod +x GABRIEL.aarch64` once, then open it |
| Android | `GABRIEL.apk` | Open it on the device and allow the installation |

There is no published release yet, so [build the files](#build) first. They appear in `dist/`.

## Compatibility

| | Windows | Linux | Android |
|:---|:---|:---|:---|
| System | 64-bit | 64-bit, glibc 2.17 or later, X11 or XWayland | Android 5.0 or later |
| Processor | x86-64 | x86-64 or ARM64 | `arm64-v8a`, `armeabi-v7a`, `x86_64` and `x86` |
| Graphics | OpenGL 2.1 | OpenGL 2.1 | OpenGL ES 2.0 |
| Settings and times | `%APPDATA%\GABRIEL` | `~/.local/share/GABRIEL` | Private storage of the app |

The interface fits windows from 480 x 270, tall windows, ultrawide monitors, tablets, and phones with a notch. If the graphics driver is too old, a message says so.

### Graphics and speed

| Setting | Options | At the start |
|:---|:---|:---|
| Quality | Balanced, Low, Medium, High, Ultra | Balanced |
| Frames per Second | Match Screen, or a limit from 30 to 1000. A phone offers up to what its screen can show | Match Screen |
| Resolution | The native one of the screen, or fewer lines down to 360 | Native |
| Full Screen | On or off. F11 also changes it | On |
| Window Size | Two thirds of the screen, or a fixed size | Two thirds |

- **Balanced.** The first time on each device, the game draws its title scene and measures how long it takes. It starts with Low and goes up while there is time left for a flight. It measures again if the graphics card, the size of the screen or its frequency change.
- **During a flight.** If the frame rate drops, Balanced first lowers the resolution of the scene and then the quality. The interface always keeps the native resolution. The quality goes up again between flights.
- **1000 frames per second.** This is the frequency of the fastest monitors announced so far. Above the frequency of the screen, the game stops waiting for it.

**Not tested yet:** a real phone, tilt steering, a real gamepad, a screen faster than 60 Hz, a Linux computer with its own graphics card, and any Linux computer with an ARM processor. The Android version has run on emulators with Android 5.0 and 16, the second one also with a virtual gamepad and simulated fingers. The Linux version has run on Ubuntu 22.04 with software graphics.

## Controls

| Action | Keyboard | Gamepad | Touch |
|:---|:---|:---|:---|
| Climb, dive | Space, Shift | Left stick | Left stick |
| Turn | A, D | Left stick | Left stick, or tilt the phone |
| Throttle | W, S | Triggers | Right slider |
| Rudder | Q, E | Bumpers | Arrow buttons |
| Brake | B | Circle or B | BRAKE |
| Flaps, landing gear | F, G | Square or X, Triangle or Y | FLAPS, GEAR |
| Look around | Arrow keys | Right stick | Drag the sky |
| Camera | C | D-pad up | Camera button |
| Restart | R | Select | Pause menu |
| Pause | P or Escape | Start | Pause button |
| Full screen or window | F11 | | |

The game only shows the controls of the device you play on: keys and gamepad on a computer, and touch controls on a phone or tablet.

**Gamepad on a phone.** Connect it by Bluetooth or USB. The touch controls disappear, and the hints and the autopilot show a gamepad. The touch controls come back if you disconnect it, or if you hold a finger on the screen for a second. Move the stick to hide them again.

Press H to hide the list of keys during a flight. The menus work with the mouse, the arrow keys with Enter and Escape, a gamepad or your fingers.

## How it works

- **Physics.** The flight model runs at a fixed 120 steps per second in SI units, so the frame rate does not change how an aircraft flies. It computes lift, stall, induced and wave drag, ground effect, thinner air with altitude, flaps and landing gear. Helicopters have rotor torque, and they lose lift if they sink into their own downwash.
- **Terrain.** Each map is a grid of 512 x 512 cells of 40 m, filled by noise formulas. The drawing, the collisions and the charts use the same heights. Distant pieces of terrain are drawn with fewer triangles, in four levels of detail. Each vertex slides from one level to the next, so the ground never jumps.
- **Drawing.** One set of shaders works in OpenGL 2.1 and in OpenGL ES 2.0. The glass of the cockpits is see-through, with the crew, the seats and the instruments behind it. Trees, houses and rings grow in from the distance instead of appearing at once. Medium, High and Ultra use a shadow map. Low draws a simple shadow under the aircraft.
- **Autopilot.** While a mission loads, a second thread flies it up to six times in different ways until one wins the gold medal without a penalty. The flight that you watch repeats that one. The autopilot sees where the aircraft will be when its hands move, like a pilot who thinks ahead.
- **Response.** Each frame waits as long as it can before it reads the controls, so the image answers to what you are doing now. The flight pauses if you go to another window.
- **Loading.** A second thread builds the aircraft and the terrain while the screen keeps moving.
- **Sound.** The code computes engines, wind, effects and songs sample by sample at 44.1 kHz. There are no recordings.
- **Letters.** The typeface is a list of pen strokes. The game turns it into a distance field at startup, so the text stays sharp at any size.
- **Models.** The code builds each aircraft from cross-sections, wings and tubes, and paints it as it goes. Each one has the parts of the real aircraft, such as rivets, hatches, vents, antennas, trim tabs and wheel wells. The lettering uses the typeface of the game. An aircraft has between 19,000 and 38,000 triangles.
- **Pieces.** The hangar has no second set of models. It builds the same aircraft, sorts its triangles into pieces with a table of rules, and adds the frames, the ribs and the machines inside.
- **Saves.** The settings are in `gabriel.save`, and each mission has its own file of times in the `scores` folder. The game writes a new file, keeps the previous one, and only then replaces it. Each file has a checksum. If the last save is damaged, the game goes back to the one before.

## Architecture

```text
src/, include/
  main.c, app.c                    start, screens, menus and the game loop
  aircraft.c, levels.c             data of the aircraft and the list of missions
  flight.c, mission.c, world.c     physics, rules, terrain heights and objects
  render.c, shaders.c              scene, light and shadows
  terrain.c, trees.c, scenery.c    ground, trees, buildings and ships
  fastmesh.c                       compact meshes that go to the graphics card once
  aircraft_models.c, meshbuild.c   the eight aircraft and the tools that build them
  hangar.c                         the hangar: its stage, its camera and its three views
  kit.c, kit_data.c, machinery.c   the pieces of each aircraft, their stories and what the skin hides
  studio.c                         the logo of the studio, before the title screen
  autopilot.c, demo.c              the autopilot, and the controls that it shows
  target.c                         the image of the scene, its resolution and the transitions
  pace.c, worker.c                 when each frame starts, and work beside the game
  effects.c, cameras.c             clouds, smoke, rain and the three cameras
  hud.c, chart.c, touch.c          instruments, mission charts and touch controls
  canvas.c, widgets.c, icon.c      letters, shapes, buttons and the window icon
  audio.c, music.c                 sound effects and songs
  options.c                        frame rates, resolutions and the choice of Balanced
  input.c, profile.c               controls, settings, times and saves
  platform.c, core.c               differences between systems, math and noise
levels/                            one file for each mission, and the guide to add more
android/                           native.c, sound.c, manifest, icons and build script
linux/                             build script for Linux from Windows
tests/                             tests
brand/                             logo, its proposals and screenshots
.github/                           checks, releases, templates and the social preview
vendor/skills/                     writing and interface rules for coding assistants
```

`flight.c`, `mission.c` and `world.c` never draw or read the keyboard. The tests run them without a window.

## Build

The game needs [raylib 5.5](https://github.com/raysan5/raylib/releases) and nothing else. On Windows the raylib installer also brings the compiler, in `C:\raylib\w64devkit\bin`. On Linux install a C compiler, `make` and the X11 development headers, and then run `make deps`.

```sh
make            # The game for this computer
make run        # Builds the game and starts it
make test       # Runs the tests
make fly LEVEL=canyon-run   # The autopilot flies one mission and shows its times
make android    # dist/GABRIEL.apk
make linux      # dist/GABRIEL.x86_64, from Windows
make linux-arm  # dist/GABRIEL.aarch64, from Windows
make release    # The four files
```

- `make android` needs the Android SDK with platform 35, the NDK and a JDK. It does not use Gradle or Android Studio.
- `make linux` and `make linux-arm` build on Windows. The first one downloads the Zig compiler and the X11 headers the first time, about 100 MB.
- Every build uses strict warnings and treats them as errors. raylib builds without warnings too.

### Tests

`make test` checks the physics, the saves, the key repeat, the controls of each device, the touch controls, the models, the pieces of the hangar, the texts and the sound. Then an autopilot flies every mission with every aircraft that it accepts, and must win each one. The perfect flight must also win the gold medal of every mission with a keyboard, a gamepad and a touch screen, and with movements that a person can repeat. The tests keep their saves in `build/`, away from yours.

### Signing the APK

The first Android build makes a signing key in `android/signing/`, which Git ignores. **Keep a copy of that folder and never publish it.** Phones only accept updates signed with the same key.

### GitHub Actions

- **Checks.** Each push and pull request checks the rules of the repository, runs the tests on Windows and Linux, and builds the four files.
- **Releases.** A tag such as `v2.0.0` builds the four files and prepares a draft release with their checksums. The tag must match the version in `android/AndroidManifest.xml`. You review the draft and publish it.
- **Secrets.** A release needs `KEYSTORE_BASE64` and `KEYSTORE_PASSWORD`, which hold the signing key and its password.
- **Dependabot.** Its limit of pull requests is 0, so it creates no branches for version updates.

### Coding assistants

[AI.md](AI.md) holds the shared rules of the repository. `AGENTS.md`, `CLAUDE.md` and `GEMINI.md` load it for each tool. The skills in `vendor/skills` are Git submodules, and the game builds without them. Download them with:

```sh
git submodule update --init --depth 1
```

## Zoriox Entertainment

Zoriox Entertainment is the fictional studio that makes the game. Its name joins Zeus, Orion and an X. The logo stays on the screen for almost three seconds while the game loads. It is a Z with the bolt of Zeus as its diagonal, and the belt of Orion crosses it as an X. The file is [brand/zoriox.svg](brand/zoriox.svg), and [the sheet of proposals](brand/proposals/zoriox-logo-proposals.png) shows the other six.

## Roadmap

[ROADMAP.md](ROADMAP.md) lists what is done and what is missing.

## License

Copyright (c) 2026 BFG508. GABRIEL uses the [MIT license](LICENSE). You may use, change and share it, also in commercial projects, if you keep the copyright notice.

| Component | License |
|:---|:---|
| [raylib](https://github.com/raysan5/raylib) by Ramon Santamaria and contributors | [zlib](licenses/raylib.txt) |

The aircraft names belong to their owners. This project has no connection with them.
