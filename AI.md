# Common guide for AI assistants

This document collects the shared instructions for **GABRIEL**, a flight game in C with raylib for Windows, Linux, macOS, Android and web browsers. Read it in full before you change the repository. The entry points are [AGENTS.md](AGENTS.md), [CLAUDE.md](CLAUDE.md) and [GEMINI.md](GEMINI.md).

## Context and scope

- Resolve every path from the repository root, even if the task starts in a subfolder.
- Check which tools, network access and permissions the session has. Do not assume them.
- Never claim that you read a file or ran a command when you did not.
- The owner's explicit instructions win over this guide. The guide never widens your permissions.

## Where things are

| Area | Place |
|:---|:---|
| Screens, menus and the game loop | `src/app.c`, with the controls of `src/widgets.c` and the text and shapes of `src/canvas.c` |
| Flight display, touch controls, mission charts | `src/hud.c`, `src/touch.c`, `src/chart.c` |
| Hangar: its screen, the pieces and their stories, what the skin hides | `src/hangar.c`, `src/kit.c`, `src/kit_data.c`, `src/kit_jets.c`, `src/kit_giants.c`, `src/kit_classics.c`, `src/machinery.c` |
| Logo of the studio before the title | `src/studio.c` |
| Data of the aircraft | `src/aircraft.c` |
| Shapes of the aircraft, with the parts that several share | `src/aircraft_models.c`, `src/jets.c`, `src/giants.c`, `src/classics.c`, `src/airframe.c` |
| Missions, one file each, and the guide to add more | `levels/`, listed in `levels/all.h` and read by `src/levels.c` |
| Formulas of the air, the engines and the rotors, without any state | `src/physics.c` |
| Physics, mission rules, terrain and objects | `src/flight.c`, `src/mission.c`, `src/world.c` |
| Autopilot, and the controls that it shows | `src/autopilot.c`, `src/demo.c` |
| Drawing: scene, shaders, models, effects | `src/render.c`, `src/shaders.c`, `src/scenery.c`, `src/terrain.c`, `src/trees.c`, `src/fastmesh.c`, `src/effects.c` |
| Resolution of the scene, transitions, timing of each frame, work beside the game | `src/target.c`, `src/pace.c`, `src/worker.c` |
| Sound and music | `src/audio.c`, `src/music.c` |
| Settings, times and saves | `src/profile.c` |
| Frame rates, resolutions and the choice of Balanced | `src/options.c` |
| What each system does differently | `src/platform.c`, `android/native.c`, `android/sound.c`, and for browsers `web/native.c`, `web/sound.c`, `web/worker.c` and `web/browser.js` |
| Page around the game, and its copy for no connection | `web/page.html`, `web/offline.js`, `web/app.webmanifest` |
| Number of the version, for every build | `VERSION` |
| Builds | `Makefile`, `android/build.sh`, `linux/build.sh`, `macos/build.sh`, `web/build.sh` |
| Tests | `tests/` |
| Logo, its proposals and screenshots | `brand/` |
| Workflows, templates, Dependabot and social preview | `.github/` |
| How to play and build | [README.md](README.md) |

## Language

- Talk to the owner in Spanish from Spain, unless they ask for another language.
- Write everything in the repository in English: code, comments, file names, documentation, commits and the text of the game.
- Write the texts of the game in Title Case, also the full sentences, except for the descriptions of the aircraft and of their pieces: `summary` in `src/aircraft.c` and `story` in the `src/kit_*.c` files. Those are normal prose, with capital letters only at the start of a sentence and in names. In Title Case, keep these words in lowercase unless they start or end a sentence: a, an, the, and, but, or, nor, as, at, by, for, in, of, on, to. A unit after a number keeps its own letters, such as 900 km/h. `make test` checks the data of the missions, the aircraft and the pieces of the hangar.

## Anti-slop skills

They are Git submodules in `submodules/skills`. Read the one that applies before you start. On the computer of the owner, Claude Code also finds them in `.claude/skills`, as `unslop-writing`, `unslop-anything` and `unslop-ui`. Git ignores that folder.

