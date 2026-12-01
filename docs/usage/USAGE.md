# CARLA Studio - Usage Guide

CARLA Studio is a do it all user facing GUI for the CARLA simulator primarily to help new users and also the pro users in the iterative process of debugging some known/common issues.
Every action performed through the GUI would normally require separate terminal commands, Python scripts, libCARLA interfacing and re-compilation and/or manual config edits is made accessible from one app (as much as possible and is still in-works.).

---

## Quick start

### 1. Set required environment variables

CARLA Studio reads these at startup. Please set them in your shell before launching app:

| Variable | Example value | When it is needed |
|---|---|---|
| `CARLA_SRC_ROOT` | `</user/path/prefix>/carla/CARLA_src` | UE editor launch, cook, deploy |
| `CARLA_UNREAL_ENGINE_PATH` | `<user_preferred_path_prefix>/UnrealEngine` | UE editor binary location |
| `CARLA_SHIPPING_ROOT` | `<user_preferred_path_prefix>/Carla-0.10.0-Linux-Shipping` | Deploying to the shipping client |
| `CARLA_STUDIO_FIXTURES` | `<user_preferred_path_prefix>/tests/fixtures/vehicles` | Running fixture-dependent tests only |

Alternatively you can add them to your `~/.bashrc` (or `~/.zshrc`) so you never have to set them again (if you are not switching between multiple versions of carla this is the best thing to do):

```bash
export CARLA_ROOT=<user_preferred_path_prefix>/carla/                       # REQUIRED
export CARLA_SRC_ROOT=<user_preferred_path_prefix>/carla/CARLA_src          # (only required if cooking maps, or vehciles)
export CARLA_UNREAL_ENGINE_PATH=<user_preferred_path_prefix>/UnrealEngine   #(only required if cooking maps, or vehciles)
export CARLA_SHIPPING_ROOT=<user_preferred_path_prefix>/Carla-0.10.0-Linux-Shipping #(only required if cooking maps, or vehciles)
```

### 2. Launch the GUI

```bash
./app/carla-studio-<platform:linux/mac/win>-<arch>
```

The window opens showing the **Home** tab. CARLA does not start automatically -
click **START** when you are ready.

### 3. First-time setup wizard

If this is your first run, click **Cfg → Install / Update CARLA** and follow the
wizard to point Studio at your CARLA installation (basically the env $CARLA_ROOT). You can also run it from the CLI if needed:

```bash
carla-studio setup
```

### 4. Choose `CARLA_ROOT` and, if you build from source, the branch

`CARLA_ROOT` is where Studio finds the simulator it starts. What to point it at depends on the
platform.

| Platform | Point `CARLA_ROOT` at | Example |
|---|---|---|
| macOS | **the `.app` bundle itself** (the folder that contains it also works) | `export CARLA_ROOT=~/carla-1.0/Build/Package/Carla-1.0-Mac-Shipping/CarlaUnreal-Mac-Shipping.app` |
| Linux | the extracted package folder (the one holding `CarlaUnreal.sh`) | `export CARLA_ROOT=~/carla-1.0-linux/Build/Package/Carla-1.0-Linux-Shipping` |
| Windows | the extracted package folder (the one holding `CarlaUnreal.exe`) | `set CARLA_ROOT=C:\carla\Carla-1.0-Windows-Shipping` |

On macOS Studio runs the executable inside the bundle (`Contents/MacOS/...`). The same applies
to the **CARLA root** field in the GUI, to `carla-studio start --directory <path>` and to
`carla-studio healthcheck`. If the bundle holds more than one executable Studio uses the one named
`Carla*`; if it cannot tell, point at the folder that contains the `.app` instead.

A **source tree** (the folder holding `Unreal/CarlaUnreal`) is also a valid `CARLA_ROOT`; it is what
**Build from Source** in the setup wizard produces.

**Build from Source: which branch.** The wizard's *Branch* list and `carla-studio build --branch`
follow the organisation's CI for each platform:

| Platform | Branches offered | Notes |
|---|---|---|
| Linux, Windows | `1.0`, `ue5-dev` | `ue5-dev` is what the CARLA CI builds; `1.0` is the release (Unreal Engine 5.8). Other branches or tags can be typed in, for example a future release. |
| macOS | `1.0` only | CARLA 1.0 on Unreal Engine 5.8. Studio embeds part of the macOS port for the time being and applies it while building, so you can try CARLA on a Mac quickly (see below). The box is not editable, and `carla-studio build --branch <other>` stops with the allowed list. |

