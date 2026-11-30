# CARLA Studio

A desktop application (Qt) for working with the [CARLA](https://carla.org) simulator. One codebase,
the same program on **macOS, Linux and Windows**.

- **Set CARLA up:** install a binary package, or build CARLA and Unreal Engine from source from inside
  the app (or with `carla-studio build`).
- **Run it:** start and stop the simulator, attach to one that is already running (on this machine, in a
  container, or on another host), and watch its processes and health.
- **Drive and sense:** libCARLA or Python API drivers, self-drive levels L0 to L5, game controllers
  (macOS, Linux and Windows), sensor assembly, calibration and live sensor previews with a
  bandwidth bar.
- **Import vehicles:** a vehicle import wizard with mesh analysis and Blender calibration.
- **Automate:** every feature is also a command (`carla-studio <command>`), including headless
  screenshot capture and a camera-preset bandwidth test, so it works over SSH, in containers and in CI.

## Quick start

```bash
make            # build; the finished program is placed in app/
make test       # build and run the tests
```

`app/` holds the program as `carla-studio-<platform>-<arch>`. On macOS it is `carla-studio-v<version>.app`, with `carla-studio.app` linked to it. Start it, then
point it at your CARLA through the **CARLA root** field, or set `CARLA_ROOT` before launching:

| Platform | `CARLA_ROOT` is |
|---|---|
| macOS | the simulator **`.app` itself** (the folder that contains it also works) |
| Linux | the extracted package folder |
| Windows | the extracted package folder |

A CARLA source tree (the folder holding `Unreal/CarlaUnreal`) is also accepted. Choosing the CARLA
branch to build, and what each platform offers, is described in
[USAGE.md](docs/usage/USAGE.md#4-choose-carla_root-and-if-you-build-from-source-the-branch), so it
stays correct in one place.

### Building with libCARLA

To enable the libCARLA driver (and the self-drive levels), build Studio against a CARLA tree:

```bash
make all CARLA_DIR=/path/to/carla
```

Without `CARLA_DIR` Studio still builds and runs, using the Python API driver.

## Platforms

| | Build | Run |
|---|---|---|
| macOS | Apple Silicon, Homebrew Qt | yes |
| Linux | GCC or Clang, distribution Qt | yes |
| Windows | MSVC, Qt | see [BUILD.md](docs/BUILD.md) |

CARLA itself on macOS can be built from source with Studio, which embeds part of the macOS port for the
time being so you can try it quickly; the details are in
[USAGE.md](docs/usage/USAGE.md#4-choose-carla_root-and-if-you-build-from-source-the-branch).

## Docs

- [BUILD.md](docs/BUILD.md): prerequisites, build options, troubleshooting
- [USAGE.md](docs/usage/USAGE.md): GUI and CLI reference, `CARLA_ROOT`, branches, game controllers
- [DEVELOP.md](docs/DEVELOP.md): code structure
- [TEST.md](docs/TEST.md): running and writing tests
- [CONTRIBUTING.md](docs/CONTRIBUTING.md): how to contribute
- [CHANGELOG.md](docs/CHANGELOG.md): what changed

## License

AGPL-3.0-or-later. See [LICENSE](LICENSE).
