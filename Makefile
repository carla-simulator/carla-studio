.PHONY: all app test clean help _build _deploy _install_desktop

# Dynamic job count: every core the machine has, capped at ~2 GB RAM per job
# (floor 2) so small machines (CI runners, laptops) never run out of memory,
# while big machines use everything. Override with JOBS=N.
_CORES := $(shell nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 4)
_MEM_GB := $(shell awk '/MemTotal/{printf "%d", $$2/1048576}' /proc/meminfo 2>/dev/null || true)
ifeq ($(_MEM_GB),)
_MEM_GB := $(shell echo $$(( $$(sysctl -n hw.memsize 2>/dev/null || echo 17179869184) / 1073741824 )))
endif
_MEM_JOBS := $(shell j=$$(( $(_MEM_GB) / 2 )); [ $$j -lt 2 ] && j=2; echo $$j)
JOBS  ?= $(shell [ $(_CORES) -lt $(_MEM_JOBS) ] && echo $(_CORES) || echo $(_MEM_JOBS))
BUILD := $(CURDIR)/app

_OS   := $(shell uname -s 2>/dev/null || echo Windows_NT)
_ARCH := $(shell uname -m 2>/dev/null || echo x86_64)

ifeq ($(_OS), Linux)
  _PLATFORM := linux
  _EXT      :=
  _APP_EXT  :=
else ifeq ($(_OS), Darwin)
  _PLATFORM := macos
  _EXT      :=
  _APP_EXT  := .app
else
  _PLATFORM := windows
  _EXT      := .exe
  _APP_EXT  := .exe
endif

_STUDIO := carla-studio-$(_PLATFORM)-$(_ARCH)$(_APP_EXT)
_VERSION := $(shell sed -n 's/.*CARLA_STUDIO_VERSION "\([0-9.]*\)".*/\1/p' src/CMakeLists.txt | head -1)
ifeq ($(_OS), Darwin)
# macOS: one real bundle named after the version, and carla-studio.app as a link to it.
_STUDIO := carla-studio-v$(subst .,-,$(_VERSION)).app
endif
_CLI    := carla-studio-test-suite-$(_PLATFORM)-$(_ARCH)$(_EXT)

ifdef CARLA_DIR
_CARLA_ABS   := $(abspath $(CARLA_DIR))
_CARLA       := -DCARLA_DIR="$(_CARLA_ABS)"
# CARLA_BUILD_DIR moves the CARLA build tree (default <CARLA_DIR>/Build), e.g.
# off a filesystem without symlink support, which CARLA's dependencies need.
ifdef CARLA_BUILD_DIR
_CARLA_BUILD := $(abspath $(CARLA_BUILD_DIR))
_CARLA       += -DCARLA_BUILD_DIR="$(_CARLA_BUILD)"
else
_CARLA_BUILD := $(_CARLA_ABS)/Build
endif
_CARLA_LIB   := $(_CARLA_BUILD)/LibCarla/libcarla-client.a

# CARLA 1.0 build knobs, passed through when set.
#   CARLA_DLSS_SDK_PATH   NVIDIA DLSS SDK checkout, or "disabled"
#   CARLA_MAPS_TO_COOK    '+'-separated map package paths (default: Town01_Opt)
#   CARLA_PYTHON_VERSIONS ';'-separated X.Y list for the Python wheels
#   CARLA_RELEASE_VERSION version string the build reports (e.g. 1.0)
CARLA_MAPS_TO_COOK ?= /Game/Carla/Maps/Town01_Opt
# Client-only builds also build the Python API (CARLA_BUILD_PYTHON_API=OFF only
# works on trees where carla-client does not link Boost::python; ue5-dev-mac
# needs it ON). CARLA_PYTHON_EXECUTABLE pins the interpreter, e.g. python3.10 on macOS.
CARLA_BUILD_PYTHON_API ?= ON
_CARLA_PY := $(if $(CARLA_PYTHON_EXECUTABLE),-DPython_EXECUTABLE="$(CARLA_PYTHON_EXECUTABLE)" -DPython3_EXECUTABLE="$(CARLA_PYTHON_EXECUTABLE)")
_CARLA_1_0_FLAGS := -DCARLA_MAPS_TO_COOK="$(CARLA_MAPS_TO_COOK)" \
  $(if $(CARLA_DLSS_SDK_PATH),-DCARLA_DLSS_SDK_PATH="$(CARLA_DLSS_SDK_PATH)") \
  $(if $(CARLA_PYTHON_VERSIONS),-DCARLA_PYTHON_VERSIONS="$(CARLA_PYTHON_VERSIONS)") \
  $(if $(CARLA_RELEASE_VERSION),-DCARLA_RELEASE_VERSION="$(CARLA_RELEASE_VERSION)")