**macOS: build from source, start to finish.** In the Setup wizard's *Build from Source* tab, *Build* runs
`carla-studio build` in a terminal window and asks before each step:

1. Needs Xcode (the full app, from the App Store; opened once and its licence accepted) and Homebrew. Installs
   git, git-lfs, cmake, ninja, Python 3.10 and, on Apple Silicon, Rosetta.
2. Unreal Engine: if the engine folder is empty it clones the CarlaUnreal fork (branch `ue58-dev-carla`; your
   GitHub account must be linked to Epic Games, *Sign in to GitHub* does the sign-in), then runs Setup and
   GenerateProjectFiles.
3. CARLA `1.0`: clones it and applies the macOS patches described below.
4. Compiles CARLA and packages the app. The first time takes many hours and a few hundred GB; *Build settings*
   (or `--jobs N`) sets how many cores it uses.
5. Sets `CARLA_ROOT` to the finished `.app`.

While *Build* runs in the wizard, the **Build monitor** shows how far it is (with time left) and what the build
itself uses (CPU, memory, GPU), on macOS and Linux. The main window's CPU, memory and GPU cards likewise show only
Studio and the processes it started.

`--yes` answers every question, `--prepare-python` only prepares the private Python environment CARLA's Python API
is built with (Studio does this itself before step 4), `--prereqs-only` stops after step 1, and `--prereqs-only --check` only reports what is missing (exit 1) without changing anything.

In the wizard, *Clone CARLA* and *Clone Unreal* print their progress in the log. *Build* stays greyed until both checkouts check out (right ref, content present, Unreal 5.8 or newer for CARLA 1.0) and runs in the log when every prerequisite is already there; it opens a terminal only when something has to be installed. *Set as CARLA_ROOT* stays greyed until a build has produced the packaged simulator.

**macOS: part of the port is embedded, for now.** To make trying CARLA on a Mac quick and easy,
`carla-studio build` on a Mac applies Studio's own macOS patches to
the two trees it builds, first to the Unreal Engine one (`--engine`, the CarlaUnreal fork on branch
`ue58-dev-carla`) and then to the CARLA one (`--directory`, tag `1.0`). They are stored in
`src/patches/macos/` and embedded in the Studio binary. Applying is idempotent: a tree that already has
them is left alone, and a tree they do not fit stops the build with the reason and changes nothing.

| Option | What it does |
|---|---|
| `--patch-only` | apply the patches and stop, so you can inspect the trees first |
| `--no-patch` | skip them, for a tree that already carries its own macOS changes |

The Unreal patch edits the engine build tool's own sources. If the engine's build tool was already built
before the patch went in, Studio stops once and tells you to rebuild it (`Engine/Build/BatchFiles/BuildUBT.sh`
or `GenerateProjectFiles.command`) and run the command again.

**Self-drive without the agents.** The L1-L5 levels use CARLA's navigation agents, which `1.0` and
`ue5-dev` have. Studio also copes with a CARLA client library built without them: it still works fully
(start, attach, sensor previews, `camera-test`, capture) and only SAE Levels 1-5 are greyed out, with a
tooltip explaining why.

`carla-studio build --build-only --directory <your tree>` builds a tree you already have without
cloning, so it accepts any directory whatever its branch.

---

## The tab strip

All functionality lives on eight tabs. The **screenshot tool** (camera icon,
top-right corner of the strip) waits 3 seconds then captures the entire
desktop to a PNG and your clipboard - useful for capturing open menus before
they close.

---

### ⌂ Home tab

The day-to-day launcher. Configure your session here before clicking START.

| Row | What to set |
|---|---|
| **Map** | Pick a Town, browse for a custom `.umap`, or reload the running sim's current map |
| **View** | Camera mode: Driver / Chase / Cockpit / Bird Eye View |
| **Host** | Where CARLA runs: Local · Docker · Remote (SSH) · NVIDIA Brev |
| **Weather** | Human-readable preset ("Clear · Noon", "Soft Rain · Night", etc.) |
| **Port** | RPC port and endpoint address (default `localhost:2000`) |
| **START / STOP** | START launches the full configured pipeline. STOP is the kill switch for every managed process - CARLA, UE editor, and the shipping client. |
| **Process Control** | Live per-PID rows showing CPU / Memory / GPU. Bars go blue → yellow → red as load crosses 75 % → 95 %. |

