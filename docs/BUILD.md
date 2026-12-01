# Building CARLA Studio

This guide covers building CARLA Studio in standalone or integrated modes.

## Prerequisites

### System Requirements
- **Ubuntu 20.04+**: GCC 9+, Qt 5.15+ or Qt 6.4+, CMake 3.16+
- **Ubuntu 22.04+**: GCC 11+, Qt 5.15+ or Qt 6.4+, CMake 3.22+
- **Ubuntu 24.04+**: GCC 13+, Qt 6.6+, CMake 3.28+
- **macOS 12+**: Clang 14+, Qt 5.15+ or Qt 6.4+, CMake 3.21+
- **Windows 10+**: MSVC 2019+, Qt 6.4+, CMake 3.21+

### Required Libraries

#### Qt Framework (Primary)
```bash
# Ubuntu
sudo apt install -y qt6-base-dev qt6-3d-dev qt6-charts-dev

# macOS (Homebrew)
brew install qt cmake ninja boost

# Windows (Qt Installer)
# Download from https://www.qt.io/download
# Install: Qt 6.4+ with Desktop component
```

#### Build Tools
```bash
# Ubuntu
sudo apt install -y cmake ninja-build build-essential

# macOS
brew install cmake ninja

# Windows (MSVC 2019 or later)
# Install from https://visualstudio.microsoft.com/
```

#### Boost Libraries
```bash
# Ubuntu
sudo apt install -y libboost-dev libboost-system-dev

# macOS
brew install boost

# Windows (vcpkg)
vcpkg install boost:x64-windows
```

## Standalone Build

### Step 1: Clone Repository
```bash
git clone https://github.com/yourusername/carla-studio.git
cd carla-studio
```

### Step 2: Configure CMake
```bash
# Using Makefile (recommended)
make CARLA_DIR=/path/to/carla

# Or manual CMake
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j4
```

### Step 3: Run
```bash
./build/bin/carla-studio
```

## Build with LibCarla

Pass the CARLA source checkout to CMake or the Makefile. Studio adds CARLA's
client target to the build, disables the simulator/server and Unreal targets,
and links against `carla-client` and its CMake dependencies:

```bash
make test CARLA_DIR=/path/to/carla
# or
cmake -S src -B app \
  -DCMAKE_BUILD_TYPE=Release \
  -DCARLA_DIR=/path/to/carla
cmake --build app --target carla-studio
```

CARLA 1.0 requires CMake 3.27.2 or newer. The client-only build does not require
Unreal Engine or a CARLA binary package. CI uses this integration on Linux and
Windows; the macOS release remains standalone. With Visual Studio generators,
configure only the Release configuration (`-DCMAKE_CONFIGURATION_TYPES=Release`)
and build with `--config Release`; CARLA 1.0's Python API configuration
generates a shared file that is not compatible with multiple configurations.

## Qt Version Selection

### Automatic Detection
CMakeLists.txt auto-detects Qt version in this order:
1. Qt 6 (preferred) - modern, better performance
2. Qt 5.15+ (fallback) - legacy support

### Force Qt Version
```bash
# Use Qt5
cmake .. -DQt5_FOUND=ON -DQt6_FOUND=OFF

# Use Qt6
cmake .. -DQt6_FOUND=ON -DQt5_FOUND=OFF
```

## Optional Features

### Vehicle Import (Assimp)
```bash
# Auto-fetch during build
cmake .. -DCARLA_STUDIO_FETCH_ASSIMP=ON
```

### LibCarla Integration
For full CARLA C++ API access:
```bash
cmake -S src -B app \
  -DCMAKE_BUILD_TYPE=Release \
  -DCARLA_DIR=/path/to/carla
```

### Joystick/Gamepad Support
Auto-detected if system has SDL2:
```bash
sudo apt install -y libsdl2-dev  # Ubuntu
brew install sdl2                 # macOS
```

## Build Issues & Solutions

### CMake Errors

**Error**: `Qt6 not found`
```bash
# Check Qt installation
qmake6 --version
# or
cmake .. -DCMAKE_PREFIX_PATH=$(brew --prefix qt)
```

