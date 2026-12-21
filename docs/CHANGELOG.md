# CARLA Studio - Changelog

Versioning follows [Semantic Versioning](https://semver.org/):
- **MAJOR (X.0.0)** - incompatible API changes or significant, breaking overhauls.
- **MINOR (0.Y.0)** - new functionality in a backward-compatible manner.
- **PATCH (0.0.Z)** - backward-compatible bug fixes or small tweaks.

The single source of truth for the live version is the
`CARLA_STUDIO_VERSION` value in `src/CMakeLists.txt`.
The GUI reads it via the `CARLA_STUDIO_VERSION_STRING` compile-time macro
and renders it in the top-right corner of the menu bar; hovering over that
label shows this changelog.

---

## v1.0.0

Initial public release.

### Home tab
- **Pipeline** - CARLA root, Scenario, Runtime (Local / Docker / Remote),
  Target, Weather (humanized presets - "Clear · Noon", "Soft Rain · Night", …),
  Vehicles, Pedestrians, Random seed.
- **Connectivity** - port + endpoint, inline.
- **Process Control** - per-PID CPU / Memory / GPU rows, total bars with
  threshold colouring (blue < 75 %, yellow 75-94 %, red ≥ 95 %), pretty
  process names ("Simulator (UE4)" vs "Launcher (.sh)").
- **Status row** - `Status: …` + smart `CARLA x.y.z with Unreal N` /
  `Not Configured (click to configure)` / red mismatch badge.
- **View buttons** - Driver / Chase / Cockpit / Bird Eye View; enabled once
  the simulator is running.

### Actuate tab
- 17 player slots: EGO + POV.01..POV.10 + V2X.01..V2X.06.
- Each row has an editable name field, joystick / SUMO control selector,
  and pop-out preview button.
- Two cascade chains rooted at EGO (POV chain + V2X chain): downstream rows
  unlock as the upstream slot is assigned.
- **Self Drive** group - SAE L0-L5 selector; L1+ unlock once a self-drive
  integration is configured.
- Backend row - LibCarla / Python API toggle + reconnect button.

### Sense tab
- Per-sensor configuration with Assembly / Optics / Output panels.
- Multi-instance support: when a sensor's count > 1, an Instance picker +
  per-instance Name field appear and per-instance pose is editable while
  optics stay shared across instances of a kind.
- Apply / Save / Load / YAML footer.
- Schematic view in a blueprint palette (pale-blue paper, navy strokes,
  faint dotted grid, orange mount-point accent).

### Interfaces tab
- 12-protocol grid (LIN · FlexRay · MOST · Auto Ethernet · TSN · ROS ·
  SOME/IP · gRPC · DSRC · C-V2X · XCP · CAN).
- Hover tooltips describe each protocol; status indicators colour live for
  ROS, CAN, SOME/IP, TSN.

### Health Check tab (toggleable)
- 12 probes covering CARLA root, Engine (UE4/UE5 + CARLA version),
  PythonAPI / C++ API (paired), Disk free, NVIDIA driver, ROS 2 / ROS-bridge
  (paired), Scenario Runner, Leaderboard, Autoware, Plugins, with a
  `Third Party` subsection.
- Single-line footer: `[🗑 Cleanup] [↻ Re-check]  Last checked: …  ●OK
  ●optional/not found  ●blocks launch`.

### Scenario Builder tab (toggleable)
Workflow-numbered groups:
1. **Quickstart Examples** - bundled `empty_flat.xodr`,
   `sample_osm_rural.xodr`, `scenario_town01_demo.json`.
2. **Map Browser** - list / load / reload from sim, plus shortcut to install
   more maps.
3. **OpenDRIVE Tools** - Browse, offline Validate, Import to sim
   (`GenerateOpenDriveWorld`), Export current world (`map.GetOpenDrive()`).
   OSM → XODR via `carla.Osm2Odr.convert()`.
4. **2D Map Preview** - topology + spawn-points rendered in a
   `QGraphicsView`.
5. **Scenario File** - JSON save / load / `Apply to sim` (sets weather +
   spawns vehicles via `TrySpawnActor` + autopilot, walkers via
   `WalkerAIController` from navmesh sample points).

### Logging tab (toggleable)
- Recording & Playback, Debug Visualization, Display Settings.

### Cfg menu
- `Install / Update CARLA…`, `Load Additional Maps…`, `Community Maps…`,
  `Cleanup / Uninstall…`, `Health Check…`, `Remote / SSH Settings…`,
  render / driver options.

### Installer
- Pre-flight check skips re-download when the target directory already
  contains an extracted CARLA install (Yes / Re-download / Cancel).
- On install success, prompts to append `export CARLA_ROOT=…` to
  `~/.bashrc` / `~/.zshrc` / fish config, idempotently.

### Cleanup / Uninstall
- Two-step UX: Detect → Preview (no-op) → Confirm delete.
- Detects CARLA root, soft-cleanup of `Saved/`, community-map drops,
  `carlasim/carla:*` Docker images, app caches, PythonAPI eggs/wheels.

### Plugins
- `<exe-dir>/plugins`, `../lib/carla-studio/plugins`, and
  `$CARLA_STUDIO_PLUGIN_PATH` are scanned for shared libraries that export
  `carla_studio_plugin_create` (see `Examples/QtClient` for a template).

### Distribution / packaging
- Cross-platform CMake (Qt 5 fallback when Qt 6 absent).
- Per-platform icons: Linux hicolor, macOS `.icns`, Windows `.ico`.
- `.desktop` entry + install rules on Linux; `MACOSX_BUNDLE` on macOS.

---

## v1.4.0

Vehicle import build support: full-stack build path, a hardened mesh pipeline and Blender calibration.
Backward compatible, so a minor release.

### Vehicle import and build
- Full-stack build path: `CARLA_DIR` and `UNREAL_DIR` go through CMake to a build that includes the
  Unreal Editor dependency next to the standalone Studio binary; both resolve to absolute paths.
- Robust OBJ loader (degenerate faces, negative indices, missing UV / normals), smooth normals from
  Blender exports preserved through the import pipeline, and per-asset mesh diagnostics (vertex and
  face counts, malformed faces, AABB).
- `blender_calibration`: renders top, side, front and 3D views of a mesh in headless Blender, with the
  wheel positions marked (`carla-studio-vehicle-preview <mesh.obj> --blender`). The source file is
  not modified.
- C++17 / C++20 clean-ups across the vehicle import module; the test runner strips
  `--update-documentation` before QTest sees it.

---

## v1.5.0

Sensor wiring, simulation control and process metrics hardening. Backward compatible, so a minor release.

### Sensors, simulation control and metrics
- Stricter build: `-Werror` with `-Wconversion -Wshadow -Wsign-conversion -Wdouble-promotion`; standalone
  CARLA client wired through `CARLA_INSTALL_DIR`.
- Sensor names are read correctly, and new sensors get a default name `sensor_<name>_<n>` unless you set one.
- START no longer reports "Initializing" for orphan processes found at start-up.
- `carla-studio start` and `stop` can target a remote host over SSH (`--host`, `--port`).
- Process metrics: per-process CPU from `/proc` deltas, GPU SM % and VRAM tracked separately, plus network
  statistics and a process monitor panel.
- `actuate` gains `--backend` and `--vehicle-blueprint`; `--preview-live` for live sensor previews.

---

## v1.6.0

macOS support, game controllers on macOS, Linux and Windows, a sensor preview bandwidth bar, a `camera-test`
command and headless screenshot capture. Backward compatible, so a minor release.

### Build from source: prerequisites handled for you
- The Setup wizard's Build and Install Prerequisites buttons now run `carla-studio build` in a terminal.
  It checks Xcode, Homebrew, Rosetta and the build tools, offers to install what is missing, offers to clone
  and set up the Unreal Engine fork, builds, and sets `CARLA_ROOT` to the result. `--yes` answers every
  question, `--prereqs-only` stops after the tool check.
- Build monitor in the Setup wizard: a progress bar read off the build output (ninja's and Unreal's `[done/total]`
  counters) with the time elapsed and a time-left estimate, and CPU, memory and GPU bars for the build itself (the
  build process and what it started, not the whole machine), so no `htop` is needed.
- The main window's local CPU, memory and GPU cards now show Studio and the processes it started, not the whole
  machine, and work on macOS (they were empty there). macOS reads per-process CPU, memory and GPU time from the
  system; Linux reads `/proc` and `nvidia-smi pmon`.
- CARLA's Python API is built with `python -m build` and numpy. Studio creates a private Python environment for it
  (`~/.cache/carla-studio/pyenv`, no password, nothing else touched) when the system Python lacks them, since Homebrew
  and recent Linux distributions refuse `pip install` into theirs. `--prepare-python` does just that step.

- Build settings in the wizard (Low, Balanced, Max and a free slider) and `--jobs N`.
- "Sign in to GitHub" (browser flow through the GitHub CLI) and "Sign in to Hugging Face" (opens the token
  page, paste box) in the wizard; tokens are kept in Studio's config.

### Game controllers (macOS, Linux and Windows)
- New `src/input/` module: platform-neutral controller state, mapping and
  dead-zone code with one thin backend per OS. The Joystick Control panel and
  the Actuate "Joystick N" assignment now work on all three platforms.
- macOS: Apple `GameController.framework` (DualSense, DualShock 4, Xbox
  One / Series, Switch Pro, MFi pads). Input is also delivered while the
  window is not focused.
- Linux: `evdev` (`/dev/input/event*`) with a built-in VID:PID table
  (Sony DualSense / Edge / DualShock 4, Xbox 360 / One / Series, Logitech
  F310 / F510 / F710 / Rumblepad, Nintendo Switch Pro, 8BitDo) and a
  generic fallback that reads each axis's real range from the kernel
  (triggers 0..255, 0..1023, ...). `/dev/input/js*` remains as a fallback
  when evdev access is denied.
- Windows: XInput, loaded at run time (Xbox 360 / One / Series and any pad in
  XInput mode, up to four at once; DualSense / DualShock 4 through Steam Input
  or DS4Windows). Type-checked, not yet run on a Windows machine.
- Optional per-device mapping override:
  `~/.config/carla-studio/gamepad_mappings.json`.
- A connected controller or wheel also drives the car in the in-app driver: right trigger throttle, left trigger
  brake, left stick steering, B hand brake. It takes over only while it is in use, so the keys still work.

---

### CARLA 1.0 on macOS and Linux (Unreal Engine 5.5 - 5.9)
- Branches for "Build from Source" follow the organisation's CI per platform:
  Linux / Windows offer `1.0` and `ue5-dev` (other branches can be typed); macOS
  offers exactly one, `1.0`, and `carla-studio build --branch` rejects any other there.
- Part of the macOS port is embedded in Studio for the time being, so end users can try CARLA on a Mac
  quickly: `carla-studio build` applies Studio's own patches to the CARLA tree and to the Unreal Engine
  5.8 tree (`src/patches/macos/`, embedded in the binary). Idempotent, refuses a tree it does not fit
  without touching it; `--patch-only` applies and stops, `--no-patch` skips.
- Self-drive degrades cleanly: if the CARLA client library Studio is built against has no navigation
  agents (for example `ue5-dev-mac`), Studio still builds and runs, and only SAE Levels 1-5 are switched
  off, each with a tooltip saying why. Everything else (start, attach, previews, `camera-test`) works.
- macOS: `CARLA_ROOT` can be the simulator `.app` itself (GUI field,
  `start --directory`, `healthcheck`); the folder that contains it still works.
- Build: `carla-studio build --native` runs the CMake steps directly (always on
  macOS, opt-in on Linux): `--python`, `--maps`, build-only, jobs sized to the
  machine. Engine versions 5.5 and later are accepted, including 5.8 and 5.9.
  A source build on macOS (Apple Silicon) and on Linux produces the package
  Studio starts.
- Start: finds the packaged macOS `.app`; on Linux with no display it adds
  `-RenderOffScreen -nosound`; `--quality low` also passes CARLA's
  `-quality-level=Low` (needed on 8 GB GPUs).
- Stop / exit: Studio only stops simulators it started itself. A simulator that
  was already running is left alone.
- L5 self-drive over libCARLA works against a local simulator and against one
  on another machine.

### Sensor preview bandwidth bar
- Bar at the top of the sensor preview dock: one segment per preview, its
  Mbps and share of the link, and a one-click Disable / Enable per sensor.
- Colours: below 70 % normal, 70-90 % yellow, above 90 % red and flashing.
  Link capacity defaults to 1 Gbps (File menu of the preview window:
  "Bandwidth bar link capacity...").
- "Preview at preset resolution (heavy)" (same menu, off by default) previews at the
  camera preset's full resolution instead of the reduced preview size.

### `camera-test` CLI
- `carla-studio camera-test` streams camera presets from a running simulator and
  reports frames, size, image content (not blank) and the bandwidth counted on
  the network interface that routes to `--host` (loopback for localhost), next
  to the decoded payload size. Options: `--list`, `--preset`, `--vendor`,
  `--modes`, `--seconds`, `--host`, `--port`, `--map`, `--json`, `--save-dir`.

### Screenshot capture (`--capture-screenshots`)
- Runs with no display (SSH, container, CI): on Linux Studio picks Qt's
  offscreen platform itself, and the macOS app bundles it. The 3D vehicle view
  shows a placeholder there instead of crashing.
- Attach-only by default: it never launches a simulator (use `--capture-start`
  to allow it) and finishes in about 15 s. `--capture-host <ip>` grabs against a
  simulator on another machine. A `manifest.json` records the run target, host,
  whether a simulator answered, the Qt platform and the files.
- `make test` renders off-screen when there is no display, and its screenshot
  step no longer times out on slow machines.

## Roadmap

Tabs shipped in this release as deliberate skeletons - toggleable via
*Tools* (default off), with placeholder UI that points back here so
users see what's planned without misreading them as live features.

### Leaderboard tab
Source of truth: <https://leaderboard.carla.org/>.
- Ranking browser - filter / search the live leaderboard.
- Local agent runner - pick a Python agent + route, run it locally,
  surface the Driving Score (Route Completion × Infraction Penalty).
- Track 1 (sensors only) / Track 2 (privileged) selectors.
- Submission helper - build agent container, push to autograder,
  monitor evaluation status.

### Testing tab
Two regulator-defined regimes, each rendered as its own QGroupBox card
list. Studio's role at runtime: load the matching scenario, configure
CARLA actors per the protocol, run, score, emit a report (PDF / JSON).

#### Euro NCAP - <https://www.euroncap.com/en/for-engineers/protocols/>
- AEB Car-to-Car Rear (CCR)
- AEB Car-to-Car Front Turn-Across-Path (FTAP)
- AEB Vulnerable Road User (VRU) - Pedestrian / Cyclist / Powered
  Two-Wheeler
- Lane Support Systems (LSS) - LKA / LDW / ELK
- Speed Assist Systems (SAS)
- Driver State Monitoring (DSM)

#### NHTSA - <https://www.nhtsa.gov/laws-regulations/fmvss>
- FMVSS-126 (Electronic Stability Control)
- FMVSS-127 (Automatic Emergency Braking)
- FMVSS-208 (Occupant Crash Protection)
- FMVSS-214 (Side Impact Protection)
- NCAP Frontal / Side (MDB / Pole) / Rollover Resistance
- AEB - Pedestrian (NCAP 2024+)

#### Camera presets (CARLA 1.0)
- Sensor config dialog: generic datasheet-derived sensor presets
  (`src/sensors/camera_presets.json`: resolution, frame-rate modes, lens
  field of view, shutter, dynamic range) and the nine CARLA 1.0
  `post_process_profile` values. Lenses wider than 170 degrees route to
  the fisheye camera.
- New 1.0 sensors in the catalogue: RT Lens, HSS Lidar. ROS options gain
  `-rmw=cyclonedds`.

## v1.7.0

ADAS and active-safety demos for the regional safety-assessment catalogue. Backward compatible, so a minor release.

### ADAS and active-safety demos
- Every entry of the Leaderboard tab's catalogue (Euro NCAP, NHTSA, IIHS, C-NCAP, JNCAP, ANCAP, KNCAP, Bharat NCAP,
  ASEAN NCAP, Latin NCAP, UNECE) either plays in the running simulator or says why it cannot (crash and impactor
  tests, driver monitoring, tyre pressure). Driving tests are played with the SAE L5 driver (libCARLA), or by you with
  your own controller; stability, braking and pedal-misapplication tests apply their own scripted input. All are scored.
