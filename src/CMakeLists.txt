if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required (VERSION 3.16)
  if (CARLA_DIR)
    project (carla_studio_app LANGUAGES C CXX ASM)
  else ()
    project (carla_studio_app LANGUAGES CXX)
  endif ()
  get_filename_component (CARLA_WORKSPACE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
endif ()

# A LibCarla already built under CARLA_BUILD_DIR (default CARLA_DIR/Build) is linked as is, further
# below. Otherwise (Windows, or a fresh checkout) CARLA's client is built as part of this project.
set (_carla_prebuilt_dir "${CARLA_BUILD_DIR}")
if (NOT _carla_prebuilt_dir)
  set (_carla_prebuilt_dir "${CARLA_DIR}/Build")
endif ()
if (CARLA_DIR AND NOT TARGET carla-client AND NOT EXISTS "${_carla_prebuilt_dir}/LibCarla/libcarla-client.a")
  if (NOT IS_DIRECTORY "${CARLA_DIR}" OR
      NOT EXISTS "${CARLA_DIR}/CMakeLists.txt" OR
      NOT IS_DIRECTORY "${CARLA_DIR}/LibCarla")
    message (FATAL_ERROR "CARLA_DIR must point to a CARLA source tree: ${CARLA_DIR}")
  endif ()
  if (CMAKE_VERSION VERSION_LESS 3.27.2)
    message (FATAL_ERROR "Building with CARLA 1.0 requires CMake 3.27.2 or newer.")
  endif ()

  set (BUILD_CARLA_CLIENT ON CACHE BOOL "" FORCE)
  set (BUILD_CARLA_SERVER OFF CACHE BOOL "" FORCE)
  set (BUILD_LIBCARLA_TESTS OFF CACHE BOOL "" FORCE)
  set (BUILD_PYTHON_API ON CACHE BOOL "" FORCE)
  set (BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set (BUILD_CARLA_UNREAL OFF CACHE BOOL "" FORCE)
  set (BUILD_OSM_WORLD_RENDERER OFF CACHE BOOL "" FORCE)
  set (ENABLE_ROS2 OFF CACHE BOOL "" FORCE)
  set (INSTALL_LIBCARLA OFF CACHE BOOL "" FORCE)

  add_subdirectory ("${CARLA_DIR}" "${CMAKE_BINARY_DIR}/carla")
  if (NOT TARGET carla-client)
    message (FATAL_ERROR "CARLA_DIR did not define the carla-client target.")
  endif ()
  if (WIN32 AND TARGET zlibstatic)
    get_target_property (_carla_zlib_binary_dir zlibstatic BINARY_DIR)
    if (_carla_zlib_binary_dir)
      # CARLA 1.0 links zlib from this flat path; Visual Studio normally adds a
      # configuration subdirectory that would leave the linker's path missing.
      foreach (_config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        set_target_properties (zlibstatic PROPERTIES
          "ARCHIVE_OUTPUT_DIRECTORY_${_config}" "${_carla_zlib_binary_dir}"
        )
      endforeach ()
    endif ()
  endif ()
  set_property (TARGET carla-client PROPERTY SYSTEM TRUE)
endif ()

set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

if (MSVC)
  add_compile_options (/W4 /WX /wd4068
    /GS /sdl /guard:cf)
else ()
  add_compile_options (
    -Wall -Wextra -Werror
    -Wno-unused-result -Wno-missing-field-initializers
    -Wshadow -Wconversion -Wsign-conversion
    -Wundef -Wnull-dereference -Wformat=2
    -fstack-protector-all
    -fno-omit-frame-pointer
  )
  if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options (-fsanitize=address,undefined)
    add_link_options   (-fsanitize=address,undefined)
  else ()
    add_compile_options (-D_FORTIFY_SOURCE=2)
  endif ()
  if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_link_options (
      -Wl,-z,relro
      -Wl,-z,now
      -Wl,-z,noexecstack
    )
  endif ()
  if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_compile_options (-fstack-clash-protection)
    if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|i[3-9]86)$")
      add_compile_options (-fcf-protection=full)
    endif ()
  endif ()
endif ()

# -----------------------------------------------------------------------------
# CARLA Studio versioning (semantic - bump per the rules in CHANGELOG.md):
#   MAJOR (X.0.0) for incompatible API / breaking overhauls
#   MINOR (0.Y.0) for backward-compatible new features
#   PATCH (0.0.Z) for backward-compatible bug fixes
# Version is exported as a compile-time #define so the GUI can show it in the
# top-right of the menu bar without needing a separate header. The value here
# is the source of truth - bump in lockstep with the matching CHANGELOG.md
# entry sitting next to this file.
# -----------------------------------------------------------------------------
set (CARLA_STUDIO_VERSION "1.10.0")

if (NOT COMMAND carla_message)
  function (carla_message msg)
    message (STATUS "CARLA: ${msg}")
  endfunction ()
endif ()

if (NOT COMMAND carla_warning)
  function (carla_warning msg)
    message (WARNING "${msg}")
  endfunction ()
endif ()

if (NOT COMMAND carla_add_executable)
  function (carla_add_executable target _description)
    add_executable (${target} ${ARGN})
  endfunction ()
endif ()

option (CARLA_STUDIO_FETCH_ASSIMP
        "Fetch + build Assimp at configure time for multi-format mesh ingest in CarlaStudio."
        OFF)

if (DEFINED CARLA_DIR AND NOT DEFINED CARLA_BUILD_DIR)
  set (CARLA_BUILD_DIR "${CARLA_DIR}/Build")
endif ()

if (DEFINED CARLA_BUILD_DIR AND NOT TARGET carla-client)
  set (_cbd "${CARLA_BUILD_DIR}")
  set (_libcarla_a "${_cbd}/LibCarla/libcarla-client.a")
  if (NOT EXISTS "${_libcarla_a}")
    carla_warning ("CARLA_BUILD_DIR=${_cbd}: libcarla-client.a not found; LibCarla disabled.")
  else ()
    if (DEFINED CARLA_DIR)
      # Out-of-tree or preset build dirs (e.g. Build/Release) are not <root>/Build.
      get_filename_component (_carla_root "${CARLA_DIR}" ABSOLUTE)
    else ()
      get_filename_component (_carla_root "${_cbd}/.." ABSOLUTE)
    endif ()
    set (_boost_src  "${_cbd}/_deps/boost-src")
    set (_boost_bld  "${_cbd}/_deps/boost-build/libs")
    set (_rpclib_src "${_cbd}/_deps/rpclib-src")
    set (_rpclib_a   "${_cbd}/_deps/rpclib-build/librpc.a")
    set (_png_a      "${_cbd}/_deps/libpng-build/libpng16.a")
    set (_zlib_a     "${_cbd}/_deps/zlib-build/libz.a")

    file (GLOB _boost_lib_incs "${_boost_src}/libs/*/include")
    file (GLOB _boost_numeric_incs "${_boost_src}/libs/numeric/*/include")
    file (GLOB _boost_compiled_libs "${_boost_bld}/*/libboost_*.a")

    add_library (carla-client STATIC IMPORTED GLOBAL)
    set_target_properties (carla-client PROPERTIES
      IMPORTED_LOCATION "${_libcarla_a}"
      INTERFACE_INCLUDE_DIRECTORIES
        "${_carla_root}/LibCarla/source;${_boost_lib_incs};${_boost_numeric_incs};${_rpclib_src}/include;${_rpclib_src}/dependencies/include"
      INTERFACE_COMPILE_DEFINITIONS
        "BOOST_ATOMIC_NO_LIB;BOOST_ATOMIC_STATIC_LINK;\
BOOST_CHRONO_NO_LIB;BOOST_CHRONO_STATIC_LINK;\
BOOST_CONTAINER_NO_LIB;BOOST_CONTAINER_STATIC_LINK;\
BOOST_COROUTINE_NO_LIB;BOOST_COROUTINE_STATIC_LINK;\
BOOST_DATE_TIME_NO_LIB;BOOST_DATE_TIME_STATIC_LINK;\
BOOST_FILESYSTEM_NO_LIB;BOOST_FILESYSTEM_STATIC_LINK=1;\
BOOST_RANDOM_NO_LIB;BOOST_RANDOM_STATIC_LINK;\
BOOST_SERIALIZATION_NO_LIB;BOOST_SERIALIZATION_STATIC_LINK;\
BOOST_THREAD_NO_LIB;BOOST_THREAD_STATIC_LINK;BOOST_THREAD_USE_LIB;\
LIBCARLA_IMAGE_SUPPORT_PNG=1;\
RPCLIB_LINUX;RPCLIB_MSGPACK=clmdep_msgpack"
      INTERFACE_LINK_LIBRARIES
        "${_rpclib_a};${_boost_compiled_libs};\
${_cbd}/_deps/recastnavigation-build/DetourCrowd/libDetourCrowd.a;\
${_cbd}/_deps/recastnavigation-build/Detour/libDetour.a;\
${_cbd}/_deps/recastnavigation-build/Recast/libRecast.a;\
${_png_a};${_zlib_a}"
    )
    carla_message ("LibCarla integration enabled (CARLA_BUILD_DIR=${_cbd})")
  endif ()
endif ()

if (CARLA_STUDIO_FETCH_ASSIMP)
  include (FetchContent)
  set (ASSIMP_BUILD_TESTS         OFF CACHE BOOL "" FORCE)
  set (ASSIMP_BUILD_ASSIMP_TOOLS  OFF CACHE BOOL "" FORCE)
  set (ASSIMP_INSTALL             OFF CACHE BOOL "" FORCE)
  set (ASSIMP_BUILD_ZLIB          ON  CACHE BOOL "" FORCE)
  set (BUILD_SHARED_LIBS          OFF CACHE BOOL "" FORCE)
  FetchContent_Declare (
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG        v5.4.3
    GIT_SHALLOW    TRUE
  )
  FetchContent_MakeAvailable (assimp)
  carla_message ("CARLA Studio: Assimp fetched and configured (multi-format mesh ingest enabled).")
endif ()

set (CARLA_STUDIO_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set (CARLA_STUDIO_RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/icons")
set (CARLA_STUDIO_APP_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/carla_studio.cpp")
set (CARLA_STUDIO_APP_TEST_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/tests/carla_studio_app_test.cpp")
set (CARLA_STUDIO_QRC "${CMAKE_CURRENT_SOURCE_DIR}/icons/carla-studio.qrc")

find_package (Qt6 COMPONENTS Widgets Core Concurrent Network QUIET)
if (Qt6_FOUND)
  set (CARLA_STUDIO_QT_VERSION 6)
  set (CARLA_STUDIO_QT_WIDGETS_TARGET Qt6::Widgets)
  set (CARLA_STUDIO_QT_CORE_TARGET Qt6::Core)
  set (CARLA_STUDIO_QT_CONCURRENT_TARGET Qt6::Concurrent)
  set (CARLA_STUDIO_QT_NETWORK_TARGET Qt6::Network)
  set (CARLA_STUDIO_QT_GUI_TARGET Qt6::Gui)
  find_package (Qt6 COMPONENTS Gamepad Test QUIET)
  find_package (Qt6 COMPONENTS 3DCore 3DRender 3DInput 3DExtras QUIET)
  if (TARGET Qt6::3DCore AND TARGET Qt6::3DRender
      AND TARGET Qt6::3DInput AND TARGET Qt6::3DExtras)
    set (CARLA_STUDIO_QT3D_AVAILABLE TRUE)
    set (CARLA_STUDIO_QT_3D_TARGETS
      Qt6::3DCore Qt6::3DRender Qt6::3DInput Qt6::3DExtras)
  endif ()
else ()
  find_package (Qt5 COMPONENTS Widgets Core Concurrent Network QUIET)
  if (NOT Qt5_FOUND)
    message (WARNING
      "CARLA Studio: Qt6 (Widgets/Core/Concurrent/Network) and Qt5 (Widgets/Core/Concurrent/Network) "
      "were both not found. Skipping CarlaStudio build. Install Qt to enable.")
    return ()
  endif ()
  set (CARLA_STUDIO_QT_VERSION 5)
  set (CARLA_STUDIO_QT_WIDGETS_TARGET Qt5::Widgets)
  set (CARLA_STUDIO_QT_CORE_TARGET Qt5::Core)
  set (CARLA_STUDIO_QT_CONCURRENT_TARGET Qt5::Concurrent)
  set (CARLA_STUDIO_QT_NETWORK_TARGET Qt5::Network)
  set (CARLA_STUDIO_QT_GUI_TARGET Qt5::Gui)
  find_package (Qt5 COMPONENTS Gamepad Test QUIET)
  find_package (Qt5 COMPONENTS 3DCore 3DRender 3DInput 3DExtras QUIET)
  if (TARGET Qt5::3DCore AND TARGET Qt5::3DRender
      AND TARGET Qt5::3DInput AND TARGET Qt5::3DExtras)
    set (CARLA_STUDIO_QT3D_AVAILABLE TRUE)
    set (CARLA_STUDIO_QT_3D_TARGETS
      Qt5::3DCore Qt5::3DRender Qt5::3DInput Qt5::3DExtras)
  endif ()
endif ()

carla_message ("CARLA Building CarlaStudio application (top-layer app module)")

add_library (
  carla-studio-core STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/core/studio_app_context.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/sensors/camera_presets.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/sensors/bandwidth_shares.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/testplans/test_plans.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/testplans/adas_scenarios.cpp
)

target_include_directories (
  carla-studio-core PUBLIC
  ${CARLA_STUDIO_SOURCE_DIR}
)

target_link_libraries (
  carla-studio-core PUBLIC
  ${CARLA_STUDIO_QT_CORE_TARGET}
)

# Cross-cutting helpers: hardware probes (ResourceFit), storage volume
# enumeration, license/resource extraction. Pure-Qt, no LibCarla coupling,
# no external-system glue - that lives under integrations/ instead.
add_library (
  carla-studio-utils STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/utils/resource_fit.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/utils/system_stats.cpp
)

target_include_directories (
  carla-studio-utils PUBLIC
  ${CARLA_STUDIO_SOURCE_DIR}
)

target_link_libraries (
  carla-studio-utils PUBLIC
  ${CARLA_STUDIO_QT_CORE_TARGET}
)
if (WIN32)
  # Process list (Toolhelp32, GetProcessMemoryInfo) and network interfaces (GetIfTable2, inet_pton).
  target_link_libraries (carla-studio-utils PUBLIC psapi iphlpapi ws2_32)
endif ()

# Code generation from editable templates (sensor rig scripts, DBC codecs). The templates under
# codegen/templates are plain files users can copy and edit; they are built into Studio here as
# raw string literals, regenerated whenever a template changes.
set (CARLA_STUDIO_CODEGEN_TEMPLATE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/codegen/templates")
file (GLOB_RECURSE CARLA_STUDIO_CODEGEN_TEMPLATES
  RELATIVE "${CARLA_STUDIO_CODEGEN_TEMPLATE_DIR}"
  "${CARLA_STUDIO_CODEGEN_TEMPLATE_DIR}/*")
list (SORT CARLA_STUDIO_CODEGEN_TEMPLATES)
set (_codegen_embedded "// Generated by CMake from src/codegen/templates; do not edit.\n")
string (APPEND _codegen_embedded "#include \"codegen/templates_embedded.h\"\n\n")
string (APPEND _codegen_embedded "namespace studio::codegen {\n\n")
string (APPEND _codegen_embedded "const std::vector<EmbeddedTemplate> &embeddedTemplates() {\n")
string (APPEND _codegen_embedded "  static const std::vector<EmbeddedTemplate> templates = {\n")
foreach (_tpl IN LISTS CARLA_STUDIO_CODEGEN_TEMPLATES)
  file (READ "${CARLA_STUDIO_CODEGEN_TEMPLATE_DIR}/${_tpl}" _tpl_body)
  string (APPEND _codegen_embedded "    {\"${_tpl}\", R\"CSTPL(${_tpl_body})CSTPL\"},\n")
  set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CARLA_STUDIO_CODEGEN_TEMPLATE_DIR}/${_tpl}")
endforeach ()
string (APPEND _codegen_embedded "  };\n  return templates;\n}\n\n}  // namespace studio::codegen\n")
set (_codegen_embedded_cpp "${CMAKE_CURRENT_BINARY_DIR}/codegen_templates_embedded.cpp")
file (WRITE "${_codegen_embedded_cpp}.tmp" "${_codegen_embedded}")
configure_file ("${_codegen_embedded_cpp}.tmp" "${_codegen_embedded_cpp}" COPYONLY)

add_library (
  carla-studio-codegen STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/codegen/template_engine.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/codegen/codegen.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/codegen/codegen_cli.cpp
  ${_codegen_embedded_cpp}
)
target_include_directories (carla-studio-codegen PUBLIC ${CARLA_STUDIO_SOURCE_DIR})
target_link_libraries (carla-studio-codegen PUBLIC ${CARLA_STUDIO_QT_CORE_TARGET})

# Game controllers: platform-neutral state/mapping/evdev decoding plus one thin
# backend per OS (GameController.framework on macOS, evdev + legacy js on
# Linux). Pure Qt Core, no external library.
if (APPLE)
  enable_language (OBJCXX)
endif ()

add_library (
  carla-studio-input STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad_mapping.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad_evdev.cpp
)

if (APPLE)
  target_sources (carla-studio-input PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad_backend_mac.mm)
  set_source_files_properties (
    ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad_backend_mac.mm PROPERTIES
    COMPILE_OPTIONS "-fobjc-arc")
  target_link_libraries (carla-studio-input PUBLIC
    "-framework GameController" "-framework Foundation")
elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_sources (carla-studio-input PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad_backend_linux.cpp)
elseif (WIN32)
  target_sources (carla-studio-input PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad_backend_windows.cpp)
else ()
  target_sources (carla-studio-input PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/input/gamepad_backend_null.cpp)
endif ()

set_target_properties (
  carla-studio-input PROPERTIES
  AUTOMOC ON
)

target_include_directories (
  carla-studio-input PUBLIC
  ${CARLA_STUDIO_SOURCE_DIR}
)

target_link_libraries (
  carla-studio-input PUBLIC
  ${CARLA_STUDIO_QT_CORE_TARGET}
)

# External-system glue: Hugging Face auth/API, Brev CLI wrapper, uv env
# manager, third-party tool registry, JSON-driven launch dispatcher. Each
# module here knows about ONE external system and stays narrowly scoped.
# Generic helpers belong in carla-studio-utils.
add_library (
  carla-studio-integ STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/integrations/hf/hugging_face.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/integrations/auth/github_auth.cpp
)

target_include_directories (
  carla-studio-integ PUBLIC
  ${CARLA_STUDIO_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/integrations/hf
  ${CMAKE_CURRENT_SOURCE_DIR}/integrations/auth
)

target_link_libraries (
  carla-studio-integ PUBLIC
  ${CARLA_STUDIO_QT_CORE_TARGET}
  carla-studio-utils
)

add_library (
  carla-studio-setup-wizard STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/setup/patch_apply.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/setup/prereq_probe.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/setup/setup_wizard_dialog.cpp
)

set_target_properties (
  carla-studio-setup-wizard PROPERTIES
  AUTOMOC ON
)

target_include_directories (
  carla-studio-setup-wizard PUBLIC
  ${CARLA_STUDIO_SOURCE_DIR}
)

# Where this Studio was built from, so the wizard can rebuild Studio against a CARLA tree it just built.
target_compile_definitions (
  carla-studio-setup-wizard PRIVATE
  "CARLA_STUDIO_REPO_ROOT=\"${CMAKE_CURRENT_SOURCE_DIR}/..\""
)

target_link_libraries (
  carla-studio-setup-wizard PUBLIC
  ${CARLA_STUDIO_QT_WIDGETS_TARGET}
  ${CARLA_STUDIO_QT_NETWORK_TARGET}
  carla-studio-integ     # the sign-in buttons store their tokens through it
  carla-studio-utils     # the build monitor's CPU, memory and GPU readings
)

add_library (
  carla-studio-vehicle-import STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/import_mode.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/kit_bundler.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/merged_spec_builder.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/import_pipeline.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/canonicalizer.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/cook_step.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/mesh_aabb.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/mesh_analysis.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/mesh_geometry.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/blender_calibration.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/name_sanitizer.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/spec_applicator.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/vehicle_spec.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/obj_sanitizer.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/importer_client.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/editor_process.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/bp_autopicker.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/vehicle_import_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/vehicle_import_container.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/vehicle_preview_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/vehicle_preview_window.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/mesh_preview_renderer.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/carla_spawn.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/plugin_setup.cpp
)

set_target_properties (
  carla-studio-vehicle-import PROPERTIES
  AUTOMOC ON
)

target_include_directories (
  carla-studio-vehicle-import PUBLIC
  ${CARLA_STUDIO_SOURCE_DIR}
)

target_link_libraries (
  carla-studio-vehicle-import PUBLIC
  ${CARLA_STUDIO_QT_WIDGETS_TARGET}
  ${CARLA_STUDIO_QT_CONCURRENT_TARGET}
  ${CARLA_STUDIO_QT_NETWORK_TARGET}
)

# Qt3D for the in-Studio vehicle preview viewer (VehiclePreviewPage). The
# viewer renders the source mesh on a calibration grid before any Unreal
# import - orientation, scale, and wheel-marker checks happen here.
if (CARLA_STUDIO_QT_VERSION EQUAL 6)
  find_package (Qt6 COMPONENTS 3DCore 3DRender 3DInput 3DExtras QUIET)
  if (TARGET Qt6::3DCore AND TARGET Qt6::3DRender AND TARGET Qt6::3DInput AND TARGET Qt6::3DExtras)
    target_sources (carla-studio-vehicle-import PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/view_gizmo.cpp)
    target_link_libraries (carla-studio-vehicle-import PUBLIC
      Qt6::3DCore Qt6::3DRender Qt6::3DInput Qt6::3DExtras)
    target_compile_definitions (carla-studio-vehicle-import PUBLIC CARLA_STUDIO_WITH_QT3D)
    carla_message ("Qt6 3D modules linked; vehicle preview Qt3D viewer enabled.")
  else ()
    carla_message ("Qt6 3D modules not found; vehicle preview viewer will be a stub.")
  endif ()
else ()
  carla_message ("Qt5 path: vehicle preview viewer not built (Qt5 3D not wired).")
endif ()

# ---------------------------------------------------------------------------
# Standalone CARLA client integration.
# When CARLA_DIR is set and the carla-client target was not already provided by
# a parent CMakeLists (CARLA workspace root build), look for a pre-installed
# Carla package at <CARLA_DIR>/install and wire it in as an INTERFACE target.
# The install layout is created on the CARLA host with:
#   cmake --install <CARLA_DIR>/Build/LibCarla --prefix <CARLA_DIR>/install
# Then rsynced locally. Vendored static deps live under install/lib/vendored/.
# ---------------------------------------------------------------------------
if (DEFINED CARLA_DIR AND NOT TARGET carla-client)
  # CARLA_INSTALL_DIR can override the default <CARLA_DIR>/install to point to
  # an alternative install prefix (e.g., a GCC-built variant instead of clang).
  if (DEFINED CARLA_INSTALL_DIR)
    set (_carla_install "${CARLA_INSTALL_DIR}")
  else ()
    set (_carla_install "${CARLA_DIR}/install")
  endif ()
  find_package (Carla CONFIG QUIET PATHS "${_carla_install}" NO_DEFAULT_PATH)
  if (TARGET Carla::carla-client)
    # Wrap in a plain INTERFACE target so we can attach extra link deps.
    add_library (carla-client INTERFACE)
    target_link_libraries (carla-client INTERFACE Carla::carla-client)

    # Vendored static deps that libcarla-client.a was linked against.
    set (_v "${_carla_install}/lib/vendored")
    foreach (_dep
      "${_v}/librpc.a"
      "${_v}/libz.a"
      "${_v}/libpng16.a"
      "${_v}/boost/filesystem/libboost_filesystem.a"
      "${_v}/boost/system/libboost_system.a"
      "${_v}/boost/thread/libboost_thread.a"
      "${_v}/boost/chrono/libboost_chrono.a"
      "${_v}/boost/atomic/libboost_atomic.a"
      "${_v}/boost/serialization/libboost_serialization.a"
      "${_v}/boost/context/libboost_context.a"
      "${_v}/boost/random/libboost_random.a"
      "${_v}/boost/date_time/libboost_date_time.a"
      "${_v}/boost/container/libboost_container.a"
      "${_v}/boost/graph/libboost_graph.a"
      "${_v}/recast/Detour/libDetour.a"
      "${_v}/recast/DetourCrowd/libDetourCrowd.a"
      "${_v}/recast/Recast/libRecast.a"
    )
      if (EXISTS "${_dep}")
        target_link_libraries (carla-client INTERFACE "${_dep}")
      endif ()
    endforeach ()

    # System deps pulled in by libcarla-client / boost::thread on Linux.
    find_package (Threads REQUIRED)
    target_link_libraries (carla-client INTERFACE Threads::Threads dl)

    # Include dirs: carla headers (from install) + unified boost + rpclib.
    # Boost headers may live either as a unified tree under install/include/boost
    # (rsynced from remote) or in the original FetchContent source layout at
    # Build/_deps/boost-src/libs/*/include.  Both are tried so the CMakeLists
    # works identically for local and remote builds.
    set (_boost_install_inc "${_carla_install}/include")
    set (_boost_src_libs    "${CARLA_DIR}/Build/_deps/boost-src/libs")
    set (_rpclib_src_inc    "${CARLA_DIR}/Build/_deps/rpclib-src/include")

    set (_extra_incs "")
    if (EXISTS "${_boost_install_inc}/boost")
      list (APPEND _extra_incs "${_boost_install_inc}")
    elseif (EXISTS "${_boost_src_libs}")
      file (GLOB _boost_lib_incs LIST_DIRECTORIES true "${_boost_src_libs}/*/include")
      list (APPEND _extra_incs ${_boost_lib_incs})
    endif ()
    if (EXISTS "${_rpclib_src_inc}")
      list (APPEND _extra_incs "${_rpclib_src_inc}")
    elseif (EXISTS "${_boost_install_inc}/rpc")
      list (APPEND _extra_incs "${_boost_install_inc}")
    endif ()

    target_include_directories (carla-client INTERFACE
      "${_carla_install}/include"
      ${_extra_incs}
    )

    carla_message ("Carla standalone client wired in from ${_carla_install}")
  else ()
    carla_warning ("CARLA_DIR=${CARLA_DIR} set but no Carla package found at ${_carla_install}; carla-client unavailable.")
  endif ()
endif ()

if (TARGET carla-client)
  target_link_libraries (carla-studio-vehicle-import PUBLIC carla-client)
  target_compile_definitions (carla-studio-vehicle-import PUBLIC CARLA_STUDIO_WITH_LIBCARLA)
endif ()

if (CARLA_STUDIO_FETCH_ASSIMP AND TARGET assimp)
  target_link_libraries (carla-studio-vehicle-import PUBLIC assimp)
  target_compile_definitions (carla-studio-vehicle-import PUBLIC CARLA_STUDIO_WITH_ASSIMP)
endif ()

# Platform-specific icon resources that live alongside the executable sources.
set (CARLA_STUDIO_PLATFORM_SOURCES "")

if (WIN32)
  # Windows: compile the .rc referencing carla-studio.ico into the executable.
  set (CARLA_STUDIO_WIN32_RC "${CARLA_STUDIO_RESOURCE_DIR}/windows/carla-studio.rc")
  set_source_files_properties (
    ${CARLA_STUDIO_WIN32_RC} PROPERTIES
    COMPILE_FLAGS "/I\"${CARLA_STUDIO_RESOURCE_DIR}/windows\""
  )
  list (APPEND CARLA_STUDIO_PLATFORM_SOURCES ${CARLA_STUDIO_WIN32_RC})
endif ()

if (APPLE)
  # macOS: bundle the .icns inside the .app; set_source_files_properties
  # routes the file to Contents/Resources and MACOSX_BUNDLE_ICON_FILE gives it
  # to the bundle's Info.plist.
  set (CARLA_STUDIO_MACOS_ICNS "${CARLA_STUDIO_RESOURCE_DIR}/macos/carla-studio.icns")
  set_source_files_properties (
    ${CARLA_STUDIO_MACOS_ICNS} PROPERTIES
    MACOSX_PACKAGE_LOCATION "Resources"
  )
  list (APPEND CARLA_STUDIO_PLATFORM_SOURCES ${CARLA_STUDIO_MACOS_ICNS})
endif ()

set (CARLA_STUDIO_CALIBRATION_SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/calibration/calibration_scene.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/calibration/calibration_scene.h
)
if (NOT CARLA_STUDIO_QT3D_AVAILABLE)
  set (CARLA_STUDIO_CALIBRATION_SOURCES "")
endif ()

carla_add_executable (
  carla-studio
  "Build the CARLA Studio main application."
  WIN32            # MACOSX_BUNDLE is applied via property below (keeps CMake < 3.16 compat path consistent)
  ${CARLA_STUDIO_APP_SOURCE}
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/import_test_cli.cpp
  ${CARLA_STUDIO_QRC}
  ${CARLA_STUDIO_PLATFORM_SOURCES}
  ${CARLA_STUDIO_CALIBRATION_SOURCES}
)

set_target_properties (
  carla-studio PROPERTIES
  AUTOMOC ON
  AUTORCC ON
)

if (APPLE)
  set_target_properties (
    carla-studio PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "CARLA Studio"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.carla-simulator.CarlaStudio"
    MACOSX_BUNDLE_ICON_FILE "carla-studio.icns"
  )
endif ()

target_link_libraries (
  carla-studio PUBLIC
  ${CARLA_STUDIO_QT_WIDGETS_TARGET}
  carla-studio-core
  carla-studio-utils
  carla-studio-codegen
  carla-studio-input
  carla-studio-integ
  carla-studio-vehicle-import
  carla-studio-setup-wizard
)

# Export version as a compile-time string. Quoted-stringify so the source can
# use it directly as a string literal (`CARLA_STUDIO_VERSION_STRING`).
target_compile_definitions (
  carla-studio PRIVATE
  "CARLA_STUDIO_VERSION_STRING=\"${CARLA_STUDIO_VERSION}\""
)

target_sources (carla-studio PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/cleanup_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/setup_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/start_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/stop_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/maps_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/interfaces/sensor_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/interfaces/adas_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/testplans/adas_runner.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/interfaces/actuate_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/healthcheck_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/cosim_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/preview_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/scenario_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/keepalive_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/interfaces/camera_cli.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/sensors/bandwidth_bar.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/core/stack_cli.cpp
)

if (APPLE)
  # The static libraries reference each other, so the linker sees some twice; that is intended.
  target_link_options (carla-studio PRIVATE -Wl,-no_warn_duplicate_libraries)
endif ()

if (APPLE)
  # Inside a .app, Contents/MacOS may only hold signed code; data goes to Resources.
  set (CARLA_STUDIO_CFG_DIR "$<TARGET_FILE_DIR:carla-studio>/../Resources/cfg")
else ()
  set (CARLA_STUDIO_CFG_DIR "$<TARGET_FILE_DIR:carla-studio>/cfg")
endif ()
add_custom_command (TARGET carla-studio POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CARLA_STUDIO_CFG_DIR}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/utils/launch/terminal_launch_map.json"
    "${CARLA_STUDIO_CFG_DIR}/terminal_launch_map.json"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/cfg/env.ini"
    "${CARLA_STUDIO_CFG_DIR}/env.ini"
)

carla_add_executable (
  carla-studio-vehicle-preview
  "Calibration CLI for vehicle mesh inspection."
  ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/calibration_cli.cpp
)
target_link_libraries (
  carla-studio-vehicle-preview PRIVATE
  carla-studio-vehicle-import
  ${CARLA_STUDIO_QT_CORE_TARGET}
  ${CARLA_STUDIO_QT_WIDGETS_TARGET}
)


if (CARLA_STUDIO_QT_VERSION EQUAL 6)
  if (TARGET Qt6::Gamepad)
    target_link_libraries (carla-studio PUBLIC Qt6::Gamepad)
    target_compile_definitions (carla-studio PRIVATE CARLA_QT_GAMEPAD_ENABLED)
  endif ()
else ()
  if (TARGET Qt5::Gamepad)
    target_link_libraries (carla-studio PUBLIC Qt5::Gamepad)
    target_compile_definitions (carla-studio PRIVATE CARLA_QT_GAMEPAD_ENABLED)
  endif ()
endif ()

if (TARGET carla-client)
  target_link_libraries (carla-studio PUBLIC carla-client)
  target_compile_definitions (carla-studio PRIVATE CARLA_STUDIO_WITH_LIBCARLA)
  # LibCarla headers use C-style float I/O and arithmetic patterns that trigger
  # strict warnings in our build.  Suppress only the categories that originate
  # from CARLA API usage so we don't mask unrelated bugs.
  foreach (_t carla-studio carla-studio-vehicle-import)
    if (TARGET ${_t})
      if (MSVC)
        # The same categories for MSVC, which rejects the -W spellings: narrowing and shadowing.
        target_compile_options (${_t} PRIVATE /wd4244 /wd4267 /wd4305 /wd4456 /wd4457 /wd4458 /wd4459)
      else ()
        target_compile_options (${_t} PRIVATE
          -Wno-double-promotion
          -Wno-conversion
          -Wno-float-conversion
          -Wno-sign-conversion
          -Wno-shadow
          -Wno-undef
        )
      endif ()
      # GCC-only flag; Clang rejects it as an unknown warning option under -Werror.
      if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options (${_t} PRIVATE -Wno-class-memaccess)
      endif ()
    endif ()
  endforeach ()
else ()
  # A standalone build is normal; libCARLA is optional (make all CARLA_DIR=...).
  message (STATUS "CARLA: libCARLA not linked (standalone build, using the Python API driver).")
endif ()

if (CARLA_STUDIO_QT3D_AVAILABLE)
  target_link_libraries (carla-studio PUBLIC ${CARLA_STUDIO_QT_3D_TARGETS})
  target_compile_definitions (carla-studio PRIVATE CARLA_STUDIO_WITH_QT3D)
else ()
  carla_warning ("Qt3D modules not found; Calibration View 3D scene will be disabled. Install qt6-3d-dev / libqt63dcore6-dev (or Qt5 equivalents) to enable.")
endif ()

# Linux install rules: hicolor icons + .desktop entry so the app appears in menus.
if (UNIX AND NOT APPLE)
  include (GNUInstallDirs)
  set (CARLA_STUDIO_LINUX_ICON_DIR "${CARLA_STUDIO_RESOURCE_DIR}/linux/hicolor")
  install (
    FILES "${CARLA_STUDIO_LINUX_ICON_DIR}/1024x1024/apps/carla-studio.png"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/1024x1024/apps"
    OPTIONAL
  )
  install (
    FILES "${CARLA_STUDIO_LINUX_ICON_DIR}/scalable/apps/carla-studio.svg"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    OPTIONAL
  )
  install (
    FILES "${CARLA_STUDIO_RESOURCE_DIR}/linux/carla-studio.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
    OPTIONAL
  )
  install (TARGETS carla-studio RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
  install (
    FILES
      "${CMAKE_CURRENT_SOURCE_DIR}/utils/launch/terminal_launch_map.json"
      "${CMAKE_CURRENT_SOURCE_DIR}/cfg/env.ini"
    DESTINATION "${CMAKE_INSTALL_BINDIR}/cfg"
  )
endif ()

if (APPLE)
  include (GNUInstallDirs)
  install (TARGETS carla-studio BUNDLE DESTINATION ".")
endif ()

if (WIN32)
  include (GNUInstallDirs)
  install (TARGETS carla-studio RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif ()

# License + third-party manifest. Both are bundled as Qt resources for the
# in-app "Help → License" dialog AND installed to the standard share/doc
# location so distro packagers can collect them with `dh_installdocs` or
# equivalent. The Qt resource path is the source of truth at runtime.
include (GNUInstallDirs)
install (
  FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE"
    "${CMAKE_CURRENT_SOURCE_DIR}/../docs/THIRD_PARTY.md"
    "${CMAKE_CURRENT_SOURCE_DIR}/../CITATION.cff"
  DESTINATION "${CMAKE_INSTALL_DOCDIR}"
  OPTIONAL
)

set (CARLA_STUDIO_QT_TEST_TARGET "")
if (CARLA_STUDIO_QT_VERSION EQUAL 6)
  find_package (Qt6 COMPONENTS Test QUIET)
  if (TARGET Qt6::Test)
    set (CARLA_STUDIO_QT_TEST_TARGET Qt6::Test)
  endif ()
else ()
  find_package (Qt5 COMPONENTS Test QUIET)
  if (TARGET Qt5::Test)
    set (CARLA_STUDIO_QT_TEST_TARGET Qt5::Test)
  endif ()
endif ()
carla_message ("CARLA Studio Qt Test target: ${CARLA_STUDIO_QT_TEST_TARGET}")

include (CTest)


if (CARLA_STUDIO_QT_TEST_TARGET)
  add_executable (
    carla-studio-tests
    ${CARLA_STUDIO_APP_TEST_SOURCE}
  )

  set_target_properties (
    carla-studio-tests PROPERTIES
    AUTOMOC ON
  )

  target_link_libraries (
    carla-studio-tests PRIVATE
    ${CARLA_STUDIO_QT_TEST_TARGET}
    ${CARLA_STUDIO_QT_WIDGETS_TARGET}
    carla-studio-core
    carla-studio-utils
    carla-studio-codegen
    carla-studio-input
    carla-studio-vehicle-import
    carla-studio-setup-wizard
  )

  target_compile_definitions (
    carla-studio-tests PRIVATE
    "CARLA_STUDIO_SOURCE_PATH=\"${CARLA_STUDIO_APP_SOURCE}\""
    "CARLA_STUDIO_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\""
  )

  if (BUILD_TESTING)
    add_test (NAME carla-studio-tests COMMAND carla-studio-tests)
  endif ()

  carla_add_executable (
    carla-studio-test-suite
    "Unified test suite: CLI pipeline + GUI matrix dispatch + screenshot capture."
    ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/import/run_test_suite_cli.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_pipeline_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/studio_gui_matrix.cpp
  )
  set_target_properties (carla-studio-test-suite PROPERTIES AUTOMOC ON)
  target_link_libraries (
    carla-studio-test-suite PRIVATE
    ${CARLA_STUDIO_QT_TEST_TARGET}
    ${CARLA_STUDIO_QT_WIDGETS_TARGET}
    ${CARLA_STUDIO_QT_NETWORK_TARGET}
    carla-studio-core
    carla-studio-utils
    carla-studio-input
    carla-studio-vehicle-import
  )
  if (CARLA_STUDIO_QT3D_AVAILABLE)
    target_sources (
      carla-studio-test-suite PRIVATE
      ${CARLA_STUDIO_CALIBRATION_SOURCES}
    )
    target_link_libraries (
      carla-studio-test-suite PRIVATE
      ${CARLA_STUDIO_QT_3D_TARGETS}
    )
    target_compile_definitions (
      carla-studio-test-suite PRIVATE
      CARLA_STUDIO_WITH_QT3D
    )
  endif ()
  target_compile_definitions (
    carla-studio-test-suite PRIVATE
    "CARLA_STUDIO_SOURCE_PATH=\"${CARLA_STUDIO_APP_SOURCE}\""
    "CARLA_STUDIO_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\""
    "CARLA_STUDIO_REPO_ROOT=\"${CMAKE_CURRENT_SOURCE_DIR}/..\""
    "CARLA_STUDIO_TESTS_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/tests\""
    "CARLA_STUDIO_BINARY_PATH=\"$<TARGET_FILE:carla-studio>\""
  )
  add_dependencies (carla-studio-test-suite carla-studio)

  if (BUILD_TESTING)
    add_test (NAME carla-studio-test-suite COMMAND carla-studio-test-suite)
  endif ()

  add_custom_target (test-suite DEPENDS carla-studio-test-suite)

endif ()
