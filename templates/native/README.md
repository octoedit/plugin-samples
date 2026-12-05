# MyPlugin

A starter plugin generated from the OctoEdit Plugin SDK template.

## Prerequisites

- Qt 6 (matching the editor's Qt minor version — 6.11 for the current
  release; the `msvc2022_64` kit on Windows)
- CMake 3.16+
- A C++20 compiler that is binary-compatible with the editor build:
  Windows — Visual Studio 2022 (MSVC toolset 14.44 or an older 14.x) or
  `clang-cl`, **not** MinGW/GCC; macOS — Apple clang from Xcode, arm64,
  deployment target 14.4
- Build in **Release** with the dynamic runtime (`/MD`, CMake's default).
  On Windows the editor refuses Debug plugins; a static-runtime (`/MT`) plugin crashes
  when memory crosses the plugin boundary
- Windows only: users need a Visual C++ Redistributable at least as new as
  the newest MSVC toolset used by the editor or any plugin — build with the
  editor's toolset or an older one. The Windows SDK version does not matter
- macOS only: arm64 (or universal), deployment target 14.4, and the Qt
  frameworks referenced through `@rpath` so the plugin uses the copies
  bundled in `OctoEdit.app` — the official Qt binaries do this already; a
  Homebrew Qt build needs `install_name_tool` on the finished plugin. No
  Apple signature is needed: the signed `OctoEdit.app` carries the
  `com.apple.security.cs.disable-library-validation` entitlement, so it
  loads plugins signed by any developer, or by none

The full table and the reasons are in the SDK's `README.md` and on the docs
site under *Develop ▸ Writing a plugin ▸ Build requirements*.

## Build

```bash
# Windows
cmake -S . -B build -DMTEPluginSDK_DIR=<sdk>/lib/cmake/MTEPluginSDK
cmake --build build --config Release

# macOS: the template already pins the deployment target to 14.4; passing it is optional
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=14.4 -DMTEPluginSDK_DIR=<sdk>/lib/cmake/MTEPluginSDK
cmake --build build
```

On macOS the template sets `CMAKE_OSX_DEPLOYMENT_TARGET` to 14.4 before
`project()` (the editor's own floor); the flag on the command line is shown
for clarity and overrides it. Keep the target at 14.4 in a CMakeLists of your
own too: without it the plugin inherits the Xcode SDK's default minimum (27.0
with Xcode 27) and no Mac below that version loads it.

The built plugin is placed in `build/Plugins/`; `plugin.json` is embedded
in the binary, so the one file is enough. Copy it into
`<OctoEdit install folder>/Plugins/` (or set the `MTE_PLUGIN_PATH`
environment variable) and restart the editor.

## Using an AI assistant

`CLAUDE.md` in this folder is a complete, self-contained plugin-authoring guide
for Claude (and a useful human reference). Open this template folder in Claude
Code and it is auto-loaded, so you can ask Claude to implement a plugin without
explaining the editor's internals.

## See also

- `CLAUDE.md` (this folder) — step-by-step authoring guide + API cheat-sheet
- `PLUGIN_ARCHITECTURE.md` (shipped under `<sdk>/share/MTEPluginSDK/`)