# macOS: same generator and toolchain as CARLA's own `cmake --preset Release`.
ifeq ($(_OS), Darwin)
_CARLA_CLIENT_PLATFORM := -G Ninja -DCMAKE_TOOLCHAIN_FILE="$(_CARLA_ABS)/CMake/Toolchain.cmake"
endif

ifdef UNREAL_DIR
# Full build: delegates to CarlaSetup.sh (same as `carla-studio build --engine`).
# Builds libcarla + UE5 simulator + shipping package in one shot.
_UNREAL_ABS      := $(abspath $(UNREAL_DIR))
_CARLA_SIM_STAMP := $(_CARLA_BUILD)/.carla-studio-setup-done

$(_CARLA_SIM_STAMP):
	CARLA_UNREAL_ENGINE_PATH="$(_UNREAL_ABS)" \
	cmake -S "$(CARLA_DIR)" -B "$(_CARLA_BUILD)" \
	  -DCMAKE_BUILD_TYPE=Release \
	  -DCMAKE_TOOLCHAIN_FILE="$(_CARLA_ABS)/CMake/Toolchain.cmake" $(if $(filter Darwin,$(_OS)),-G Ninja) \
	  -DCARLA_UNREAL_ENGINE_PATH="$(_UNREAL_ABS)" \
	  -DBUILD_CARLA_CLIENT=ON \
	  -DBUILD_CARLA_SERVER=ON \
	  -DBUILD_CARLA_UNREAL=ON \
	  -DBUILD_PYTHON_API=ON $(_CARLA_PY) \
	  -DENABLE_ROS2=OFF \
	  -DCARLA_UNREAL_PACKAGE_NO_COMPRESSION=ON \
	  $(_CARLA_1_0_FLAGS)
	CARLA_UNREAL_ENGINE_PATH="$(_UNREAL_ABS)" cmake --build "$(_CARLA_BUILD)" --target carla-client                  -j$(JOBS)
	CARLA_UNREAL_ENGINE_PATH="$(_UNREAL_ABS)" cmake --build "$(_CARLA_BUILD)" --target carla-unreal-package-shipping -j$(JOBS)
	@touch "$(_CARLA_SIM_STAMP)"

$(_CARLA_LIB): $(_CARLA_SIM_STAMP)

$(BUILD)/CMakeCache.txt: $(_CARLA_SIM_STAMP)
	cmake -S src -B "$(BUILD)" -DCMAKE_BUILD_TYPE=Release $(_CARLA)

else
# Client-only build: libcarla-client.a only, no UE5.
$(_CARLA_LIB):
	cmake -S "$(CARLA_DIR)" -B "$(_CARLA_BUILD)" \
	  -DCMAKE_BUILD_TYPE=Release $(_CARLA_CLIENT_PLATFORM) \
	  -DBUILD_CARLA_CLIENT=ON \
	  -DBUILD_CARLA_SERVER=OFF \
	  -DBUILD_PYTHON_API=$(CARLA_BUILD_PYTHON_API) $(_CARLA_PY) \
	  -DENABLE_ROS2=OFF
	cmake --build "$(_CARLA_BUILD)" --target carla-client -j$(JOBS)

$(BUILD)/CMakeCache.txt: $(_CARLA_LIB)
	cmake -S src -B "$(BUILD)" -DCMAKE_BUILD_TYPE=Release $(_CARLA)

endif

else
_CARLA :=

$(BUILD)/CMakeCache.txt:
	cmake -S src -B "$(BUILD)" -DCMAKE_BUILD_TYPE=Release $(_CARLA)

endif

ifdef CARLA_INSTALL_DIR
_CARLA += -DCARLA_INSTALL_DIR="$(CARLA_INSTALL_DIR)"
endif

_build: $(BUILD)/CMakeCache.txt
	@# a previous run leaves carla-studio.app as a link; rebuild it as a real bundle first
	@if [ -L "$(BUILD)/carla-studio.app" ]; then rm "$(BUILD)/carla-studio.app"; fi
	cmake --build "$(BUILD)" --target carla-studio -j$(JOBS)

