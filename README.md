# OctoEdit plugin samples

Sample plugins and starter templates for [OctoEdit](https://octoedit.com), a
modular text and code editor for Windows and macOS. Everything here is
MIT-licensed: copy it, change it, ship it.

| Folder | What it is |
|---|---|
| [`hello-world/`](hello-world) | Native (C++) sample: a command, a menu item, an event subscription, a Preferences page, translations into 15 languages |
| [`hello-python/`](hello-python) | Python sample: commands, editor access, a dock panel, a Preferences page, events |
| [`templates/native/`](templates/native) | Starter for a native plugin - copy the folder and rename |
| [`templates/python/`](templates/python) | Starter for a Python plugin - copy the folder and rename |

The samples match **OctoEdit 1.0.1** (plugin API version 1).

## What you need

- **OctoEdit** - <https://octoedit.com/download>. Every package contains the
  Plugin SDK in its `SDK` folder (headers, CMake package, these templates and
  the reference documents); nothing else has to be downloaded.
- **Python plugins:** nothing more. No compiler, no build step.
- **Native plugins:** CMake 3.16+, Qt 6.11 and a C++20 compiler that is
  binary-compatible with the editor - Visual Studio 2022 on Windows, Xcode
  (Apple clang, arm64) on macOS. The exact versions and the reasons are in
  [`templates/native/README.md`](templates/native/README.md) and in the
  SDK's own `README.md`.

## Building the native sample

```bash
# Windows
cmake -S hello-world -B build -DMTEPluginSDK_DIR="<OctoEdit folder>/SDK/lib/cmake/MTEPluginSDK" -DCMAKE_PREFIX_PATH="<Qt folder>/6.11.2/msvc2022_64"
cmake --build build --config Release

# macOS
cmake -S hello-world -B build -DCMAKE_BUILD_TYPE=Release -DMTEPluginSDK_DIR="<SDK folder>/lib/cmake/MTEPluginSDK" -DCMAKE_PREFIX_PATH="<Qt folder>/6.11.2/macos"
cmake --build build
```

Build in **Release**: on Windows the editor refuses Debug plugins.

The result is in `build/Plugins/`: the plugin binary (its `plugin.json` is
embedded) and a `Translations` folder. Copy the contents of `build/Plugins/`
into the `Plugins` folder of your OctoEdit installation, or point the
`MTE_PLUGIN_PATH` environment variable at `build/Plugins`, and restart the
editor. The sample adds **Plugins > Hello > Say Hi** and a **Hello World** page in Preferences.

## Installing the Python sample

Copy the `hello-python` folder into the editor's user plugin folder and
restart the editor:

- Windows: `%LOCALAPPDATA%\7-bits\OctoEdit\Plugins\`
- macOS: `~/Library/Application Support/7-bits/OctoEdit/Plugins/`

The sample adds the **Plugins > Hello Python** menu, a dock panel and a Preferences page. Python plugins need a Python
interpreter the editor can find; the documentation below says how it is
located.

## Documentation

- Writing a plugin: <https://docs.octoedit.com/develop/writing-a-plugin/>
- Plugin API reference: <https://docs.octoedit.com/develop/plugin-api/overview/>
- Python plugins: <https://docs.octoedit.com/develop/python-plugins/>

## Questions and bugs

Problems with the samples, the SDK or the editor itself go to the issue
tracker: <https://github.com/octoedit/octoedit/issues>.

## Licence

[MIT](LICENSE). This covers the files in this repository only; OctoEdit
itself is a commercial product with its own licence.