The status row at the top shows `CARLA x.y.z with Unreal N` when connected,
`Not Configured` when environment variables are missing, or a red mismatch
badge when the SDK and simulator versions differ.

> **If CARLA will not start:** run the **Health Check** tab first. It will
> tell you exactly which prerequisite is missing before you waste time
> debugging a launch failure.

---

### ⇄ Interfaces tab

Controls *what the ego vehicle senses* and *who drives it*.

The tab is split into two columns that gate progressively - you must configure
**EGO** before any POV or V2X slot becomes interactive.

#### Sense column

| Row | What to configure |
|---|---|
| **Vehicle** | Blueprint ID, paint colour, Substrate finish |
| **Camera × N** | One row per mounted camera. Gear icon opens the per-sensor editor; preview button pops a live view. |
| **RADAR × N** | Same pattern as Camera |
| **LiDAR × N** | Same pattern as Camera |
| **NAV × N** | GNSS / IMU group |
| **GT × N** | Ground-truth sensor taps |

*N* is the count of sensors currently mounted on the EGO. Mount or remove
sensors from **Sensor Calibration** (described below).

#### Actuate column

| Row | What to configure |
|---|---|
| **EGO** | Root of the chain. Pick the driver identity and control method first. |
| **POV.01 – POV.10** | Other-vehicle slots. Locked until EGO is set. |
| **V2X.01 – V2X.06** | Connected-actor slots. Locked until EGO is set. |
| **Self Drive (SAE)** | Autonomy level: L0 (manual) through L5 (full self-drive) |
| **Backend** | **LibCarla** (in-process, lower latency) or **Python** (`manual_control.py` shell-out). Use the ↻ button to refresh if the backend crashes. |

---

### 🩺 Health Check tab

Run this before your first launch and whenever something behaves
unexpectedly. Each row is an independent probe; a red row blocks launch
and shows exactly what is wrong.

| Probe | What it checks |
|---|---|
| CARLA root | Path exists and is readable |
| Engine | Unreal Engine 4 / 5 detected, CARLA version parsed |
| PythonAPI / C++ API | Both bindings present and importable |
| Disk free | Warns below a safe threshold |
| NVIDIA driver | Driver visible; CUDA version reported |
| ROS 2 / ROS-bridge | ROS 2 distro detected, bridge package resolves |
| Scenario Runner | Module importable from the active Python env |
| Leaderboard | Module importable |
| Autoware | Workspace found and `setup.bash` sourceable |
| Plugins | Studio plugin directory scan |
| **SDK ↔ Sim version** | Compares the linked `libcarla-client` build tag against the running simulator's reported version. A mismatch here means a crash is likely - fix it before clicking START. |

Footer buttons: **[Cleanup]** kills stale CARLA/UE processes. **[Re-check]**
reruns all probes. The legend is `●OK · ●optional/not found · ●blocks launch`.

> **SDK ↔ Sim version mismatch:** rebuild `libcarla-client` against the same
> CARLA commit, or use **Cfg → Install / Update CARLA** to align them.

---

### 🛠 Scenario Builder tab

Build and load driving scenarios without leaving Studio.

| Step | Group | What it does |
|---|---|---|
| 1 | **Quickstart Examples** | One-click load of `empty_flat.xodr`, `sample_osm_rural.xodr`, or `scenario_town01_demo.json` to get started immediately |
| 2 | **Map Browser** | List all maps known to the running sim; load, reload, or install more |
| 3 | **OpenDRIVE Tools** | Browse `.xodr` files · Validate offline · Import via `GenerateOpenDriveWorld` · Export via `map.GetOpenDrive()` · Convert OSM → XODR |
| 4 | **2D Map Preview** | Topology and spawn-point visualiser in a scrollable/zoomable view |
| 5 | **Scenario File** | Load / edit / save scenario JSON; **Apply** pushes weather changes and calls `TrySpawnActor` + `WalkerAIController` on the running sim |

---

### ◇ Scenario Re-Construction tab