- Each standard runs with its own values: 110 runs across the standards, 67 with values stated in the standard's text
  and the rest marked representative, with the source. `docs/usage/ADAS_STANDARDS.md` lists them.
- Videos: tick *Record a video* or pass `--record`. They are written to the Movies folder (never the repository), one
  folder per standard and protocol, named for what they show, with a `.json` of the numbers and an `index.md`.
- The Leaderboard page shows every region as a tab: Euro NCAP, NHTSA, IIHS, C-NCAP, JNCAP, ANCAP, KNCAP, Bharat NCAP,
  ASEAN NCAP, Latin NCAP and UNECE, with the regulator's source link and the protocol names (`src/testplans/test_plans.cpp`).
- Manual mode hands the hero vehicle to Studio's own controls (keys, or a game controller or wheel where supported).
- New `carla-studio adas-demo` command: `--list`, `--table`, `--variants`, `--run <id>`, `--run-variant <id>`,
  `--manual`, `--record`, `--index`.

---

## v1.8.0

Continuous integration and versioned releases. Backward compatible, so a minor release.

### CI and releases
- GitHub Actions builds and tests Studio on Linux (Ubuntu 22.04 and 24.04, with LibCarla), macOS (standalone)
  and Windows (with LibCarla), for every pull request and every push to `master`.
- LibCarla comes from the latest stable CARLA release, 1.0 or newer.
- A `vX.Y.Z` tag that matches the project version builds and publishes a Linux, a macOS and a Windows package.
- `docs/BUILD.md` describes the runners, the tagging and the package formats.

---

## v1.9.0

Optimized start, the home view as a console, sensor presets with assembly preview, and code generation.
Backward compatible, so a minor release.

### Start, drive and home window
- CARLA starts headless by default; the chase view opens in the home box with keyboard driving ready.
- Sense and Actuate open as side wings; the process table and the NET card read the system natively on
  macOS, Linux and Windows.

### Sensors and previews
- Sensor presets modelled on real rigs, a separate Previews window, and a bandwidth bar that measures the link.
- Assembly shows what each sensor sees, with all of its CARLA settings, and no longer blocks Start and Stop.

### Code generation and citation
- `carla-studio codegen`: the sensor rig as a CARLA Python script, a C++ LibCarla program and a
  carla_ros_bridge `objects.json`, and a DBC file as C99 pack / unpack functions, from editable templates.
- `CITATION.cff` cites CARLA Studio.

---

## v1.10.0

Project roadmap. No change to the application.

### Roadmap
- `ROADMAP.md` lists where the project stands and the open work items, ordered by area.