ifeq ($(_PLATFORM), macos)
# Homebrew keeps some Qt frameworks (QtSvg, QtPdf, QtVirtualKeyboard, used by optional Qt plugins) in its
# own lib folder, which macdeployqt does not search by itself. The first pass copies the plugins (quietly,
# it cannot resolve those yet); the second one, given that folder, resolves and bundles them.
_BREW_LIB := $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)/lib
_deploy: _build
	@command -v macdeployqt >/dev/null 2>&1 \
	  && { macdeployqt "$(BUILD)/carla-studio.app" -verbose=0 >/dev/null 2>&1; \
	       macdeployqt "$(BUILD)/carla-studio.app" -libpath="$(_BREW_LIB)"; } \
	  || echo "[!] macdeployqt not found - Qt libs not bundled"
	@# macdeployqt bundles only the cocoa platform. Add Qt's offscreen platform too, so screenshot
	@# capture and the CLI automation also run where there is no window server (SSH, CI), then re-sign.
	@off=$$(ls "$$(dirname "$$(command -v macdeployqt)")"/../share/qt/plugins/platforms/libqoffscreen.dylib \
	        /opt/homebrew/share/qt/plugins/platforms/libqoffscreen.dylib \
	        /usr/local/share/qt/plugins/platforms/libqoffscreen.dylib 2>/dev/null | head -1); \
	if [ -n "$$off" ] && [ -d "$(BUILD)/carla-studio.app/Contents/PlugIns/platforms" ]; then \
	  cp -f "$$off" "$(BUILD)/carla-studio.app/Contents/PlugIns/platforms/" \
	  && codesign --force --deep --sign - "$(BUILD)/carla-studio.app" >/dev/null 2>&1 \
	  && echo "[deploy] added offscreen platform plugin"; \
	else echo "[!] offscreen platform plugin not found - capture needs a window server on this Mac"; fi
	@# ditto keeps the framework symlinks and the signature; cp -r would follow them and break the bundle.
	rm -rf "$(BUILD)/$(_STUDIO)" && ditto "$(BUILD)/carla-studio.app" "$(BUILD)/$(_STUDIO)"
	rm -rf "$(BUILD)/carla-studio.app" && ln -s "$(_STUDIO)" "$(BUILD)/carla-studio.app"

else ifeq ($(_PLATFORM), windows)
_deploy: _build
	@command -v windeployqt >/dev/null 2>&1 \
	  && windeployqt "$(BUILD)/carla-studio.exe" \
	  || echo "[!] windeployqt not found - Qt libs not bundled"
	cp "$(BUILD)/carla-studio.exe" "$(BUILD)/$(_STUDIO)"

else
_deploy: _build
	cp "$(BUILD)/carla-studio" "$(BUILD)/$(_STUDIO)"
endif

ifeq ($(_PLATFORM), linux)
_install_desktop:
	@mkdir -p "$(HOME)/.local/share/applications"
	@mkdir -p "$(HOME)/.local/share/icons/hicolor/scalable/apps"
	@mkdir -p "$(HOME)/.local/share/icons/hicolor/1024x1024/apps"
	@sed "s|Exec=carla-studio.*|Exec=$(BUILD)/$(_STUDIO)|" \
	  src/icons/linux/carla-studio.desktop \
	  > "$(HOME)/.local/share/applications/carla-studio.desktop"
	@cp src/icons/linux/hicolor/scalable/apps/carla-studio.svg \
	  "$(HOME)/.local/share/icons/hicolor/scalable/apps/carla-studio.svg"
	@cp src/icons/linux/hicolor/1024x1024/apps/carla-studio.png \
	  "$(HOME)/.local/share/icons/hicolor/1024x1024/apps/carla-studio.png"
	@update-icon-caches "$(HOME)/.local/share/icons/hicolor" 2>/dev/null || true
	@echo "[+] ~/.local/share/applications/carla-studio.desktop"
else
_install_desktop:
endif

.DEFAULT_GOAL := _release
_release: _deploy _install_desktop
	@find "$(BUILD)" -maxdepth 1 -mindepth 1 \
	  -not -name "$(_STUDIO)" \
	  -not -name "carla-studio$(_APP_EXT)" \
	  -not -name "cfg" \
	  -exec rm -rf {} + 2>/dev/null || true
	@echo ""
	@echo "[+] app/$(_STUDIO)"
	@echo "[+] app/carla-studio$(_APP_EXT)"