NVIDIA-powered scene reconstruction pipeline, broken into four tiles:
**NuRec** renderer · **Asset-Harvester** · **NCore** · **Lyra 2.0**.

Each tile is gated by your local hardware. If a tile is greyed out,
hover over it - the tooltip names exactly which Health Check probe is
failing (VRAM, CUDA version, NVIDIA driver). Resolve that probe and the
tile unlocks.

---

### 🏆 Leaderboard tab *(roadmap)*

Submit and benchmark autonomous-driving agents against standard routes.

| Control | Purpose |
|---|---|
| Ranking browser | Filter and search the live `leaderboard.carla.org` rankings |
| Local agent runner | Pick a Python agent + route and run it locally before submitting |
| Track 1 / Track 2 | Sensors-only vs privileged-data selectors |
| Submission helper | Package the agent container, push to the autograder, monitor status |

Driving Score = Route Completion × Infraction Penalty.

#### ADAS and active-safety demos

The Leaderboard tab also holds the regional safety-assessment catalogue, one tab per region (Euro NCAP,
NHTSA, IIHS, C-NCAP, JNCAP, ANCAP, KNCAP, Bharat NCAP, ASEAN NCAP, Latin NCAP, UNECE). An entry marked **▶**
has a demo you can play in the running simulator. Pick the entry, pick a scenario in the box under the list,
then press one of:

| Button | What happens |
|---|---|
| Run demo (L5 driver) | The default vehicle is driven through the scenario by the SAE L5 driver (libCARLA's `BehaviorAgent`, the one behind the L5 button). |
| Run with my controller | The scenario is set up and scored while you drive the hero vehicle yourself. Studio's own controls take it over: the keys (W A S D, arrows), or a connected game controller or wheel (right trigger throttle, left trigger brake, left stick steering, B hand brake). |

*Stop* ends a run. The log under the tabs shows progress and the result. Both buttons score a run the same
way: collision, impact speed, closest gap to any target, furthest from the lane centre (route scenarios) and
most km/h over the posted limit (route scenarios). The demo needs Studio built with libCARLA
(`make all CARLA_DIR=/path/to/carla`); the L5 button also needs a CARLA client library with navigation agents.

Each standard runs with its own values. The box under the list offers one run per scenario the entry plays,
tagged *published values* where the standard's text gives the numbers (for example Euro NCAP CCRb 50 km/h with
12 m and 6 m/s2, or IIHS 20 and 40 km/h into a stopped car) and *representative values* where it does not
(many standards follow Euro NCAP, or their tables were not available); the source is in the run's `.json`.

Tick **Record a video** to save each run. Videos stay on this computer, in the Movies folder under
`CARLA Studio/ADAS demos`, one folder per standard and protocol, one file per run, named for the scenario, the
standard's values, who drove, the map and the result (for example
`euro-ncap/aeb-car-to-car-rear-ccr/ccr-stationary_ccrs-50-kph_l5-driver_town01-opt_fail.mp4`), with a `.json` of
the numbers next to it and an `index.md` that lists them. They need `ffmpeg`; without it the frames are kept.

`ftap` is played at a junction (the ego turns left across an oncoming car); it stops with a message on maps with none. The runs use a
simulator's own map names (a Mac package may ship only `Town01_Opt` and `Town10HD_Opt`).