| When | Skill |
|:---|:---|
| Writing prose or on-screen text | `submodules/skills/cursor-plugins/pstack/skills/unslop/SKILL.md` |
| Reviewing how the screens look and behave | `submodules/skills/unslop-anything/skills/unslop-anything/SKILL.md` |
| Designing or reworking the interface | `submodules/skills/unslop-ui/skills/unslop/SKILL.md` |

If the folders are empty, run `git submodule update --init --depth 1`. Read what changed in a skill before you commit a newer version of it, because assistants follow it.

## Optional interface skills

Use these guides when they fit the task. Follow this project's language,
visual identity and platform conventions.

- For labels, instructions and error messages, read
  `submodules/skills/taste-skill/skills/taste-copywriting/SKILL.md`.
- For interaction feedback, spacing and motion, read
  `submodules/skills/make-interfaces-feel-better/skills/make-interfaces-feel-better/SKILL.md`.
- For web layouts, typography and visual hierarchy, read
  `submodules/skills/demolab/skills/gemini-frontend-design/SKILL.md`.

Fetch the pinned guides with `git submodule update --init --depth 1 -- submodules/skills`.

## Look of the game

The look of GABRIEL wins over any default in a skill.

- Blue is the base. The colors are in `src/canvas.c`.
- Amber marks the one main action of a screen. Gold, silver and bronze belong to the medals, and gold also marks the next target in flight.
- The SR-71 Blackbird represents the game: `COVER_AIRCRAFT` on the title screen, and also in the social preview.
- The signature is the course line with waypoints, on the title screen and on the charts.
- Capital letters are only for the cockpit placards, such as GEAR and FLAPS, because real aircraft use them, and for the two names, GABRIEL and the logo of the studio.
- The logo of Zoriox Entertainment always appears before the title screen, for two seconds at least. It has its own night blue, and `src/studio.c` repeats the shapes of `brand/zoriox.svg`, so change them together. In a browser nothing appears before it either: `web/page.html` moves it with the times of `DrawStudio()`, and keeps it over the canvas until the title is ready.
- The title screen shows below GABRIEL what the name means: General Aviation & Basic Raylib Interactive Engine Layer.
- A phone never shows the keys of a computer, and a computer never shows the touch controls. A gamepad may appear on both, and on a phone it replaces the touch controls. `src/input.c` decides it.
- The aircraft always follow the order of `AircraftId` in `include/aircraft.h`: by family, and inside each one from the lightest to the heaviest, with the Cessna first because it is the one to learn with. The lists, the README and the pictures use it too. `make test` checks it.
- An aircraft never carries the word GABRIEL. It has the markings and the details of the real one, except for the fins of the Hindenburg. There are two editions: `GABRIEL` leaves them without a flag, and `GABRIEL-Historical`, built with `GABRIEL_HISTORICAL`, shows the swastikas of 1936 only as history, with a setting that hides them. The page on GitHub is the usual one, because every country sees it, and the historical one for browsers is only a file to download. The usual one does not contain the emblem and does not show the setting. Pictures of the repository use the first one.
- A row or a button is taller on a touch screen. Use `GetRowHeight()`.

## Repository

- Run `git status --short` before you edit. Keep changes that are not yours.
- Commit, push, or move branches only when the owner asks.
- Name a mission file with its place and its key, `NN_key.h`, such as `17_canyon-run.h`. If its place in `levels/all.h` changes, rename it. `.github/checks.sh` checks it.
- `android/signing/` holds the key of the APK. Never open, print, copy or publish what is inside. Only `android/build.sh` reads it.
- Never commit `dist/`, `build/`, `third_party/`, or paths and personal data from someone's computer.
- Keep the folders flat, except for the two of `brand/proposals/`, and put every test in `tests/`.
- Write files with LF.

## Rules for the code

