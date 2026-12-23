# CARLA Studio: Roadmap

From a Qt front-end for CARLA to a qualified, deterministic, network-aware simulation and test platform for embedded automotive software.

**Baseline:** master dabe171 (CMake version 1.3.0) + upstream PR stack #4..#9 on carla-simulator/carla-studio

## Contents

1. [Principles](#1-principles)
2. [Where the project stands](#2-where-the-project-stands)
3. [Architecture generations](#3-architecture-generations)
4. [Work items](#4-work-items)
5. [The 12 network protocol tracks](#5-the-12-network-protocol-tracks)
6. [World digital twin](#6-world-digital-twin)
7. [KPIs](#7-kpis)
8. [Ecosystem and integrate-versus-build](#8-ecosystem-and-integrate-versus-build)

## 1. Principles

- Embedded-first engineering: no heap on hot paths, bounded latency, minimal-copy data paths, MISRA C++:2023 for anything that can run on a target
- Network-centric: each of the 12 protocols on the Interfaces grid grows from a presence LED into a modelled, timed, testable bus
- Open-source first: integrate and contribute to existing open tools (Vector SIL Kit, Eclipse MOSAIC, esmini, PlotJuggler, KUKSA) instead of re-implementing them; Studio's unique value is CARLA-centred orchestration, the 12-bus view and leadership board
- World digital twin: drive anywhere on Earth on a procedurally built world fed by declared live sources like: https://world.pja.fyi
- Adoption: simplify getting started as much as possible for users new to CARLA.

**Licensing and adoption**

So that OEMs and Tier 1s can adopt Studio while improvements still flow back:

1. Keep the Studio app (GUI, CLI, server) on AGPL. Companies can use it freely, and nobody can sell a closed, hosted fork.
2. Put the embeddable parts under Apache-2.0: extension SDK headers, studio.v1 protos and schemas, codec and runtime libraries meant for targets, and the code-generation templates (available in #9 under src/codegen/templates, with LICENSE and NOTICE).
3. Keep a process boundary for proprietary work. Extensions run out of process over gRPC or SIL Kit, and supplier models run as sandboxed black-box FMUs. Proprietary ECU code and models then stay separate works.
4. Publish a LICENSING.md FAQ covering internal use, giving builds to suppliers, hosting, and what triggers source sharing. Add SPDX headers checked by REUSE lint, plus an SBOM per release.
5. Adopter programme, opt-in and outside the licence (the licences stay OSI-approved and add no obligations): organisations that want to appear on the project's adopters page, show the "CARLA Studio Compatible" badge or list certified extensions sign an adopter pledge to take part in the CARLA Leaderboard, contribute improvements to shared parts upstream, and publish benchmark results with their run manifests in the open format.

## 2. Where the project stands

| Topic | Fact |
|---|---|
| Repository | carla-simulator/carla-studio; contributions arrive as pull requests from forks. AGPL-3.0-or-later. |
| Language / build | C++20, Qt 6 (Qt 5 fallback) + Qt3D, CMake >= 3.16 (>= 3.27.2 when linking CARLA 1.0), Makefile wrapper, one binary with sub-command dispatch (core/cli_entry_points.h). |
| CARLA coupling | LibCarla client pulled in with add_subdirectory(CARLA_DIR) and BUILD_CARLA_CLIENT=ON, ENABLE_ROS2=OFF; PythonAPI used through subprocesses. Standalone build without LibCarla also supported (macOS CI path). |
| Origin | Extracted from the CARLA main repository (carla-simulator/carla #9707) into a standalone app; commit d28c807 records the move. Upstream CARLA therefore remains the natural home for anything that belongs in the simulator itself. |
| Size | 33,188 lines of C++/ObjC++ (.cpp/.h/.mm) under src/ on master and 45,767 on the v1.7.0 branch and 48,115 with PR 9; src/carla_studio.cpp alone is 14,013 lines on master and 18,319 on v1.7.0 and 20,026 with PR 9 (single translation unit holding almost every tab). |
| Hardening | -Wall -Wextra -Werror -Wconversion -Wsign-conversion -Wshadow, ASan/UBSan in Debug, _FORTIFY_SOURCE=2, RELRO/now/noexecstack, CET on x86, /guard:cf + /sdl on MSVC. A strong base to build safety-grade libraries on. |

### Tested and not tested

Ticked items were built and run; open items are written or claimed but not yet verified. Anyone who verifies one ticks it in a pull request with how it was checked.

**Platforms**

- [x] macOS on Apple silicon with CARLA 1.0 (Unreal Engine 5): builds with LibCarla, all 92 unit tests pass, live runs checked (#9)
- [ ] Linux (Ubuntu 22.04 and 24.04): #9's native process, thread and network readings are written but not yet compiled, previous PRs until PR #4. last tested.
- [ ] Windows (MSVC 2022): Qt tool compiled , CARLA itself and libCARLA linking not yet compiled

**Start and drive**

- [x] Driving the ego with the keyboard, joystick and SAE levels of automation as a quick preset
- [ ] Driving with a game controller or wheel on hardware

**Sensors and previews**

- [x] Every sensor preset applied against a running simulator; every tile of every preset received frames (#9)
- [x] Assembly Quick preview: each directional camera instance matched its preview tile; radar, lidar, GNSS and IMU showed live readings (#9)
- [ ] Assembly Quick preview for depth, segmentation, optical flow, DVS and ultrasonic: written, not yet checked live
- [x] Generated DBC codec compiled with -Wall -Wextra -Werror and checked byte for byte (Intel and Motorola); generated rig files parse (JSON) and compile (Python) (#9)
- [ ] Generated C++ rig program compiled against LibCarla; generated rig code run against a live simulator and carla_ros_bridge
- [x] Sensor Characteristics values applied to running preview tiles
- [ ] Calibration targets around the previews' car when nobody drives: written, not yet checked live

**Scenarios and tests**

- [x] ADAS demos: every scenario played on Town01 (#7)
- [ ] ADAS manual mode with a controller on hardware (#7)
- [ ] ADAS demos on towns other than Town01
- [ ] Live-simulator tests in CI (they skip without CARLA)
- [ ] Code coverage measured
- [ ] ASAM OpenSCENARIO scenarios

**Protocols and integrations**

- [x] Presence detection for 4/12 ROS, CAN, SOME/IP and TSN (live since v1.0)
- [ ] Presence detectors for 8/12 protocols (v1.7.0 branch)
- [ ] Decoding, generating or timing frames on any bus (none of the 12 does this yet)
- [ ] ROS 2 / RViz, Autoware, TeraSim co-simulation, SUMO, ScenarioRunner, Hugging Face and NVIDIA integrations in CI (need a NVIDIA server or BREV access)

## 3. Architecture generations

| Generation | What it is | Versions |
|---|---|---|
| Gen 0 | Monolithic Qt desktop launcher | v1.3 to v1.7 |
| Gen 1 | Layered core, extension SDK and a bus layer built on Vector SIL Kit | v2.x to v3.x |
| Gen 2 | Deterministic co-simulation kernel with real-time execution | v4.x to v5.x |
| Gen 3 | Distributed, data-driven test factory | v6.x to v8.x |
| Gen 4 | Qualified digital-twin platform for continuous assurance | v9.0 LTS to v11.0 LTS |

## 4. Work items

An open list of what Studio wants and needs. Anyone can pick an unchecked item: open a pull request that quotes the item in its description, and tick the box in the same pull request. Items are grouped by area; nothing has to wait for a phase or a date, only for the items it builds on.

- [x] done and merged or in an open pull request
- [ ] open: wanted, and free to take

### Reproducible releases, supply chain, docs and governance

- [ ] ci/carla.lock: CARLA tag + commit SHA + UE version; ci.yml and release.yml read it instead of releases/latest.
- [ ] Pin every action by commit SHA; enable Dependabot for actions.
- [ ] ccache/sccache with key = hash(carla.lock, compiler, CMAKE_CXX_FLAGS); CMakePresets.json (ci-linux, ci-windows, ci-macos); `concurrency:` group to cancel superseded runs
- [ ] Add a LibCarla-linked macOS job (CARLA 1.0 macOS branch) or mark macOS artefacts `standalone` in the release notes and asset name.
- [ ] Upload JUnit XML from QTest (-o results.xml,junitxml) and publish test summaries per job.
- [ ] One self-hosted GPU runner (a GPU desktop, ephemeral, no secrets, never used by fork PRs) for the nightly CARLA-in-the-loop smoke run; GitHub-hosted runners have no usable GPU.
- [ ] CycloneDX SBOM per artefact (Qt, LibCarla, Assimp when CARLA_STUDIO_FETCH_ASSIMP=ON, Boost/rpclib via CARLA).
- [ ] SLSA provenance via actions/attest-build-provenance; cosign keyless signatures; SHA256SUMS asset.
- [ ] macOS codesign + notarisation; Windows Authenticode; Linux AppImage or Flatpak in addition to the tarball.
- [ ] Reproducible builds: SOURCE_DATE_EPOCH, -ffile-prefix-map, sorted deterministic archives; an independent rebuild compared with diffoscope.
- [ ] SBOM in CycloneDX >= 1.5 and SPDX 2.3, depth = all transitive dependencies including CARLA-bundled ones; per-release VEX (CycloneDX VEX or CSAF 2.0) stating exploitability of each CVE
- [ ] Regenerate DEVELOP.md structure section from CMake targets and the real src/ tree (core, input, integrations, interfaces, sensors, setup, testplans, traffic, utils, vehicle).
- [ ] Document the protocol grid honestly: what each LED means today (presence vs traffic) and on which OS it works.
- [ ] Fix THIRD_PARTY.md and CONTRIBUTING paths left over from the pre-extraction layout (CITATION.cff is fixed in #9: full-name citation, no version).
- [ ] GOVERNANCE.md (maintainer roles, decision by lazy consensus, how to become a maintainer), SECURITY.md (GitHub private vulnerability reporting, CVE IDs via GitHub as CNA
- [ ] OpenSSF Scorecard and Best Practices badge tracked from the start so supply-chain posture is visible to procurement reviewers.
- [ ] 5 good-first-issues (GFI-01..05) cut from this roadmap: one native probe per protocol, docs fixes, fuzz-target stubs, ADR back-fill, CMake presets
- [ ] Each commit states the details or features it will satisfy, the test that proves it and the reviewer, so contributions arrive traceable from day one.
- [ ] The roadmap is ROADMAP.md at the repository root (committed in PR 10) and is a configuration item
- [ ] Change request = GitHub issue form 'roadmap-change' naming the affected items, KPIs or risks, rationale, impact on other items, KPIs, trace links and proposed text.
- [ ] Roadmap changes follow the decision process in GOVERNANCE.md: lazy consensus over 7 days for MINOR; recorded vote plus an ADR for MAJOR; every decision logged with its CR number.
- [ ] Licence decision record agreed with the carla-simulator maintainers: AGPL for the Studio app, Apache-2.0 for the embeddable parts.
- [ ] Split the remaining embeddable parts (SDK headers, studio.v1 protos and schemas, codecs and target runtime libraries) into Apache-2.0 directories with SPDX headers and REUSE lint in CI, as #9 did for the code-generation templates.
- [ ] LICENSING.md: adopter FAQ on internal use, giving builds to suppliers, hosting, and what triggers source sharing.
- [ ] Contribution terms chosen before outside contributions land: DCO with inbound = outbound, or a CLA if dual licensing stays possible.
- [ ] Adopter pledge and "CARLA Studio Compatible" badge rules: Leaderboard participation, upstream improvements, published benchmarks and run manifests; published by the carla-simulator maintainers, who decide how the CARLA name is used (no trademark registration needed).
- [ ] Items are added, taken and ticked through pull requests; anything else in this file changes only through an approved CR.

### Start, previews and Assembly (PR 9)

- [x] Headless at startup: Start launches CARLA with -RenderOffScreen; the launch profile is optimized and full realism stays one choice away.
- [x] At Running: the chase view opens inside the home window, the Actuate wing slides open and the EGO window offers keyboard driving
- [x] Previews in their own top-level window that no dock area can take, with Detach / Re-attach; the bandwidth bar measures the real link (link speed
- [x] Sensor presets modelled on real rigs (ADAS L2, camera-only surround, highway pilot L3, robotaxi L4, surround parking and park assist, driver monitoring, perception ground truth)
- [x] Assembly (Sensor Config) is not modal; Sensor Characteristics lists every CARLA attribute of the sensor, saved per sensor and used by the tiles
- [x] Native process, thread and network readings on macOS, Linux and Windows replace the ps-based process table.
- [x] Code generation from editable templates: the sensor rig as a CARLA Python script, a C++ LibCarla program and a carla_ros_bridge objects.json, and DBC files as C99 pack / unpack functions; Sense › Cfg › Generate code and carla-studio codegen.
- [x] Citation: Abdul, Hashim. (2026). CARLA Studio [Computer software], in full and without a version in CITATION.cff, and in the templates' NOTICE.
- [ ] GUI tests on Xvfb in CI for the Previews window and the tile lifecycle, and host tests for the headless default over repeated starts.
- [ ] Start-to-Running time recorded against windowed starts, reported rather than gated until it is known where start time goes.
### Foundation: modular core, non-blocking I/O, requirements, deterministic runs

- [ ] Split per tab into src/ui/{home,actuate,sense,interfaces,health,scenario,logging,leaderboard}/ with one QObject view-model per tab; widgets bind to view-models only.
- [ ] Create `studio-core` (QtCore only, no Widgets): session state, settings, process supervisor, run manifest, scenario model.
- [ ] Replace std::function-heavy lambda graphs captured by reference from main() with owned objects and explicit lifetimes (removes dangling-capture risk
- [ ] Targets: no translation unit > 1,500 lines, cyclomatic complexity <= 15 (lizard), include-what-you-use clean.
- [ ] Golden-image GUI tests (studio_gui_matrix + --capture-screenshots) guard against visual regressions during the split.
- [ ] IProbe { id(); poll(Deadline) -> ProbeResult; } executed on a dedicated worker (std::jthread + stop_token or QThreadPool); results delivered by queued signals; UI never waits.
- [ ] Linux backends: rtnetlink RTM_GETLINK + IFLA_STATS64 for CAN/LIN/Ethernet operstate and counters; RTM_GETQDISC for taprio/etf/mqprio/cbs; inotify on /proc + pidfd for processes
- [ ] Windows: IP Helper GetIfTable2, ToolHelp32, SetupAPI.
- [ ] Event-driven instead of polled where the kernel offers notifications (RTNLGRP_LINK multicast), falling back to adaptive polling with back-off.
- [ ] Budget: <= 1 ms CPU per probe cycle, zero heap allocations per cycle after warm-up (pre-sized buffers).
- [ ] Requirements as code: sphinx-needs or StrictDoc under docs/req/ with IDs STK-, SYS-, SWE-, CSR- (cybersecurity), MLR- (ML), TC- (verification) and VAL- (validation)
- [ ] QTest data tags and `// @verifies SWE-1234` annotations parsed in CI; trace matrix HTML per release; CI fails on orphan tests or unverified requirements above a threshold.
- [ ] ADR template, change-request template, and a definition of done that includes trace links (SUP.10 change management).
- [ ] ReqIF 1.2 import/export so adopters keep requirements in Polarion, codebeamer or DOORS Next; adopter IDs are mapped to Studio IDs, never replaced; results exported as JUnit XML and ASAM ATX.
- [ ] Profile: synchronous_mode, fixed_delta_seconds 0.05 s (configurable; matches today's preview setting), max_substep_delta_time 0.005 s, max_substeps 10
- [ ] Run manifest (JSON, content-hashed): Studio version, CARLA commit, UE version and physics engine (PhysX on UE4 / Chaos on UE5), map + XODR hash, seeds, world settings and substep settings
- [ ] `carla-studio replay --manifest` re-executes and diffs trajectories, events and sensor checksums; mismatch report lists the first diverging frame.
- [ ] Determinism contract, declared per CARLA line (UE4/PhysX, UE5/Chaos).
- [ ] Sensor alignment: sensor_tick must be k x fixed_delta (Studio writes (k - 0.5) x fixed_delta to absorb float error and rejects non-multiples)
- [ ] Every verdict carries the run-manifest hash, parameter provenance (published vs representative, as already marked in the v1.7.0 ADAS set) and the credibility-statement id
- [ ] Execute OpenSCENARIO XML through ScenarioRunner; use esmini as an independent reference player for cross-checking trajectories (dual-implementation check).
- [ ] Convert the JSON scenario format and the 110 ADAS runs (src/testplans/adas_scenarios.cpp) into parameterised .xosc + parameter-variation files
- [ ] OpenDRIVE validation: XSD + semantic checks (lane linkage, G1 geometry continuity, junction connectivity, elevation consistency) before GenerateOpenDriveWorld.
- [ ] Scenario editing stays in existing tools (text + esmini viewer) for now; a Studio scenario editor comes later.
- [ ] clang-tidy (bugprone, cppcoreguidelines, performance, concurrency), cppcheck, CodeQL on every PR.
- [ ] Sanitizer matrix: ASan+UBSan (exists in Debug), TSan for the new worker threads.
- [ ] Coverage with llvm-cov; libFuzzer targets for obj_sanitizer, XODR parser, vehicle_spec JSON, camera_presets.json, gamepad_mappings.json.
- [ ] Per-release known-issues/errata list and tool-use-case catalogue from v2.0: the two inputs every adopter's tool qualification needs first.
- [ ] CAN: SocketCAN live trace in the Interfaces tab; DBC import through dbcppp (MIT) or opendbc files; CARLA VehicleControl <-> CAN bridge on vcan.
- [ ] ROS 2: use CARLA's native ROS 2 interface (carla --ros2) as the data path; Studio only introspects the graph in-process with rclcpp (no ros2 CLI spawn), launches it and records MCAP.
- [ ] Tier A, declarative packs: a studio-pack.json manifest bundling scenarios, sensor rigs, DBC/LDF files, test plans and dashboards; no code, installable from a URL or a folder.
- [ ] Tier B, out of process: an extension is a process speaking studio.v1 gRPC or, once the SIL Kit bus layer ships, joining as a SIL Kit participant; crashes cannot take Studio down; any - [ ] Tier C, in process: QPluginLoader with a declared IID and ABI version replacing today's exported carla_studio_plugin_create symbol; rejected if the ABI does not match.
- [ ] Extensions index repository (YAML entries reviewed by maintainers) so the community can publish without touching Studio's core.
- [ ] Supplier entry point: vendor-submitted sensor presets (camera, radar, LiDAR; preset schema v2 adds radar and LiDAR) as Tier A packs
- [ ] Published support matrix: Studio version x CARLA version x UE version x OS, generated from CI results.
- [ ] Anything that belongs in the simulator (sensor fidelity, sync-mode fixes, ROS 2 bridge gaps) is filed and fixed upstream in carla-simulator/carla, not patched around in Studio.
- [ ] Studio is a client of public CARLA APIs only; no private patches to LibCarla.
- [ ] Docs site (MkDocs or Sphinx) built in CI from docs/, with tutorials for the three personas: researcher, ADAS test engineer, embedded integrator.
- [ ] Every protocol track has a 'today vs planned' page so users know what the LED does in their version.
- [ ] Offline installer bundle: Studio + pinned CARLA build + selected extensions + SHA256SUMS; installs and runs with no internet access.
- [ ] No outbound connection by default: every network feature (update check, Hugging Face, Brev
- [ ] Signature verification works offline (Sigstore bundles with a pinned trust root, or the adopter's own signing key/PKI); extension index and container registry are mirrorable.
- [ ] CI job installs and runs the regression subset on a network-isolated runner every release.
- [ ] First-class Windows 10/11 support on these paths, since many incumbent bus tools and benches are Windows-hosted.
- [ ] TARA-lite (ISO/SAE 21434 cl. 15) for remote control, tokens, extensions and downloads, threat catalogue seeded from UNECE R155 Annex 5; reviewed at every minor release.
- [ ] Tokens move from base64-encoded QSettings (obfuscation, not encryption) to the OS keychain (libsecret, macOS Keychain, Windows DPAPI)
- [ ] SSH: known_hosts pinned per remote profile; StrictHostKeyChecking=accept-new removed from all call sites.
- [ ] CARLA and asset downloads verified against SHA256SUMS plus GitHub attestation before extraction.
- [ ] studio.v1 secure defaults from the first Tier B extension: Unix domain socket / Windows named pipe with peer-credential check; TCP bound to 127.0.0.1 only with a per-session bearer token
- [ ] Every GUI action has a CLI or studio.v1 equivalent first; the GUI is one client among CI, notebooks and remote dashboards.
- [ ] studio-server runs without a display (no Qt Widgets linked); CI and clusters never need X11 or a virtual framebuffer.
- [ ] The gRPC control plane replaces SSH remote start/stop, with the security baseline as its defaults.
- [ ] Three profiles in GUI and CLI: headless (no window, no rendering unless a GPU sensor is requested), basic renderer (Studio's own light renderer)
- [ ] Headless shipping start builds on what the repo already has (-RenderOffScreen, -quality-level, shipping binary discovery, start_cli.cpp): add no_rendering_mode when no camera, depth
- [ ] Honest limit: CARLA's server is an Unreal Engine application.
- [ ] Capability descriptor per profile so a basic-renderer image can never pass as a physically based camera in evidence.

### Virtual vehicle network and software-in-the-loop
- [ ] Studio embeds a SIL Kit registry and joins as a participant; CAN/CAN FD, LIN and Ethernet controllers come from SIL Kit
- [ ] CARLA participant: publishes actor state and sensor-derived signals each tick and consumes actuator commands; written against public LibCarla APIs.
- [ ] Hardware bridges: SocketCAN (CAN, CAN FD; CAN XL from Linux 6.x), vcan, PCAN-Basic and Kvaser as Tier B adapters; Vector XL through the existing SIL Kit adapters.
- [ ] Studio-owned hot-path code (bridges, codecs) follows the embedded rules: pre-allocated pools, lock-free SPSC rings, no allocation after init
- [ ] Gap to close upstream: SIL Kit's open-source build has no detailed bus timing.
- [ ] Importers: DBC (front end reused from dbcppp), AUTOSAR ARXML System Template (ISignal, I-PDU, Frame, Cluster, timing), LDF, FIBEX, A2L (ASAM MCD-2 MC).
- [ ] Canonical ComMatrix model with validation (overlapping signals, DLC mismatch, cycle-time conflicts, E2E profile consistency).
- [ ] Generate C++ codecs: constexpr bit-packing, endianness-correct, range-checked, no heap; the same generated code builds for x86 SIL and for MCU PIL targets.
- [ ] ARXML importer carries I-PDU TransmissionModeTiming (CyclicTiming, EventControlledTiming, minimumDelay) and E2E profile configuration into the ComMatrix.
- [ ] Map CARLA actor state (VehicleControl, VehiclePhysicsControl, wheel speeds, IMU, GNSS, light state) to bus signals using the vehicle spec (src/vehicle/import/vehicle_spec.*).
- [ ] Rest-bus: periodic and event-triggered transmission per ComMatrix, alive counters, CRC/E2E profiles, configurable per node; scheduled on the virtual clock.
- [ ] Bidirectional: actuator commands from ECUs on the bus drive the CARLA ego vehicle (closing the SIL loop without Python).
- [ ] ASAM XIL facade (Model Access port) for SIL, so existing test-automation tools (ecu.test, AutomationDesk, vTESTstudio) can drive Studio as soon as vECUs exist
- [ ] Rest-bus implements AUTOSAR COM semantics: transmission modes PERIODIC / DIRECT / MIXED with TMS switching, numberOfRepetitions / repetitionPeriod, Minimum Delay Time, update bits
- [ ] FMI 3.0 Co-Simulation importer with clocks for event-based traffic; FMI-LS-BUS for network frames carried between FMUs and libstudio-bus.
- [ ] SSP 2.0 system description import to wire FMUs, buses and CARLA signals.
- [ ] vECU levels per the prostep ivip / VDA scheme: L0 functional model; L1 application SWCs with simulation BSW; L2 plus selected production BSW
- [ ] Cross-check against the Modelica Association Reference FMUs in CI.
- [ ] FMI 2.0 Co-Simulation importer alongside FMI 3.0: almost every supplier sensor-model FMU on the market is FMI 2.0 OSMP (OSI messages passed as base/hi/lo integer pointer triplets)
- [ ] OSI 3.x GroundTruth / SensorView / SensorData produced from the CARLA world each tick (protobuf, arena allocation, reuse of message objects).
- [ ] OSMP packaging so third-party sensor-model FMUs plug in; .osi trace files for record/replay.
- [ ] Fill OSI SensorView including LidarSensorView / RadarSensorView reflections from CARLA ray casting, negotiated through the SensorViewConfiguration handshake; stream depth, normal
- [ ] ODD description per ISO 34503 / ASAM OpenODD concepts; coverage over ODD attributes and scenario parameters.
- [ ] Sampling: Latin hypercube, Sobol, boundary-value; criticality metrics TTC, PET, THW, required deceleration, lateral margin.
- [ ] Coverage report per requirement and per NCAP/UNECE protocol in the Leaderboard tab.
- [ ] Scenario space derived from ISO 34502 disturbance categories (perception, traffic, vehicle control), tagged per ISO 34504
- [ ] Signed extensions (cosign / Sigstore) with a capability manifest (network, filesystem, process spawn); unsigned Tier C plugins refused by default, Tier A packs checked by hash.
- [ ] Compatibility test kit: every listed extension is built and smoke-tested against each Studio minor in CI.
- [ ] Scenario Builder editor (storyboard tree, parameter table, preview on the 2D map).
- [ ] Listings may point to closed or paid artefacts with required metadata: SPDX licence (LicenseRef-Proprietary allowed), vendor contact, supported Studio versions, fidelity level
- [ ] Two badges: Compatible (vendor ran the signed compatibility kit) and Fidelity-validated (sensor-model validation report).
- [ ] Signing is not sandboxing: Tier B processes start under an OS sandbox derived from the capability manifest (Linux Landlock + seccomp-bpf via bubblewrap, Windows AppContainer + Job Object
- [ ] The index pins the signer identity (OIDC issuer + subject) per extension; Sigstore bundles with inclusion proofs allow offline verification; TUF-style trust root for air-gapped labs.
- [ ] Tier A packs are data only: any executable content (.py, .so, scripts) makes it Tier B.
- [ ] OSLC RM/QM links from Studio runs to test runs in Polarion, codebeamer and DOORS Next; result push-back adapters as Tier B extensions.
- [ ] Jenkins shared library and GitLab CI component templates; OCI runner image with GPU support
- [ ] Interop CI: Studio + CANoe via SIL Kit, FMUs exported from VEOS/CarMaker, and an XIL client run as reference scenarios on partner-hosted runners.
- [ ] Each binary-only FMU or SSP black-box component runs in its own sandboxed host process: crashes and licence failures are contained, OSMP pointers stay valid in that address space
- [ ] Vendor licence checks (FlexNet, CodeMeter) pass through; network access limited to the licence endpoint declared in the capability manifest.
- [ ] Studio never unpacks, decompiles or caches model internals; run manifests record model hash and version only; SSP parameters marked confidential are never logged
- [ ] Encryption stays vendor-specific: Studio honours it and defines no scheme of its own.
- [ ] A narrow interface between studio-core and the world simulator: tick, actor state, sensor requests, map, weather.
- [ ] Learned / neural world models (Gaussian-splatting replay, generative video) plug in behind the same interface later
- [ ] Conformance suite per backend: determinism tier, supported sensors, OSI ground-truth completeness.
- [ ] Drive anywhere: pick an area of up to 4 km2 on the globe
- [ ] Source registry: every feed declared with provider, endpoint, access, cadence, licence or terms, attribution, commercial and share-alike flags, privacy class and rate limit
- [ ] Adapters as signed extensions in the Tier B OS sandbox on all three OSes (studio-worldfeed): weather (Open-Meteo global, NWS for the US)
- [ ] Twin mapper (studio-twin): weather to WeatherParameters
- [ ] Determinism: live data enters a run only through a sealed, content-addressed snapshot; every run is anchored to a UTC start time T0; CI and every gate replay snapshots
- [ ] Licence and privacy at the edge: personal fields dropped and identifiers replaced by keyed hashes whose per-snapshot key never leaves the adapter
- [ ] Degraded mode: a failing or rate-limited feed never blocks the tick; the run is marked degraded with the affected sources.
- [ ] studio-lite on Qt 6 RHI (Vulkan, Metal, D3D11, OpenGL, software fallback) draws ground truth: roads, building volumes from footprints and heights, POIs, actors, traffic lights
- [ ] Performance floor on a 4-core laptop with 8 GB and an integrated GPU: frame p95 <= 50 ms at 1280x720 with 50 vehicles and 100 walkers.
- [ ] Two ways to drive it: CARLA server in no-rendering mode (same physics and Traffic Manager as full realism, still an Unreal process)
- [ ] Same scenario on every tier: verdicts identical between basic and full realism on the same backend
- [ ] Realism stays an opt-in: GPU desktops and servers run Unreal CARLA on a CARLA map package built once per world-bundle hash from the same .xodr and glTF on a build host with Unreal Editor
- [ ] CI renderer smoke without a GPU: a GitHub-hosted Linux job with a pinned Mesa lavapipe (Vulkan) and llvmpipe (OpenGL) build, limited to 4 CPUs and 8 GB

### Deterministic co-simulation kernel, network timing and SOTIF

- [ ] Time backbone = SIL Kit synchronised virtual time (ns resolution); Studio adds the hybrid layer: fixed-step participants (CARLA
- [ ] CARLA cannot roll back, so use conservative synchronisation: step negotiation, lookahead declared per participant, delay compensation for signals crossing step boundaries.
- [ ] Participants: CARLA, FMUs, libstudio-bus, ROS 2 (sim time + lock-step acknowledge), SUMO, TeraSim (generalising core/cosim_cli.cpp), ns-3.
- [ ] Remote participants join through SIL Kit over TCP; no own DCP implementation (DCP support only if an adopter funds it).
- [ ] Ordering and lookahead: discrete-event bus models run in one SIL Kit participant with an internal event queue processed up to each step boundary; events applied in (virtual time
- [ ] FMI 3.0 importer uses eventModeUsed and earlyReturnAllowed, with the master truncating the global step to the earliest returned event; no rollback (canGetAndSetFMUState is not relied on).
- [ ] CAN: bit-accurate frame length including stuff bits (worst case for 11-bit ID and n data bytes: 8n + 47 + floor((34 + 8n - 1) / 4) bit times), arbitration by priority
- [ ] FlexRay: static TDMA slots and dynamic minislot segment per cluster parameters; LIN schedule-table slots; TSN gate control lists (802.1Qbv) and credit-based shaper (802.1Qav)
- [ ] Latency injection on sensor and actuator paths so ECUs experience the network they will have in the vehicle (E/E architecture template: domain or zonal).
- [ ] Bus faults: bus-off, error frames, babbling idiot, frame drop/delay/duplicate/corrupt, SD storms, PTP grandmaster loss.
- [ ] Sensor faults: noise, blur, glare, occlusion, LiDAR dropouts and ghost points, radar multipath, GNSS denial/spoofing, IMU bias drift.
- [ ] Campaigns linked to FMEA/FTA items (ISO 26262-9) and safety mechanisms; faults permanent, transient or intermittent, communication faults per ISO 26262-6 Annex D / AUTOSAR E2E (repetition
- [ ] Triggering-condition catalogue linked to scenarios and to functional insufficiencies.
- [ ] Search-based falsification: CMA-ES, Bayesian optimisation, adversarial RL agents for traffic participants; boundary search around criticality thresholds.
- [ ] Validation targets derived from acceptance criteria (ISO 21448 cl. 6); residual risk estimated with importance sampling and confidence bounds, combining simulation and physical runs.
- [ ] Fidelity levels (ideal, phenomenological, physical) per sensor.
- [ ] Camera: MTF, noise model, HDR/tonemapping, rolling shutter.
- [ ] Metrics stored with each run; fidelity gaps tracked as SOTIF insufficiencies.
- [ ] Published validation protocol per sensor class.
- [ ] Test scenes shipped as Tier A packs; the vendor supplies paired real recordings and Studio publishes a signed fidelity report per model version.
- [ ] Software raw path: emit a MIPI CSI-2 byte stream (RAW10/12/16 with the preset's CFA, HDR split exposures, virtual channels
- [ ] Process descriptions, work-product templates and review records generated from the repo (PR templates, CODEOWNERS, required reviews, trace matrix, release notes).
- [ ] An open-source community cannot hold an ASPICE capability level; adopters (OEMs, suppliers) are assessed, not the project.
- [ ] Optional: an adopter may run a gap assessment on its fork and publish the findings.
- [ ] SystemC/TLM-2.0 (IEEE 1666-2023) participant adapter with a quantum keeper bound to SIL Kit virtual time.
- [ ] QEMU in icount mode for deterministic runs; Arm Fast Models / FVPs and commercial VPs join as Tier B participants; the unmodified target binary runs against CARLA (vECU level L4).
- [ ] First MCU codec PIL on one evaluation board, since the generated codecs are already portable.
- [ ] Credibility management: toolchain decomposition (CARLA physics, sensors, Traffic Manager, co-sim master, bus models), configuration control through the run manifest
- [ ] Per model: code verification, calculation verification (time-step and substep convergence, numerical error bounds)
- [ ] Uncertainty characterisation (aleatory / epistemic); a validity domain declared per model on ISO 34503 ODD attributes; runs outside it are reported INCONCLUSIVE, never PASS.
- [ ] A credibility statement is published per release (model metadata as SSP traceability / SRMD) and referenced from every evidence pack
- [ ] SecOC (AUTOSAR, CMAC-AES-128, truncated MAC and freshness value): replay, freshness rollover/resync and key-update tests.
- [ ] UDS 0x27 / 0x29 (ISO 14229-1:2020) and ISO-TP fuzzing (libFuzzer harness + bus-level mutator); DoIP with TLS (ISO 13400-2:2019).
- [ ] MACsec (IEEE 802.1AE-2018, GCM-AES-128/256) with MKA (802.1X-2020).
- [ ] IDS: AUTOSAR IdsM security events; attack injection reporting detection rate and false positives per hour.
- [ ] V2X: test-only PKI per IEEE 1609.2.1 / ETSI TS 102 941; misbehaviour detection per ETSI TS 103 759.
- [ ] Safety interlock: fuzz and attack transmission refused on physical interfaces unless a declared HIL bench profile is active.
- [ ] COVESA VSS + KUKSA.val databroker (gRPC) as a simulation participant; Eclipse Ankaios / SOAFEE-style containerised workloads scheduled against simulated zonal controllers.
- [ ] Zonal network models: 10BASE-T1S (IEEE 802.3cg PLCA) and CAN XL (ISO 11898-1:2024) on top of the SIL Kit bus layer.
- [ ] Service-to-signal gateways (SOME/IP and VSS to CAN) tested end to end in SIL.
- [ ] Execute ASAM OpenSCENARIO DSL (2.x) through an existing open implementation, not a new parser; XML remains supported.
- [ ] Text-to-scenario and log-to-scenario drafts from language models are inputs, never verdicts: each generated scenario passes schema
- [ ] Provenance on every generated scenario (model, prompt hash, reviewer); generated scenarios count toward coverage only after review.
- [ ] Location to ISO 3166-2 region; signed rule pack per jurisdiction: driving side, speed units, default limits per road class, sign family (Vienna Convention, MUTCD, others), turn-on-red
- [ ] Test-regulation catalogue per region: UNECE regulations for contracting parties (for example R152 AEBS, R157 ALKS, R79 steering), FMVSS in the United States, regional NCAP programmes
- [ ] Fast capture with a safety net: every entry carries source document, version, retrieval date and reviewer; draft entries can never produce a PASS verdict.
- [ ] Coverage target: >= 30 reviewed jurisdictions by v5.0 LTS, grown by community contribution.

### Real time, hardware-in-the-loop and V2X
- [ ] Headless runner (no Qt Widgets) on Linux PREEMPT_RT (mainline since 6.12) and optionally QNX: isolcpus/nohz_full, SCHED_FIFO, mlockall, hugepages, IRQ affinity, no allocation after init.
- [ ] Split topology: GPU render node (CARLA) <-> RT I/O node over TSN with gPTP (802.1AS is Layer 2 only, EtherType 0x88F7, needing time-aware bridges or a direct link)
- [ ] Real-time factor control: pace CARLA at 1.0x, detect and log overruns; on overrun keep bus and I/O deadlines and log it, but never toggle rendering mid-run (that would change sensor output).
- [ ] WCET instrumentation with LTTng / perf and per-task deadline monitors.
- [ ] HIL topology: vehicle dynamics run as an FMU on the RT node at >= 1 kHz; the CARLA ego is kinematic (set_simulate_physics(False), set_transform each tick) and renders sensors at 20-30 Hz.
- [ ] Bus hardware: CAN/CAN FD, LIN, FlexRay, 100/1000BASE-T1, 10BASE-T1S interfaces with hardware timestamping.
- [ ] Sensor injection: object-level (OSI over Ethernet) and raw (camera via serializer injection boxes; radar/LiDAR packet replay).
- [ ] ASAM XIL facade extended to HIL: bus, I/O and fault-injection ports, so existing HIL test-automation tools can drive Studio benches.
- [ ] HWE.4 evidence is produced for the adopter's hardware under test; Studio itself develops no hardware.
- [ ] gPTP (IEEE 802.1AS) grandmaster on the RT node; linuxptp ptp4l/phc2sys with hardware timestamping; offset/path-delay telemetry in the Interfaces tab.
- [ ] Explicit sim-time <-> wall-time mapping recorded in the run manifest.
- [ ] Automotive gPTP profile: static grandmaster, BMCA off, persisted neighbour propagation delay
- [ ] XCP time correlation (GET_DAQ_CLOCK_MULTICAST, TIME_CORRELATION_PROPERTIES, available since XCP 1.3) tied to the gPTP grandmaster so DAQ timestamps share the bench timebase.
- [ ] Out of process, not re-implemented: Eclipse MOSAIC (EPL-2.0) or Artery/Vanetza on OMNeT++ as the V2X runtime, coupled through a Tier B bridge; ns-3 5G-LENA for NR-V2X sidelink studies.
- [ ] Message generation for the six V2X player slots (src/traffic/player_slots.h): BSM/CAM, SPaT/MAP from CARLA traffic lights and OpenDRIVE, CPM.
- [ ] Run generated codecs and controller code on MCU targets (e.g. AURIX TC3xx/TC4x, S32K3, RH850) with XCP measurement; SoC targets (S32G, DRIVE Orin/Thor) only through partner target packs
- [ ] Compare SIL vs PIL outputs (numerical equivalence, stack/heap usage, execution time).
- [ ] Target Adapter Kit: a C99 port layer (CAN, UART or Ethernet transport; cycle-counter timer; XCP slave hook; stack and heap watermarks read from the linker map).

### Scale-out, qualification support and cybersecurity
- [ ] Evaluate Kueue and Argo Workflows for batch scheduling before writing anything; Studio ships job templates and a thin submitter, not its own Kubernetes operator.
- [ ] Scale-out builds on the headless control plane; content-addressed artefact store (S3-compatible) keyed by run-manifest hash.
- [ ] Data plane: MCAP for logs, OSI traces, MDF4 for measurement data; Arrow/Parquet KPI store and regression dashboards with flaky-scenario statistics.
- [ ] Tool qualification is done by the adopter for their use case; the project supplies the inputs: reference tool use cases, TI/TD analysis templates and example TCL derivations.
- [ ] Qualification methods: for TCL3 at ASIL C/D lead with validation of the software tool (ISO 26262-8 Table 5, method 1c, ++)
- [ ] Safety manual, known-issues list per release, and constraints of use; same evidence reused for SOTIF tool confidence and UL 4600 safety-case claims (GSN fragments exported).
- [ ] Simulator-specific failure mode first: a false PASS where the model hides a hazard; the kit lists these per use case with the detecting oracle.
- [ ] Full TARA (ISO/SAE 21434) for Studio including the cloud control plane and update channel, building on the security baseline; CRA conformity support for manufacturers.
- [ ] Extension signing enforced on by default; capability manifests audited.

### Data loop, machine learning and vehicle-in-the-loop

- [ ] Ingest MCAP / rosbag2 with ASAM OpenLABEL annotations; extract scenarios to .xosc with fitted parameter distributions.
- [ ] Closed-loop replay with neural reconstruction (NuRec / 3D Gaussian splatting, Lyra; Hugging Face integration in src/integrations/hf)
- [ ] Data requirements, dataset versioning and coverage; synthetic data generation with OpenLABEL ground truth.
- [ ] Model evaluation in closed loop, out-of-distribution scenario search, monitoring of ML performance across releases (ISO/PAS 8800).
- [ ] ISO/PAS 8800 data-distribution gap analysis for synthetic vs real data before synthetic data enters training or evaluation.
- [ ] Studio's part: a stable object-injection API (OSI over Ethernet / gRPC) and georeferenced OpenDRIVE alignment with RTK GNSS.
- [ ] The vehicle integration, safety-driver interface, geofencing and independent emergency-stop chain belong to a partner extension; the core project carries no vehicle-safety liability.
- [ ] Fleet-scale SDV: builds on the zonal E/E work with many software versions in one campaign and mixed-version fleets.
- [ ] OTA update campaigns simulated end to end (UNECE R156 evidence).

### Qualified digital-twin platform for continuous assurance
- [ ] Evidence engine: requirement -> scenario -> run -> KPI -> GSN safety-case fragment, regenerated on every release.
- [ ] Evidence packs aligned to the UN Regulation and UN GTR on ADS (adopted by WP.29), R157, R171, R152 and EU 2022/1426, using the NATM multi-pillar structure (audit, simulation, track
- [ ] Field correlation: in-vehicle runtime monitors feed coverage gaps back into campaigns.
- [ ] ISO 21448 cl. 13 operation-phase field monitoring closes the SOTIF loop.
- [ ] Cross-company exchange of scenarios and KPI results (never raw data) through dataspace connectors (Eclipse Dataspace Components

- [ ] Two overlapping LTS lines at any time: 5 years of security support for studio-codec, SDK headers and protos (CRA Art. 13(8) default support period) and 3 years of community bug fixes for the GUI.
- [ ] Contributions back to ASAM, COVESA and SIL Kit continue; governance itself is set up first and moved to a foundation by the Ecosystem plan.
- [ ] Every LTS release since v3.0 ships an archived, self-contained execution image (OCI + VM: Studio, pinned CARLA/UE build, extensions, SBOM, run-manifest schema)

## 5. The 12 network protocol tracks

Each of the 12 protocols on the Interfaces grid is a presence light today. Each grows into a modelled, timed bus, built on existing open stacks (SIL Kit, vsomeip, Eclipse MOSAIC) rather than written from scratch.

| Protocol | Tier | Today | Next |
|---|---|---|---|
| LIN | Tier 2 | Detector on v1.7.0 branch: sllin kernel module, lin* interfaces with rx/tx counters, /dev/plin* devices, LIN daemon processes, USB VID:PID match. | Native detector (netlink), LDF import, virtual schedule simulator on sllin / pure virtual channel, CARLA light/door mapping. |
| FlexRay | Tier 2 | Detector on v1.7.0 branch: flexray kernel module, Peak/Vector FlexRay hardware, CANoe/CANalyzer processes. | FIBEX/ARXML import, cluster validator and static-schedule visualiser only (no traffic until the network simulator exists); native detector. |
| MOST | Detector only | Detector on v1.7.0 branch: INIC USB devices, mostd daemon, /dev/most* character devices. | Native detector; log replay. |
| Automotive Ethernet | Tier 1 | Detector on v1.7.0 branch: 100BASE-T1 / 1000BASE-T1 PHY drivers, OPEN Alliance SPI (10BASE-T1S MAC-PHY) adapters, AVB/TSN daemons. | Native detector, pcapng capture with Wireshark dissectors launched from Studio, VLAN/PCP model, DoIP client for diagnostics. |
| TSN | Tier 1 | Live since v1.0: detects taprio / etf / mqprio qdiscs by running tc in a shell. | Replace tc shell-out with netlink qdisc dump; show GCL and ptp4l offset live in the Interfaces tab. |
| ROS 2 | Tier 1 | Live since v1.0: sources setup.bash, pgrep for ros2/fastdds, then `timeout 2s ros2 topic list` every 2 s through bash with an 800 ms GUI-thread wait. | Native graph introspection, /clock master, Autoware launch profiles, MCAP recording. |
| SOME/IP | Tier 1 | Live since v1.0: vsomeipd process or libvsomeip present. | SD observer and service list in the Interfaces tab (works without vsomeipd). |
| gRPC | Tier 2 | Detector on v1.7.0 branch: libgrpc installed, listener on port 50051 (hard-coded), gRPC-enabled bridge processes. | Define studio.v1 protos (v1beta); local-only secure transport for Tier B extensions; headless server mode; ports and endpoints from config, not hard-coded. |
| DSRC | Tier 2 | Detector on v1.7.0 branch: 802.11p/OCB-mode interface, waved/wsmd daemons, 5.9 GHz PHY capability. | Message generation for the V2X player slots, pcap export, shared V2X application layer with C-V2X. |
| Cellular-V2X | Tier 2 | Detector on v1.7.0 branch: ModemManager, C-V2X modem devices (cdc-wdm*, qcqmi*), cv2x daemon process. | Shared V2X app layer and message generation (with DSRC). |
| XCP | Tier 1 | Detector on v1.7.0 branch: XCP-on-Ethernet listener on port 27015 (hard-coded), xcpd/xcp_server processes, or any active CAN interface. | A2L parser, XCP-on-Ethernet master, MDF4 export; ports and transports taken from A2L IF_DATA. |
| CAN | Tier 1 | Live since v1.0: reads can*/vcan* operstate and rx/tx packet counters from /sys through a bash shell-out with an 800 ms GUI-thread wait. | Netlink detector, live trace and signal plot, DBC import, VehicleControl <-> CAN bridge, vcan rest-bus, UDS client. |

## 6. World digital twin

Drive anywhere on Earth with the world as it is: live weather and traffic, pedestrians, buildings and shops, transit, aircraft, ships and road context, on a world built procedurally from open data, replayable bit-for-bit from sealed snapshots. Unreal realism is an opt-in tier; a basic renderer brings Studio to low-end hosts.

### Launch profiles and renderer tiers

| Profile | What runs | Target host | Sensors | From |
|---|---|---|---|---|
| Headless | CARLA shipping server, no window; no-rendering mode when no GPU sensor is requested | Any host that runs CARLA; CI | Ground truth, bus, physics; GPU sensors only if requested (then off-screen rendering) | v2.0.0 |
| Basic renderer | studio-lite (Qt RHI) over CARLA in no-rendering mode, or over the lite backend | 4-core laptop, 8 GB, integrated GPU | Ground truth views, simple RGB/depth/semantic marked non-physical | v3.0 LTS (lite backend v5.0 LTS) |
| Full realism | CARLA on Unreal at Epic quality, same world bundle and snapshot | GPU desktop or server | All CARLA sensors, physically based rendering | today, kept on every LTS |

### Pipeline

- Area picker on the globe (NASA GIBS imagery) selects a bounding box of up to 4 km2.
- studio-worldfeed fetches declared sources for that box; adapters drop personal fields, hash identifiers and aggregate crime before anything leaves the adapter.
- studio-snapshot records every observation into a content-addressed bundle; gates and CI only ever replay bundles.
- studio-procworld builds the world bundle: OSM roads to OpenDRIVE, footprints and heights to building volumes, POIs, sidewalks and walker navigation mesh; no Unreal Editor, no baking.
- studio-regional resolves ISO 3166-2 and loads the rule pack: driving side, units, default limits, sign family, test regulations.
- studio-twin maps observations each tick: weather parameters, Traffic Manager speeds and density, walker spawn density, ambient transit, aircraft and ships, lane restrictions, risk-zone indices.
- The chosen profile renders it: headless, basic renderer or Unreal realism.

## 7. KPIs

| Metric | Today | Target |
|---|---|---|
| Largest translation unit (lines) | 20,026 (carla_studio.cpp with #9) | <= 1,500 |
| Blocking waits on the GUI thread | 65 waitForFinished, 37 bash shell-outs (v1.7.0) | 0 |
| Protocols with a live data plane | 0 / 12 (presence only) | 12 (MOST replay-only) |
| Requirements traced to tests | 0 % | 100 % |
| Line coverage (core libraries) | not measured | >= 90 % |
| Reproducible runs on the same host | no profile | 100 % |
| CI platforms | 0 on master; 4 jobs in PR #8 | macOS, Linux and Windows with sanitizers and fuzzing; nightly hardware-in-the-loop |
| Release artefacts | unsigned, no SBOM | signed, SBOM and SLSA L3, bit-for-bit reproducible |
| Minimum host that runs Studio usefully | GPU desktop with Unreal CARLA | 4-core laptop with integrated GPU (basic renderer) |
| Places you can drive | CARLA Town maps | any area on Earth from open data |
| Median time to first PR review | not measured | <= 2 days |

## 8. Ecosystem and integrate-versus-build

| Topic | Plan |
|---|---|
| Home | carla-simulator organisation for now. ADR before v3.0 LTS on moving to a neutral foundation (Eclipse SDV working group is the leading candidate) so OEMs and competitors can co-maintain. |
| Versioning | SemVer on three contracts: CLI, studio.v1 protos, extension ABI. Quarterly minors; a major only when a contract breaks; an LTS on every second major (v3.0, v5.0, v7.0, v9.0 and v11.0 LTS) with 5-year security support for embeddable parts, 3-year community GUI support and partner ELTS for 10+ years; each LTS archived as an executable image. Milestones are no longer tied to one major per year. |
| Commercial support | Certified support-partner programme: partners offer SLAs (P1 response <= 1 business day), ELTS, backports and qualification services; partners handling OEM data hold TISAX AL3. The project publishes partner criteria; no partner gets privileged access to the roadmap. |
| Interop | Yearly interop test day with SIL Kit, MOSAIC, esmini and Autoware maintainers, plus a supplier track (sensor, SoC and IP vendors) and commercial tools via partners; results published in the support matrix. |
| Industry track | Contributions to ASAM, COVESA and SIL Kit are counted as roadmap deliverables, not side work. |

| Need | Choice | Licence | How |
|---|---|---|---|
| Bus and time backbone for SIL | Vector SIL Kit | MIT | Integrate; contribute CARLA participant and network-simulator timing |
| V2X application and radio | Eclipse MOSAIC; Artery/Vanetza; ns-3 5G-LENA | EPL-2.0; GPL-2.0; GPL-2.0 | Out of process (Tier B bridge) |
| Scenario reference player | esmini | MPL-2.0 | Integrate as independent cross-check |
| Scenario execution on CARLA | ScenarioRunner | MIT | Integrate; fix gaps upstream |
| DBC parsing | dbcppp, opendbc | MIT | Reuse front end; own codec generator |
| XCP slave and MDF4 | XCPlite, mdflib | MIT | Integrate |
| Signal plotting and log viewing | PlotJuggler, Lichtblick, Foxglove SDK | MPL-2.0, MPL-2.0, MIT | Stream MCAP / WebSocket; no own plot widget |
| Vehicle signal model | COVESA VSS, KUKSA.val | MPL-2.0, Apache-2.0 | Integrate |
| AD stack under test | Autoware | Apache-2.0 | Launch profiles only |
| ROS 2 data path | CARLA native ROS 2 | MIT | Use; Studio only introspects |
| Batch scheduling | Kueue, Argo Workflows | Apache-2.0 | Evaluate before building anything |
| Codecs, CARLA participant, 12-bus view, run manifests, evidence | Studio | Apache-2.0 / AGPL | Build: this is Studio's own value |
| Rest-bus and test on existing benches | Vector CANoe / vTESTstudio (SIL Kit-capable versions) | commercial | Interop via SIL Kit; Studio does not replace them |
| Incumbent SIL and HIL platforms | dSPACE VEOS/SCALEXIO, ETAS COSYM | commercial | FMI 3.0 / SSP 2.0 + ASAM XIL; no proprietary APIs in core |
| Vehicle dynamics from incumbent tools | IPG CarMaker, dSPACE ASM | commercial | FMU or OSI/OSMP; CARLA supplies environment and sensors |