Entries with no ▶ cannot be shown as a driving scenario, and say why when selected: crash and impactor tests
(frontal, side, rollover, occupant, child, pedestrian headform), rear-visibility measurements, tyre-pressure checks,
whiplash and driver monitoring. A few tests are played with a scripted input instead of the L5 driver: the stability
test (FMVSS 126, also Bharat NCAP's ESC test) steers a 0.7 Hz sine with dwell at 80 km/h and checks the yaw rate dies
away; the brake test (FMVSS 135) stops from 100 km/h; pedal misapplication (JNCAP) floors the accelerator from 1 m
from an obstacle, which a car without that function fails by design; and the headlight entry (IIHS) is a visual night
drive with the low beams on. The full mapping is in `src/testplans/adas_scenarios.cpp`, a test keeps every catalogue
entry classified, and `docs/usage/ADAS_STANDARDS.md` lists every run with its values and source.

Scenario ids: `ccr-stationary`, `ccr-moving`, `ccr-braking`, `ccr-braking-close`, `ftap`, `ped-far`, `ped-near`,
`ped-child-obstructed`, `ped-longitudinal`, `cyc-far`, `cyc-near`, `cyc-longitudinal`, `ptw-stationary`,
`ptw-moving`, `lane-keep`, `speed-limit`, `cut-in`, `cut-out`, `blind-spot`, `esc-sine-dwell`, `brake-stop-100`,
`pedal-misapplication`, `night-drive`.

The same demos run from the command line:

```bash
carla-studio adas-demo --list [--region <id>]    # entries, their scenarios, and why some have none
carla-studio adas-demo --run <scenario-id> [--manual] [--host <ip>] [--port <n>] \
                       [--map <town>] [--vehicle <blueprint>] [--json <file>] [--record [dir]]
carla-studio adas-demo --variants                # every standard's runs, tab separated (id, folder, name, ...)
carla-studio adas-demo --run-variant <id> [--manual] [--record [dir]] [--map <town>]
carla-studio adas-demo --index [dir]             # rewrite the index of recorded videos
```

`--manual` leaves the driving to you. `--map Town04` helps when the loaded map has no long straight road.
The exit code is 0 for a pass, 3 for a fail, 1 if the run could not start.

---

### 🛡 Testing tab *(roadmap)*

Run regulator-defined safety protocols and generate scored reports.

| Regime | Covered scenarios |
|---|---|
| **Euro NCAP** | AEB CCR, AEB FTAP, AEB VRU, LSS (LKA / LDW / ELK), SAS, DSM |
| **NHTSA** | FMVSS-126, FMVSS-127, FMVSS-208, FMVSS-214, NCAP Frontal / Side / Rollover, AEB Pedestrian (NCAP 2024+) |
| **IIHS, C-NCAP, JNCAP, ANCAP, KNCAP, Bharat NCAP, ASEAN NCAP, Latin NCAP, UNECE** | One tab each on the same page; protocol names with the regulator's source link |

Studio loads the matching scenario, configures actors per the protocol,
runs, scores, and emits a PDF / JSON report.

---

### 📋 Logging tab

| Group | What you can do |
|---|---|
| **Recording & Playback** | Start a CARLA `.log` recording, stop it, and replay it with a timeline scrubber |
| **Debug Visualization** | Toggle world-debug overlays (bounding boxes, waypoints, traffic sign labels) |
| **Display Settings** | Pass render flags and driver overlays to the engine without restarting |
| **Python distributions** | Switch the active CARLA `PythonAPI` wheel / egg without leaving the GUI |

---

## Menus

Three top-level menus sit above the tab strip.

### Cfg menu

Everything that configures Studio's environment. Each item opens a modal
dialog; settings persist across sessions via `QSettings`.

| Item | What it does |
|---|---|
| **Install / Update CARLA…** | Pull or refresh the simulator binary against the configured CARLA root |
| **Load Additional Maps…** | Add maps from official CARLA content packs |
| **Community Maps…** | Browse and install community-contributed maps |
| **Cleanup / Uninstall…** | Two-step Detect → Preview → Confirm wipe of CARLA artifacts |
| **Docker Settings…** | Set image tag, runtime flags, and NVIDIA toolkit toggle |
| **Hugging Face Account** | Sign in with a Personal Access Token (stored obfuscated under `hf/token`) |
| **HF Datasets** | Browse and pull datasets from your HF account |
| **HF Models** | Browse and pull models from your HF account |
| **Third-Party Tools** | Detection and path overrides for ROS / Gazebo / Foxglove |
| **Compute (HPC) Settings…** | Configure Slurm / cluster targets for offloaded jobs |
| **Python Environments (uv)** | Manage `uv`-backed Python environments for the CARLA client |
| **Remote / SSH Settings…** | Add SSH hosts, keys, and tunnel ports for the Remote backend |
| **Render flags** | Forward `-RenderOffScreen`, `-quality-level`, etc. to the engine |
| **Driver flags** | NVIDIA-specific knobs: Vulkan / Optix / DLSS gating |
| **ROS-native flags** | Set DDS implementation, RMW, and domain ID for the ros-bridge path |

### Tools menu

Only visible when supported third-party tools are found on `PATH` or
configured via **Cfg → Third-Party Tools**. Items grey out if their binary
disappears between sessions.

**ROS Tools submenu**

| Item | What it launches |
|---|---|
| RViz | `rviz2` connected to the live ROS graph |
| rqt | The `rqt` umbrella UI |
| rqt_graph | Node and topic graph visualiser |
| rqt_console | ROS log console |
| rqt_plot | Live numeric topic plotter |
| rqt_topic | Topic inspector |
| topic-list | `ros2 topic list` snapshot in a side panel |

**Other items**

| Item | Notes |
|---|---|
| Gazebo | Launches `gz sim` or `gazebo` |
| Foxglove Studio | Opens Foxglove pointed at the live websocket bridge |

### Help menu

| Item | What it does |
|---|---|
| Documentation | Opens the CARLA docs site |
| Health Check | Toggles the Health Check tab if you closed it |
| License | Shows the AGPL-3.0-or-later notice, third-party manifest, citation block, and the §13 network-use source link |

---

## Vehicle import wizard

The GUI path to importing a custom 3D vehicle model into CARLA.

1. Open the **Vehicle Import** tab.
2. Click **Browse** and select your mesh file (`.obj`, `.fbx`, or `.glb`).
3. Optionally click **Browse Tires** to supply a separate tires mesh.
4. Inspect and adjust wheel anchor positions in the 3D preview pane.
5. Click **Import**. A progress bar tracks the five pipeline stages:
   `preflight → interchange (UE5) → build SK → build BP → persist`.
6. After a successful cook, click **Deploy & Drive** to spawn the vehicle
   in the running shipping client and drive-test it immediately.

> **No textures?** That is fine. The importer accepts flat-shaded geometry;
> missing texture files are not an error.

---

## Sensor calibration

1. Open the **Sensor Calibration** dialog (accessible from the Interfaces tab
   or the sidebar).
2. Drag sensors from the palette onto the 3D vehicle model.
3. Use the transform gizmo or the numeric fields to set exact position and
   rotation.
4. Click **Save / Apply** to persist the calibration.
5. Click **Export JSON** to write a calibration file for use in ROS 2 /
   Autoware.

---

## Control surfaces

| Method | How to activate |
|---|---|
| **Keyboard** | WASD or arrow keys drive the ego vehicle while a session is active |
| **Joystick** | Gamepads are auto-detected on macOS, Linux and Windows (see [Game controllers](#game-controllers)) |

### Game controllers

Supported on macOS, Linux and Windows: Xbox 360 / One / Series, Logitech
F310 / F510 / F710 / Rumblepad, 8BitDo and other XInput or standard-profile
pads. PS5 DualSense / DualSense Edge, DualShock 4 and Nintendo Switch Pro work
natively on macOS and Linux (see the notes per platform for Windows).
Hotplug is handled; the left panel shows the first controller and each
further one opens a mirror window.

- **macOS:** pair or plug in the controller first (Bluetooth pairing is done
  in System Settings → Bluetooth). Studio uses Apple's GameController
  framework; no permission prompt appeared when tested with a wired DualSense
  Edge. If input stops while another app is in front, check Privacy & Security
  → Input Monitoring. macOS keeps the PS / Home button for itself (it opens the
  Game Center overlay), so Studio never receives it on a Mac.
- **Linux:** Studio reads `/dev/input/event*`; your user needs read access
  (usually membership of the `input` group, or a udev rule that grants the
  active seat access). If only `/dev/input/js*` is readable, the legacy js
  interface is used instead.
- **Windows:** Studio reads pads through XInput (up to four at once), loaded
  at run time so nothing extra needs installing. That covers Xbox pads and every
  pad that runs in XInput mode, for example the Logitech F310 / F710 with the
  **X** switch set, or 8BitDo in X mode. A DualSense or DualShock 4 is not an
  XInput device: use Steam Input or DS4Windows, which present it as an Xbox
  controller. The Guide button is reported when the driver exposes it. This
  backend has been type-checked but **not yet run on a Windows machine**; please
  report what you see.
- **Override a mapping** (Linux, unknown or odd pads): create
  `~/.config/carla-studio/gamepad_mappings.json` (or point
  `CARLA_STUDIO_GAMEPAD_MAPPINGS` at another file) and restart Studio:

```json
{"devices": [{"vid": "0x054c", "pid": "0x0ce6",
  "axes": {"lx": 0, "ly": 1, "rx": 3, "ry": 4, "lt": 2, "rt": 5},
  "buttons": {"a": 304, "b": 305, "x": 307, "y": 308, "l1": 310, "r1": 311},
  "invert": ["ly"]}]}
```

  Values are evdev codes (decimal or `"0x.."`); `-1` disables a control.
  Axis names: `lx ly rx ry lt rt hat_x hat_y`. Button names: `a b x y l1 r1 l3
  r3 start back guide lt rt dpad_up dpad_down dpad_left dpad_right`. List
  codes with `evtest`. Entries not mentioned keep the built-in mapping.

---

## Configuration reference (QSettings)

Studio persists all settings to `QSettings` under
`CARLA Simulator → CARLA Studio`. You do not normally edit these directly,
but they are useful for scripting or resetting a stuck value.

| Key | What it controls |
|---|---|
| `runtime/target` | Backend: Local / Docker / Remote / Brev |
| `vehicle/blueprint` | Default ego blueprint ID |
| `vehicle/color` / `vehicle/finish` | Default ego paint colour and Substrate finish |
| `actuate/player_<NAME>` | Per-POV control method (Keyboard / Joystick N) |
| `actuate/sae_level` | SAE J3016 autonomy level (0–5) |
| `actuate/backend` | LibCarla vs Python API |
| `addon/terasim_enabled` / `addon/autoware_enabled` | Integration toggles |
| `addon/terasim_scenario` / `addon/autoware_stack` | Per-integration selection |
| `addon/renderer` | Default vs NuRec renderer |
| `hf/token` | Hugging Face PAT (stored obfuscated) |
| `python/active_dist` | Active CARLA PythonAPI wheel or egg |
| `ros/pseudo/<id>` | Per-pseudo-sensor enable toggle |

---

## CLI reference

The same pipeline available in the GUI is also accessible headlessly.

### Vehicle import

```bash
# Minimal - mesh only
carla-studio vehicle-import --mesh /path/to/car.obj

# With a separate tires mesh
carla-studio vehicle-import --mesh car.obj --tires tires.obj

# Cook, deploy, and open a drive session immediately after import
carla-studio vehicle-import --mesh car.obj --manual-drive

# Debug wheel anchor geometry only - no editor launch
carla-studio vehicle-import --mesh car.obj --debug-merge-only
```

### Other subcommands

```bash
carla-studio help       # list all available subcommands
carla-studio cleanup    # terminate all CARLA and UE editor processes
carla-studio setup      # re-run the first-time setup wizard
```

### Running tests

```bash
# Unit and pipeline tests - no CARLA installation required
./app/carla-studio-<linux/mac/win>-<arch>/test-suite_carla-studio-cli

# With vehicle fixture files
CARLA_STUDIO_FIXTURES=/path/to/tests/fixtures/vehicles \
  ./app/carla-studio-<linux/mac/win>-<arch>/test-suite_carla-studio-cli
```

See [tests/fixtures/README.md](../tests/fixtures/README.md) for fixture file requirements.

---

## If Studio crashes

Studio installs a crash handler at startup that catches unhandled exceptions
from background threads and writes a readable error to `stderr` before exiting
cleanly. You will see something like:

```
CARLA Studio: std::terminate fired
  type:  std::bad_array_new_length
  what:  std::bad_array_new_length
  hint:  LibCarla RPC version mismatch - rebuild libcarla-client
         against the running simulator, or run Health Check →
         "SDK ↔ Sim version" to confirm compatibility.
```

**What each field means:**

- `type:` - the C++ exception class (demangled). Use this to search issues.
- `what:` - the exception's own message.
- `hint:` - the remediation step matched to that exception type.

**Common causes and fixes:**

| `type:` value | Cause | Fix |
|---|---|---|
| `std::bad_array_new_length` | `libcarla-client` built against a different CARLA commit than the running sim | Rebuild the client or reinstall via **Cfg → Install / Update CARLA** |
| `std::system_error` | Broken pipe - sim process died while Studio was connected | Restart the sim; check disk space and GPU memory |
| `std::bad_alloc` | Out of memory in a client thread | Close other applications; reduce sensor count |

The **Health Check** tab's **SDK ↔ Sim version** row detects the most common
crash cause *before* it happens. If that row is green, `std::bad_array_new_length`
cannot fire from RPC deserialisation.