all: $(BUILD)/CMakeCache.txt
	cmake --build "$(BUILD)" --target carla-studio -j$(JOBS)
	cmake --build "$(BUILD)" --target test-suite   -j$(JOBS)
	cp "$(BUILD)/carla-studio$(_EXT)"                "$(BUILD)/$(_STUDIO)"
	cp "$(BUILD)/carla-studio-test-suite$(_EXT)" "$(BUILD)/$(_CLI)"
	@find "$(BUILD)" -maxdepth 1 -mindepth 1 \
	  -not -name "$(_STUDIO)" \
	  -not -name "carla-studio$(_APP_EXT)" \
	  -not -name "$(_CLI)" \
	  -not -name "cfg" \
	  -exec rm -rf {} + 2>/dev/null || true
	@echo ""
	@echo "[+] app/$(_STUDIO)"
	@echo "[+] app/$(_CLI)"

app: $(BUILD)/CMakeCache.txt
	cmake --build "$(BUILD)" --target carla-studio -j$(JOBS)

# Over SSH / in CI there is no display, and the documentation-screenshot step then aborts with
# "no Qt platform plugin could be initialized": render off-screen unless the caller chose a platform.
ifeq ($(_OS), Linux)
_QPA := $(if $(or $(DISPLAY),$(WAYLAND_DISPLAY),$(QT_QPA_PLATFORM)),,QT_QPA_PLATFORM=offscreen)
endif

test: $(BUILD)/CMakeCache.txt
	cmake --build "$(BUILD)" --target carla-studio -j$(JOBS)
	cmake --build "$(BUILD)" --target test-suite   -j$(JOBS)
ifdef UNREAL_DIR
	@# looked up here, not while make parses the file: on a clean build the package did not exist then
	@sim_root="$$(find "$(_CARLA_BUILD)/Package" -maxdepth 2 \( -name "CarlaUnreal-Linux-Shipping" \
	    -o -name "CarlaUnreal.sh" -o -name "CarlaUE5.sh" -o -name "CarlaUE4.sh" \) -printf '%h\n' 2>/dev/null | head -1)"; \
	[ -z "$$sim_root" ] || export CARLA_SIM_ROOT="$$sim_root"; \
	$(_QPA) "$(BUILD)/carla-studio-test-suite$(_EXT)" --update-documentation
else
	$(_QPA) "$(BUILD)/carla-studio-test-suite$(_EXT)" --update-documentation
endif

clean:
	rm -rf "$(BUILD)"
ifeq ($(_PLATFORM), linux)
	@rm -f "$(HOME)/.local/share/applications/carla-studio.desktop"
	@rm -f "$(HOME)/.local/share/icons/hicolor/scalable/apps/carla-studio.svg"
	@rm -f "$(HOME)/.local/share/icons/hicolor/1024x1024/apps/carla-studio.png"
	@update-icon-caches "$(HOME)/.local/share/icons/hicolor" 2>/dev/null || true
endif

help:
	@echo "Usage: make [target] [CARLA_DIR=<path>] [UNREAL_DIR=<path>] [JOBS=N]"
	@echo ""
	@echo "Targets:"
	@echo "  make             build + keep only carla-studio binary (default)"
	@echo "                   → app/$(_STUDIO)"
	@echo "                   → app/carla-studio$(_APP_EXT)"
	@echo "  make all         build everything + keep all binaries in app/"
	@echo "                   → app/$(_STUDIO)"
	@echo "                   → app/$(_CLI)"
	@echo "  make app         build carla-studio only (no rename/prune)"
	@echo "  make test        build + run full test suite"
	@echo "  make clean       remove app/ and uninstall .desktop entry (Linux)"
	@echo ""
	@echo "  CARLA_DIR=<path>   link against CARLA source tree (builds libcarla-client.a)"
	@echo "  CARLA_BUILD_DIR=<path>  CARLA build tree (default CARLA_DIR/Build)"
	@echo "  CARLA_DLSS_SDK_PATH=<path|disabled>  DLSS SDK (CARLA 1.0, full build)"
	@echo "  CARLA_MAPS_TO_COOK=<maps>  '+'-separated maps to cook (default Town01_Opt)"
	@echo "  UNREAL_DIR=<path>  also build full UE5 simulator + shipping package"
	@echo "                     requires CARLA_DIR; builds carla-unreal-package-shipping"
	@echo "                     simulator lands at CARLA_DIR/Build/Package/Carla-*-Linux-Shipping/"
	@echo "                     test target sets CARLA_SIM_ROOT automatically"
	@echo "  JOBS=N             parallel build jobs (default: dynamic, all cores capped by ~2 GB RAM per job)"
