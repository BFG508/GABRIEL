<p><img src=".github/assets/social-preview.png" alt="GABRIEL, General Aviation &amp; Basic Raylib Interactive Engine Layer: a flight game in C and Raylib. An SR-71 Blackbird with its afterburners on flies toward a gold ring in front of an island" width="100%"></p>

# GABRIEL

**G**eneral **A**viation & **B**asic **R**aylib **I**nteractive **E**ngine **L**ayer

GABRIEL is a flight game for Windows, Linux, macOS, Android and web browsers, written in C with [raylib](https://github.com/raysan5/raylib). You fly 21 aircraft through 75 missions, with a keyboard, a gamepad or a touch screen.

**[Play in the browser](https://bfg508.github.io/GABRIEL/)**, or [download it](#install).

**The game uses no external assets.** Its own C code makes every model, map, texture, sound, song and letter. Each system gets one file of less than 3 MB, with the whole game inside.

| | |
|:---:|:---:|
| ![An SR-71 Blackbird banks through a gold ring over the sea](brand/screenshots/blackbird.png) | ![A Spitfire banks inside a canyon at sunset](brand/screenshots/canyon.png) |
| ![A rescue helicopter approaches an aircraft carrier](brand/screenshots/carrier.png) | ![An Extra 300 dives toward a ring above a snowy airfield](brand/screenshots/mountains.png) |
| ![The mission screen, with the chart of a climb to the edge of space](brand/screenshots/missions.png) | ![The hangar, with the SR-71 Blackbird in pieces](brand/screenshots/hangar.png) |

## What it does

| Area | Contents |
|:---|:---|
| Flight | Airplanes, helicopters and an airship, each in an assisted and a realistic model |
| Missions | Races, landings, short takeoffs, rescues, deliveries, flights below the radar, formation flights and a climb to 23 km, in three pages of 25 |
| Maps | A green valley, an island chain, a desert canyon and a snowy mountain range, each 20 km wide |
| Weather and light | Noon, morning, sunset, night, storm and snowfall, with wind, gusts and turbulence |
| Times | Gold, silver and bronze medals, the ten best times of each mission for each flight model, and your best time with each aircraft |
| Cameras | Chase, far and cockpit, all with free look |
| Sound | Engines that follow power and speed, wind, rain, warnings and five pieces of music: calm ones for the menu and the flight, two bright ones for the finish and the times, and a slow march for a lost mission |
| Hangar | Take each aircraft apart, look at its pieces from any side and read their stories, 301 in all |
| Autopilot | Flies any mission with any aircraft that it accepts, while you watch which controls it uses |
| Settings | Graphics quality, frames per second, resolution, full screen or window, reduced motion, units, volumes, interface size, sensitivity, and the size, side and opacity of the touch controls |

## Watch the autopilot

Choose a mission, then **Autopilot**, and then any aircraft that the mission accepts. The recommended one wins the gold medal. A slow one may not be in time for the gold, but it always finishes without a penalty. You touch nothing. To see another aircraft, pause the flight or wait until it ends, and choose **Change Aircraft**. The screen shows the exact controls that it uses, on the device that you play with:

| Keyboard | Gamepad |
|:---:|:---:|
| ![The autopilot turns between two rings, and a small keyboard lights up the keys that it holds](brand/screenshots/autopilot-keyboard.gif) | ![The autopilot dives into a canyon, and a drawn gamepad moves its stick and its triggers](brand/screenshots/autopilot-gamepad.gif) |

| Phone |
|:---:|
| ![The autopilot lands on a moving ship, and the stick and the throttle of the phone move by themselves](brand/screenshots/autopilot-touch.gif) |

The autopilot flies with those controls and nothing else, and its hands have the limits of a person, so you can copy the flight. It reacts in 0.2 seconds, holds each key for at least a tenth of a second, never makes a stick jump, and uses two thumbs on a phone. It uses assisted flight. Its time is not saved.

Assisted flight is something else. There you fly, and the aircraft helps you. The section [Flight models](#flight-models) explains it.

## Aircraft

![The 21 aircraft on the stage of the hangar, from the Cessna 172 to the LZ 129 Hindenburg](brand/screenshots/aircraft.png)

| Family | Aircraft | Type | Mass | Top speed | What to expect |
|:---|:---|:---|---:|---:|:---|
| Light airplanes | Cessna 172 | Trainer | 1,000 kg | 234 km/h | Slow and stable. Start here |
| | Extra 300 | Aerobatics | 870 kg | 346 km/h | Rolls at 330° per second |
| Classic fighters | Fokker Dr.I | Triplane of 1917 | 586 kg | 184 km/h | The tightest turns, and an open cockpit |
| | Spitfire | Classic fighter | 3,000 kg | 630 km/h | Fast, and still turns well |
| Jet fighters | F-16 | Jet fighter | 11,500 kg | 2,034 km/h | More thrust than weight |
| | Eurofighter Typhoon | Agile fighter | 14,500 kg | 2,009 km/h | Climbs and turns better than any other |
| | F-14 Tomcat | Carrier fighter | 25,000 kg | 2,034 km/h | Its wings sweep back as it goes faster |
| | Su-47 Berkut | Experimental fighter | 25,700 kg | 1,865 km/h | Its wings point forward, and it still turns when others stall |
| Strategic jets | SR-71 Blackbird | Extreme speed | 42,000 kg | 3,240 km/h | Needs the most room to turn |
| | B-2 Spirit | Stealth bomber | 100,000 kg | 1,008 km/h | A wing without a tail. Smooth, and in no hurry |
| Civil jets | Dassault Falcon 900 | Business jet | 18,000 kg | 925 km/h | Three engines, and the lightest hand of the civil jets |
| | Airbus A320 | Airliner | 60,000 kg | 900 km/h | Answers slowly, so plan each turn early |
| | Concorde | Supersonic airliner | 111,000 kg | 2,160 km/h | Its nose goes down so that you see the runway |
| | Tupolev Tu-144 | Supersonic airliner | 125,000 kg | 2,196 km/h | Flew before Concorde. Small wings open behind the cockpit to land |
| | BelugaXL | Cargo aircraft | 160,000 kg | 846 km/h | Carries the wings of other airliners |
| | Boeing 747 | Airliner | 270,000 kg | 954 km/h | Heavy. Begin to slow down long before the runway |
| | Antonov An-225 | The largest airplane | 400,000 kg | 846 km/h | Six engines and very slow turns |
| Helicopters | H145 | Rescue helicopter | 3,500 kg | 252 km/h | The steadiest one in a hover |
| | AH-64 Apache | Attack helicopter | 7,500 kg | 288 km/h | The quickest helicopter to answer |
| | Mil Mi-26 | Heavy helicopter | 38,000 kg | 288 km/h | Lifts containers and puts out fires |
| Airships | LZ 129 Hindenburg | Airship of 1936 | 215,000 kg | 137 km/h | It floats without speed, and turns when it wants |

These are the numbers that the game uses. The top speed is for level flight at the height that suits each aircraft best, and `make test` checks it. Each mission lists which aircraft it accepts. When you choose one, the list shows your medal and your best time with each of them in that mission. **Best Times**, on the mission screen, opens the table of a mission without flying it.

Every aircraft has the markings of a real one. The Hindenburg flew for Germany in 1936 and 1937 with a swastika on its fins. The usual edition of the game leaves it out. The [historical edition](#install) has both airships: it shows the real one as history, and if you turn off **Historical Models** in **Settings**, you see the one without a flag. The story in the hangar says what happened.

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
| 26 to 50 | One job for each new aircraft: the Red Baron among his rings, coffee at Mach 2, a landing on the river, a mast for an airship |
| 51 to 74 | The same jobs with less room, worse weather or an aircraft that does not want to: a jet from a ship to another, six fires, a strip in the bush |
| 75, Gabriel's Legend | Off a ship, past the speed of sound, up to 6,000 m and home |

The mission screen has three pages. Change them with the tabs, the wheel, Q and E, the bumpers of a gamepad or a swipe.

Before each mission you see a chart, drawn from the same terrain that you fly over.

Each mission is one small file in `levels/`, and its name starts with its number, such as `17_canyon-run.h`. To add your own, copy one, change it and add its name to a list. The [mission guide](levels/README.md) explains every field and has a complete example.

## Install

| System | Usual edition | Historical edition | Steps |
|:---|:---|:---|:---|
| Windows | `GABRIEL.exe` | `GABRIEL-Historical.exe` | Double-click it. There is nothing to install |
| Linux on a PC | `GABRIEL.x86_64` | `GABRIEL-Historical.x86_64` | Run `chmod +x` with the name of the file once, then open it |
| Linux on ARM, such as a Raspberry Pi | `GABRIEL.aarch64` | `GABRIEL-Historical.aarch64` | The same |
| macOS | `GABRIEL.dmg` | `GABRIEL-Historical.dmg` | Open it, drag the game to Applications and [allow it once](#the-first-time-on-a-mac) |
| Android | `GABRIEL.apk` | `GABRIEL-Historical.apk` | Open it on the device and allow the installation |
| Web browser on a computer | `GABRIEL.html` | `GABRIEL-Historical.html` | Double-click it. It works without the Internet |

Download one file from [Releases](https://github.com/BFG508/GABRIEL/releases), or [build it](#build) yourself.

The two editions are the same game and share your times. Only the fins of the Hindenburg change: the historical one shows the swastikas of the real airship, and has a setting to hide them. Some countries, such as Germany and Austria, restrict that symbol. If you are not sure, take the usual edition. A phone has one or the other, because each one replaces the one before.

### In the browser

[bfg508.github.io/GABRIEL](https://bfg508.github.io/GABRIEL/) has the usual edition, and there is nothing to install. The browser keeps the page after the first visit, so it also opens without the Internet. The menu of the browser can add it to your apps or to the home screen of a phone.

`GABRIEL.html` and `GABRIEL-Historical.html` are the two editions in one file of 1.6 MB each, for a computer without a connection or a USB drive.

- **Times.** Each browser keeps its own settings and times, and does not share them with the installed game. If you clear the data of the page, you delete them. The page and the files keep theirs apart too.
- **Speed.** The installed game is faster. A page has one thread, so a mission or an autopilot flight takes longer to load.
- **Sound.** Browsers keep a page silent until you press a key, click or touch it.

### The first time on a Mac

Apple only trusts programs from its paid developer accounts, and this game has none. macOS stops it the first time you open it. Go to **System Settings**, **Privacy & Security**, and choose **Open Anyway** next to the name of the game. It opens normally from then on.

## Compatibility

| | Windows | Linux | macOS | Android | Browser |
|:---|:---|:---|:---|:---|:---|
| System | 64-bit | 64-bit, glibc 2.17 or later, X11 or XWayland | macOS 11 or later | Android 5.0 or later | Any with a browser of the last few years |
| Processor | x86-64 | x86-64 or ARM64 | Apple or Intel | `arm64-v8a`, `armeabi-v7a`, `x86_64` and `x86` | Any |
| Graphics | OpenGL 2.1 | OpenGL 2.1 | OpenGL 2.1 | OpenGL ES 2.0 | WebGL 2 |
| Settings and times | `%APPDATA%\GABRIEL` | `~/.local/share/GABRIEL` | `~/Library/Application Support/GABRIEL` | Private storage of the app | Local storage of the page |

The interface fits windows from 480 x 270, tall windows, ultrawide monitors, tablets, and phones with a notch. If the graphics driver or the browser is too old, a message says so.

### Graphics and speed

| Setting | Options | At the start |
|:---|:---|:---|
| Quality | Balanced, Low, Medium, High, Ultra | Balanced |
| Frames per Second | Match Screen, or a limit from 30 to 1000. A phone offers up to what its screen can show | Match Screen |
| Resolution | The native one of the screen, or fewer lines down to 360 | Native |
| Full Screen | On or off. F11 also changes it, but macOS keeps that key to show the desktop | On. Off in a browser |
| Window Size | Two thirds of the screen, or a fixed size. A browser does not have this one | Two thirds |

- **Balanced.** The first time on each device, the game draws its title scene and measures how long it takes. It starts with Low and goes up while there is time left for a flight. It measures again if the graphics card, the size of the screen or its frequency change.
- **During a flight.** If the frame rate drops, Balanced first lowers the resolution of the scene and then the quality. The interface always keeps the native resolution. The quality goes up again between flights. A browser does not say how long the graphics card works, so there the game counts the images that arrive late.
- **1000 frames per second.** This is the frequency of the fastest monitors announced so far. Above the frequency of the screen, the game stops waiting for it.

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

- **Physics.** The flight model runs at a fixed 120 steps per second in SI units, so the frame rate does not change how an aircraft flies. Each aircraft is a rigid body with its own mass and moments of inertia, and the air turns it through its wings, tail and rudder. The air follows the International Standard Atmosphere up to 32 km. Lift and drag change with the Mach number, the flaps, the landing gear and the distance to the ground. A jet loses thrust with height and gains it with speed. A propeller pulls less the faster it goes, and a piston engine needs dense air. A rotor obeys the momentum theory: it needs less power in forward flight, gains lift near the ground, loses it in its own downwash, and keeps turning without the engine while the helicopter goes down. The Hindenburg floats, and also moves the air around it. The formulas are in `src/physics.c`, and the tests compare them with published tables. The game simplifies the rest: the mass does not change with the fuel, and the wings do not bend.
- **Terrain.** Each map is a grid of 512 x 512 cells of 40 m, filled by noise formulas. The drawing, the collisions and the charts use the same heights. Distant pieces of terrain are drawn with fewer triangles, in four levels of detail. Each vertex slides from one level to the next, so the ground never jumps.
- **Drawing.** One set of shaders works in OpenGL 2.1 and in OpenGL ES 2.0. The glass of the cockpits is see-through, with the crew, the seats and the instruments behind it. Trees, houses and rings grow in from the distance instead of appearing at once. Medium, High and Ultra use a shadow map. Low draws a simple shadow under the aircraft.
- **Autopilot.** While a mission loads, a second thread flies it in up to twelve ways until one wins the gold medal without a penalty. The first six look for speed, and the others are slower and more careful. If none wins the gold, you watch the fastest one without a penalty. The autopilot sees where the aircraft will be when its hands move, like a pilot who thinks ahead.
- **Response.** Each frame waits as long as it can before it reads the controls, so the image answers to what you are doing now. The flight pauses if you go to another window.
- **Loading.** A second thread builds the aircraft and the terrain while the screen keeps moving.
- **Browser.** The same C code runs in a browser as WebAssembly. The section [Emscripten](#emscripten) explains how.
- **Sound.** The code computes engines, wind, effects and songs sample by sample at 44.1 kHz. There are no recordings.
- **Letters.** The typeface is a list of pen strokes. The game turns it into a distance field at startup, so the text stays sharp at any size.
- **Models.** The code builds each aircraft from cross-sections, wings and tubes, and paints it as it goes. Each one has the parts of the real aircraft, such as rivets, hatches, vents, antennas, trim tabs and wheel wells. The lettering uses the typeface of the game. An aircraft has between 18,000 and 40,000 triangles.
- **Pieces.** The hangar has no second set of models. It builds the same aircraft, sorts its triangles into pieces with a table of rules, and adds the frames, the ribs and the machines inside.
- **Saves.** The settings are in `gabriel.save`, and each mission has its own file in the `scores` folder, with its ten best times and the best one of each aircraft. The game writes a new file, keeps the previous one, and only then replaces it. Each file has a checksum. If the last save is damaged, the game goes back to the one before.

## Architecture

```text
GABRIEL/
├── src/                 the game, one C file for each part
├── include/             the headers of those files
├── levels/              one file for each mission, and the guide to add more
├── tests/               the tests, which also fly every mission
├── android/             what only Android needs
│   ├── res/             icons, colors and styles
│   ├── native.c         start, screen, sensors and vibration
│   ├── sound.c          output of the sound
│   └── build.sh         makes the two .apk files
├── linux/
│   └── build.sh         makes the files for Linux from Windows
├── web/                 what only browsers need
│   ├── page.html        the page around the game
│   ├── browser.js       events, sound, sensors and saves of the browser
│   ├── native.c         window, controls and system, instead of the ones of raylib
│   ├── sound.c          output of the sound
│   ├── worker.c         the second thread, inside the only one that a page has
│   ├── offline.js       keeps the page in the browser
│   ├── app.webmanifest  what a phone reads to add it to its home screen
│   └── build.sh         makes GABRIEL.html and the page of GitHub
├── macos/
│   ├── Info.plist       what macOS reads about the game
│   └── build.sh         makes the two .dmg files
├── brand/               logo and icons
│   ├── proposals/       every logo that was proposed for GABRIEL and for Zoriox
│   └── screenshots/     pictures of this page
├── licenses/            licenses of raylib and Emscripten
├── submodules/              Git submodules
│   ├── raylib/          raylib 6.2
│   └── skills/          writing and interface rules for coding assistants
├── .github/             checks, releases, templates and the social preview
├── AI.md                rules of the repository for coding assistants
├── Makefile             every build and the tests
└── VERSION              number of the version
```

The builds write to `build/` and `dist/`, which Git ignores.

### Files in `src/`

| Area | Files | What they do |
|:---|:---|:---|
| Game | `main.c`, `app.c`, `studio.c` | Start, logo of the studio, screens and the game loop |
| Simulation | `flight.c`, `mission.c`, `world.c` | Physics, rules of the missions, terrain heights and objects |
| Data | `aircraft.c`, `levels.c` | Numbers of each aircraft and the list of missions |
| Autopilot | `autopilot.c`, `demo.c` | How it flies, and the controls that it shows |
| Scene | `render.c`, `shaders.c`, `cameras.c`, `effects.c` | Light, shadows, the three cameras, clouds, smoke and rain |
| Landscape | `terrain.c`, `trees.c`, `scenery.c`, `fastmesh.c` | Ground, trees, buildings and ships |
| Aircraft | `aircraft_models.c`, `jets.c`, `giants.c`, `classics.c`, `airframe.c`, `meshbuild.c` | Shape and paint of each aircraft, and the tools that build them |
| Hangar | `hangar.c`, `kit.c`, `kit_data.c`, `kit_jets.c`, `kit_giants.c`, `kit_classics.c`, `machinery.c` | The stage, the pieces with their stories, and what the skin hides |
| Interface | `canvas.c`, `widgets.c`, `hud.c`, `chart.c`, `icon.c` | Letters, buttons, instruments, mission charts and the window icon |
| Controls | `input.c`, `touch.c` | Keyboard, gamepad, touch screen and tilt |
| Sound | `audio.c`, `music.c` | Engines, effects and songs |
| Player | `profile.c`, `options.c` | Settings, times and saves, and the choice of Balanced |
| System | `platform.c`, `pace.c`, `target.c`, `worker.c`, `core.c` | Differences between systems, timing of each frame, resolution, work on a second thread, math and noise |

The files of the simulation never draw or read the keyboard, so the tests run them without a window.

## Build

The game needs [raylib 6.2](https://github.com/raysan5/raylib/releases) and nothing else. It is a Git submodule in `submodules/raylib`. Run `make deps` (or clone with `--recurse-submodules`) to download it. On Windows the raylib installer also brings the compiler, in `C:\raylib\w64devkit\bin`. On Linux install a C compiler, `make` and the X11 development headers. On a Mac run `xcode-select --install`.

```sh
make            # The two editions of the game for this computer
make run        # Builds the game and starts it
make test       # Runs the tests
make fly LEVEL=canyon-run   # The autopilot flies one mission and shows its times
make android    # The two for Android, .apk
make linux      # The two for Linux, .x86_64, from Windows
make linux-arm  # The two for Linux on ARM, .aarch64, from Windows
make web        # The two for browsers, .html
make release    # The files for Windows, Linux and Android, in dist/
```

- `make android` needs the Android SDK with platform 35, the NDK and a JDK. It does not use Gradle or Android Studio.
- `make linux` and `make linux-arm` build on Windows. The first one downloads the Zig compiler and the X11 headers the first time, about 100 MB.
- `make web` works on Windows and Linux. It needs Python 3.8 or later and Node.js. It downloads [Emscripten](#emscripten) the first time.
- The files for macOS need a Mac, where `make` builds them. Each one works with Apple and with Intel processors.
- Every build uses strict warnings and treats them as errors. raylib builds without warnings too.

### Emscripten

A browser does not run C. [Emscripten](https://emscripten.org) is a compiler, based on Clang, that turns the C code of the game and of raylib into [WebAssembly](https://webassembly.org), a format that every current browser runs at almost the speed of a normal program. You only need it to build the game for browsers. Whoever plays installs nothing.

`make web` runs `web/build.sh`, which does this:

1. The first time, it downloads Emscripten 4.0.23 into `third_party/web/`, which Git ignores, and checks its SHA-256. The download is 360 MB on Linux and 640 MB on Windows, and it takes about 2 GB on the disk. Nothing else on the computer changes, and you can delete the folder at any time.
2. It compiles the same `src/` as the other systems, with the same strict warnings, and the files in `web/`.
3. It puts the WebAssembly, the JavaScript and the page together in `dist/GABRIEL.html` and `dist/GABRIEL-Historical.html`.
4. It writes the usual edition again in `build/web/site/`, with the files that let a browser install it and keep it. GitHub Actions publishes that folder.

A browser changes four things of the game:

| Part | On the other systems | In a browser |
|:---|:---|:---|
| Graphics | OpenGL 2.1 or OpenGL ES 2.0 | WebGL 2, with the same shaders |
| Window, controls and sound | raylib | `web/native.c`, `web/sound.c` and `web/browser.js`, which speak to the browser |
| Work beside the game | A second thread | One thread. GitHub Pages does not allow memory shared between threads, so that work has its own stack and runs for a few milliseconds in each frame |
| Saves | Files | The local storage of the browser, with the same names and the same text |

The game waits for the next image of the screen in the middle of its loop, and a page must never stop. The Asyncify option of Emscripten solves this: it saves where the game was, gives the turn to the browser and goes on later.

### Tests

`make test` checks the physics, the saves, the key repeat, the controls of each device, the touch controls, the models, the pieces of the hangar, the texts and the sound. Then an autopilot flies every mission with every aircraft that it accepts, and must win each one. The flights to watch must win too, with every one of those aircraft, with a keyboard, a gamepad and a touch screen, without a penalty and with movements that a person can repeat. The recommended aircraft must win the gold medal. The tests keep their saves in `build/`, away from yours.

### GitHub Actions

- **Checks.** Each push and pull request checks the rules of the repository, runs the tests on Windows, Linux and macOS, and builds the twelve files.
- **Web.** Each push to `main` builds the page and publishes it on GitHub Pages. A pull request builds it without publishing. In **Settings**, **Pages**, the source must be **GitHub Actions**.
- **Releases.** A tag such as `v2.1.0` builds the twelve files and prepares a draft release with their checksums and a table that explains the two editions. The tag must match the file `VERSION`, the only place where the number is written. Every build takes it from there. You review the draft and publish it.
- **Secrets.** A release needs `KEYSTORE_BASE64` and `KEYSTORE_PASSWORD`, which hold the signing key and its password.
- **Dependabot.** Its limit of pull requests is 0, so it creates no branches for version updates.

### Coding assistants

[AI.md](AI.md) holds the shared rules of the repository. `AGENTS.md`, `CLAUDE.md` and `GEMINI.md` load it for each tool. The skills in `submodules/skills` are Git submodules, and the game builds without them. Download them with:

```sh
git submodule update --init --depth 1 submodules/skills
```

## License

Copyright (c) 2026-2027 BFG508. GABRIEL uses the [MIT license](LICENSE). You may use, change and share it, also in commercial projects, if you keep the copyright notice.

| Component | License |
|:---|:---|
| [raylib](https://github.com/raysan5/raylib) by Ramon Santamaria and contributors | [zlib](licenses/raylib.txt) |
| [Emscripten](https://emscripten.org) by its authors, only in the game for browsers | [MIT](licenses/emscripten.txt) |

The aircraft names belong to their owners. This project has no connection with them.
