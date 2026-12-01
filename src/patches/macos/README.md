# macOS port patches

CARLA Studio embeds part of the macOS port itself, for the time being, so that end users can try CARLA 1.0
on a Mac quickly and easily instead of first hunting for the right branches and patches.
`carla-studio build --native` applies these to the trees it builds on macOS. They are embedded in the Studio
binary (`src/icons/carla-studio.qrc`, prefix `/patches`).

It is a convenience for experimenting, not a fork: the patches are small, apply to the stock `1.0` and
`ue58-dev-carla` sources, and Studio can drop them once the same changes are available from the CARLA and
Unreal Engine branches directly.

| File | Applies to | Base it was cut against |
|---|---|---|
| `carla-1.0.patch` | the CARLA tree (`--directory`) | `carla-simulator/carla` tag `1.0` (`3ea1661`) |
| `unreal-5.8.patch` | the Unreal Engine tree (`--engine`) | `CarlaUnreal/UnrealEngine` branch `ue58-dev-carla` (`b76fce0e3bcb`) |

`carla-1.0.patch` is a plain unified diff (17 files, 16 changed and 1 new: `Unreal/Package/FixMacBundle.cmake`).
`unreal-5.8.patch` is a git-format diff (9 files: Apple toolchain, Xcode and Apple clang fixes).

Applying is idempotent: a tree that already has a patch is left alone, and a tree the patch does not
fit (a different branch or release) stops the build with a clear message. `--no-patch` skips it.

To refresh a patch, apply it to a pristine checkout of the base above, edit, and diff against that
checkout with `diff -u` (CARLA) or `git diff` (Unreal) using `a/` and `b/` prefixes.