- Use C99 and raylib 6.2. Use another language only where a system leaves no choice.
- The logo is `brand/logo.svg`. `brand/gabriel.ico`, `brand/gabriel.icns`, `src/icon.c` and the icons in `android/res/` repeat its shapes, so change them together. Keep every file of `brand/proposals/`. It has one folder for each logo, `gabriel/` and `zoriox/`. The names say the round and the option, such as `gabriel/5-3-closed-helmet.svg`, so they sort in the order in which they were tried. Option 0 is the sheet with the whole round. The chosen ones are that one and `zoriox/1-2-bolt-and-belt.svg`.
- Add no external assets. The code makes every model, map, sound, song and letter. The models stay in C, not in files such as `.obj` or `.glb`.
- Keep an aircraft under 40,000 triangles, because phones draw it too. In the hangar, the pieces of one aircraft may reach 130,000. `make test` checks both.
- If you change the shape of an aircraft, look at its pieces in the hangar. The rules of the `src/kit_*.c` files sort the triangles by their kind and their place.
- Keep zero warnings with GCC and with Clang. The builds treat them as errors. Never silence one to make it pass. The only exceptions are for raylib: `-Wno-unused-result` on Linux and `-Wno-deprecated-declarations` on macOS.
- Include every header that a file needs. Linux and Android do not bring the ones that Windows adds by accident.
- The builds of every system compile every file in `src/`. A new file needs no other change.
- The physics uses SI units and a fixed step of 1/120 s. One unit of the world is one meter. North is -Z.
- raylib is compiled with `SUPPORT_CUSTOM_FRAME_CONTROL`. Only `src/pace.c` reads the events and swaps the screen. In a browser, `web/native.c` takes the place of `rcore.c`, and `web/sound.c` the place of `raudio.c`.
- `src/canvas.c` groups the whole interface. Call `FlushCanvas()` before drawing anything else on top of it.
- Change screens with `OpenScreen()` or `AskFor()`. The change happens at the end of the frame, with its transition.
- Work of more than a few milliseconds goes in `src/worker.c`, or in small pieces with `AnswerSystem()` between them. Android closes a game that does not answer for five seconds.
- A browser has one thread, and there the work of `src/worker.c` stops at each `ShareTurn()`. Call it inside every loop of that work that lasts more than a few milliseconds, but never while something is half changed that the screen uses. No pointer to a function may lead to it, because `web/build.sh` tells Emscripten so.
- The shaders must work in OpenGL 2.1 and in OpenGL ES 2.0. Both use the same source, and `SHADER_VERSION` in `include/shaders.h` is the only difference.
- Every screen must work with a mouse, a keyboard, a gamepad and a finger, in windows from 480 x 270, also tall and very wide ones, and on phones with a notch.

## What must not change

- The `key` of a mission in `levels/` and of an aircraft in `src/aircraft.c`. The saved times use them, and the first one also names a file.
- The first line of every save, `GABRIEL 2`, unless the game still reads the earlier format.
- The names of the saves in a browser, `GABRIEL/` and the path of the file, and the address of the page. The browser keeps the times by address.
- One file for the settings, `gabriel.save`, and one file of times for each mission, `scores/<key>.save`. The game still reads the times that earlier versions kept in the first one.
- The order of a save: write the new file, keep the previous one as `.old`, and then replace it.
- The package `com.bfg508.gabriel` and the signing key. Android would install a second game without the times of the player.

## Checks

Before you finish a change in the code, run these and confirm zero errors, warnings and failures:

```bash
make test
make release
make web
bash .github/checks.sh
git diff --check
```

- On Windows, run `C:/raylib/w64devkit/bin/make` if `make` is not in the path.
- `make test` keeps its saves in `build/test-data`. A test must never touch the saves of the player.
- A test for a bug must fail with the code before the fix.
- If you change a mission, the physics or a control, the autopilot must still finish every mission without a penalty, with every aircraft that it accepts and with each device, and win the gold medal with the recommended one. `make fly LEVEL=key` tries one. Its hands must stay within the limits of a person, which are at the top of `include/demo.h`.
- If you change a screen, look at it in a wide window, a small one, a tall one and a phone shape.
- Say what you did not check. The owner has played on a real phone. The web page has run in Chrome, Edge and Firefox on Windows. The owner also tested the standalone HTML on a phone. The Web workflow checks startup in Safari on macOS. A real gamepad, tilt controls and hardware graphics on Linux and macOS still need hands-on testing.

## Maintaining this guide

Change the shared rules here and keep the entry files short. If a build step or a control changes, update [README.md](README.md) too.