**Error**: `3D modules missing`
```bash
# Ubuntu: additional Qt6 packages
sudo apt install -y qt6-3d-dev qt6-charts-dev qt6-positioning-dev

# macOS: Qt6 bundle includes 3D by default
```

### Linker Errors

**Error**: `undefined reference to OpenGL`
```bash
# Ubuntu
sudo apt install -y libopengl-dev mesa-common-dev

# Check OpenGL version
glxinfo | grep "OpenGL version"
```

**Error**: `Assimp not found`
```bash
# Use CMake fetch option
cmake .. -DCARLA_STUDIO_FETCH_ASSIMP=ON

# Or install system package
sudo apt install -y libassimp-dev  # Ubuntu
brew install assimp                # macOS
```

## Runtime Issues

### Sensor Preview Blank
- Requires OpenGL 3.3+ capable GPU
- On Linux: check `glxinfo -B | grep "OpenGL version"`
- On WSL2: enable GPU acceleration via `config` file

### Crashes on Startup
- Enable debug symbols: `cmake .. -DCMAKE_BUILD_TYPE=Debug`
- Run with logs: `./carla-studio 2>&1 | tee debug.log`
- Check dependencies: `ldd ./carla-studio` (Linux)

### Theme Issues
If GUI elements look corrupted:
```bash
# Reset QT settings
rm -rf ~/.config/QtProject/

# Force theme
./carla-studio --style=fusion
```

## Performance Optimization

### Build for Release
```bash
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-O3 -march=native"
cmake --build . -j$(nproc)
```

### Parallel Compilation
```bash
cmake --build . -j$(nproc)
```

## CI/CD Integration

GitHub Actions uses hosted Ubuntu 22.04 and 24.04 runners plus Windows runners
for pull-request checks. Both Linux versions and Windows resolve and build
against CARLA's latest stable release (1.0 or newer), building LibCarla's
`carla-client` target from source. A version tag
(`vX.Y.Z`) that matches `CARLA_STUDIO_VERSION` in `src/CMakeLists.txt` builds
and tests Linux, macOS, and Windows, then publishes one release asset per
platform. The Linux release asset is built on Ubuntu 22.04, the older CARLA
supported baseline, and CI also tests it on Ubuntu 24.04. The release workflow
resolves the CARLA tag once so Linux and Windows use the same source revision;
macOS remains standalone. It does not consume artifacts from CARLA's CI or
build the Unreal simulator.

- `carla-studio-linux-vX.Y.Z.tar.gz` contains the Linux executable, its `cfg`
  files, and license information. It links LibCarla; Qt runtime libraries are
  not bundled on Linux.
- `carla-studio-macos-vX.Y.Z.zip` contains the versioned `.app` bundle. The
  unversioned `carla-studio.app` symlink is not included. It is built standalone.
- `carla-studio-windows-vX.Y.Z.zip` contains the executable, Qt runtime
  dependencies, configuration, and license information. It links LibCarla,
  built from source with the MSVC 2022 toolchain.

The macOS `.app` is a directory bundle, so it must be archived to attach it as a
GitHub Release asset. The ZIP preserves the single app bundle; it is not an
additional app or installer.

The CARLA release tag used for a release is shown in the GitHub Release notes.

To publish a release after merging the version's changes:

```bash
git tag vX.Y.Z
git push origin vX.Y.Z
```

The repository must allow GitHub Actions to create releases with
`contents: write` permission. GitHub-hosted runner selection is configured in
the workflow with `runs-on`; repository contributors do not need to own the
organization to select hosted Linux, Windows, or macOS runners. Organization
policy may still restrict Actions or release permissions.

## Verification

### Quick Test
```bash
./build/bin/carla-studio --version
./build/bin/carla-studio --help
```

### Full Test
```bash
# Build with tests enabled
cmake .. -DBUILD_TESTS=ON
cmake --build . --target carla-studio-tests -j4
./build/bin/carla-studio-tests
```

---

For development and code structure, see [DEVELOP.md](DEVELOP.md).
