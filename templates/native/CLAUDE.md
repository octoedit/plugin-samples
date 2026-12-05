# Writing an OctoEdit plugin — guide for Claude

You are implementing a plugin for **OctoEdit**. This file is
self-contained: it tells you everything needed to build a working plugin without
reading the editor's source. The deeper reference is
`PLUGIN_ARCHITECTURE.md` (shipped next to this file under
`<sdk>/share/MTEPluginSDK/`).

## Which backend?

OctoEdit ships **two plugin backends** behind the same `PluginApi` contract:

1. **Native C++** (this guide) — you write C++ that links `MTE::PluginApi` +
   `Qt6::Core`, ship a `.dll`/`.so`/`.dylib`. Fastest at runtime; needs a
   compiler.
2. **Python** — you write a folder of `.py` files, the editor spawns a Python
   subprocess per plugin. No compiler required, safer isolation. Nineteen
   services: commands / menus / events / log / status (messages + segments) /
   editor buffer / languages / settings / app settings / per-document
   settings / theme palette / diagnostics / compare view / line markers /
   modal prompts / completion providers / declarative dock panels /
   declarative Preferences pages / runtime `ui.get`/`ui.set`. Read
   **`PLUGIN_AUTHORING_PYTHON.md`** in the SDK's `share/MTEPluginSDK/`
   folder (online: https://docs.octoedit.com/develop/python-plugins/authoring-with-claude/)
   instead, and start from `share/MTEPluginSDK/plugin-template-python/`.

Prefer **Python** when the task fits its nineteen services and the user hasn't
asked for C++ — no compiler, no build step, faster iteration. Prefer
**native** when the plugin needs surfaces Python doesn't expose (custom Qt
widgets in docks/settings pages, `IDocumentTypeRegistry` tabs, hover /
signature help / symbol providers, editor context-menu entries, snippet
sessions, the synchronous `DocumentAboutToSave` / `DocumentAboutToClose`
events) or hot-path performance.

Both backends fulfil the *same* `IPluginContext` surface — the two guides use
different vocabulary (C++ headers vs. Python decorators) but the underlying
services and lifecycle are shared.

## Mental model (read first)

- A plugin is a **shared library** (`.dll`/`.so`/`.dylib`) the editor loads at
  startup. You implement **one C++ class** (`IPlugin`) plus a tiny Qt factory.
- You **link no MTE libraries.** `MTE::PluginApi` is *header-only* — it gives you
  abstract interfaces. The editor (the "host") creates the real implementations
  and passes them to you through `IPluginContext&` in `initialize()`. You only
  link **Qt6::Core**.
- Everything you can do goes through those interfaces: run **commands**, add
  **menu items**, read/modify the **editor buffer/selection**, add **dock
  panels**, subscribe to **events**, store **settings**, add a **Settings page**,
  contribute **auto-completion**. You never touch Qt widgets of the editor or
  Scintilla directly.
- The contract is **backend-agnostic**: no Qt or Scintilla types appear in the
  core interfaces (only `std::` types + a few POD structs). The one Qt-aware
  header is opt-in (`PluginApi/Qt/PluginQtGlue.h`), used solely to export the
  factory to Qt's loader.

## The four files of a plugin

```
MyPlugin/
  CMakeLists.txt          # calls mte_add_plugin(...)
  plugin.json             # metadata (must match IPlugin::info())
  Src/MyPlugin.cpp        # the IPlugin implementation + Qt factory
  Translations/           # *_en/pl/de/fr.ts  (required if you show any text)
```

Copy this template folder and edit those files. `Src/MyPlugin.cpp` already
contains a minimal working plugin you can adapt.

## Step-by-step

1. **Choose an id** in reverse-DNS form, e.g. `com.acme.sortlines`. Use it in
   both `plugin.json` (`id`) and `IPlugin::info().id` — the host refuses to load
   on mismatch.
2. **Edit `plugin.json`** (see reference below).
3. **Implement `IPlugin`** in `Src/MyPlugin.cpp`:
   - `info()` — return the same metadata as `plugin.json`; set
     `apiVersion = MTE::plugin::MTE_PLUGIN_API_VERSION`.
   - `initialize(IPluginContext& ctx)` — register commands/menus/etc., **store
     references** to the services you need (never store `ctx` itself), return
     `true`. Return `false` only on a real failure (host unloads + logs).
   - `shutdown() noexcept` — `reset()` every RAII token you kept and null your
     service pointers. Must not throw.
4. **Keep the Qt factory** at the bottom of the file unchanged except the class
   name, and keep the trailing `#include "MyPlugin.moc"`.
5. **Wire CMake** (below). Build. Deliver either way:
   - **`.mteplugin` package (recommended):** zip the built `.dll` +
     `plugin.json` (+ `Translations/*.qm`), name the archive
     `<name>.mteplugin`, and install it via **Preferences → Plugins →
     Install…**. The installer validates before touching anything: manifest
     `id`/`apiVersion`, archive safety (no `..` paths, size caps), and the
     binary's **embedded** Qt metadata must match the loose `plugin.json` —
     a mismatched or foreign `.dll` is rejected with a clear message.
     Updates with the same `id` replace the old version (deferred to next
     launch if it is currently loaded).
   - **Folder drop:** copy the `.dll` + `plugin.json` into the editor's
     `Plugins/` folder yourself.
   Restart the editor either way.

## `plugin.json` reference

```json
{
    "id":          "com.acme.sortlines",   // reverse-DNS, == IPlugin::info().id
    "name":        "Sort Lines",
    "version":     "1.0.0",                 // semver
    "vendor":      "Acme",
    "description": "Sorts the selected lines.",
    "apiVersion":  1,                       // == MTE_PLUGIN_API_VERSION
    "apiMinorVersion": 0,                   // optional: lowest host minor you need
    "order":       1000,                    // load/order hint (higher = later)
    "requires":    [],                      // optional: ids of plugins you NEED
    "entry":       "native",                // native C++ plugin
    "menus": [                              // optional: declare menu placement
        { "title": "Plugins", "barPriority": 570, "itemPriority": 1000 }
    ]
}
```

`menus[]` only positions your top-level menu in the bar; you still create the
actual items in code via `IMenuRegistry`. `barPriority` orders menus left→right;
`itemPriority` orders within a menu.

`requires` lists plugin ids your plugin cannot work without (ids only, no
versions). The host initialises them before you whatever `order` says, shuts
them down after you, and does not load your plugin at all when one is missing,
disabled, licence-blocked or failed — Preferences ▸ Plugins then says which
and why. A plugin you merely work better with does NOT go here; talk to it
through events and provider registries at runtime.

`apiMinorVersion` is the lowest host API minor you need (default 0). A plugin
is refused by a host whose `MTE_PLUGIN_API_MINOR_VERSION` is lower, checked
from the manifest before loading and again from `IPlugin::info()`, whose
`apiMinorVersion` defaults to the minor of the headers you compiled against.

## `IPlugin` boilerplate

```cpp
#include <PluginApi/IPlugin.h>
#include <PluginApi/IPluginContext.h>
#include <PluginApi/ICommandRegistry.h>
#include <PluginApi/IMenuRegistry.h>
#include <PluginApi/IEditorService.h>
#include <PluginApi/ILogger.h>
#include <PluginApi/PluginMacros.h>
#include <PluginApi/Qt/PluginQtGlue.h>   // ONLY Qt header you need
#include <QObject>
#include <memory>

namespace
{
    class MyPlugin final : public MTE::plugin::IPlugin
    {
    public:
        MTE::plugin::PluginInfo info() const override
        {
            MTE::plugin::PluginInfo i;
            i.id = "com.acme.sortlines"; i.name = "Sort Lines";
            i.version = "1.0.0"; i.vendor = "Acme";
            i.apiVersion = MTE::plugin::MTE_PLUGIN_API_VERSION;
            return i;
        }

        bool initialize(MTE::plugin::IPluginContext& ctx) override
        {
            m_editor = &ctx.editor();                       // store the service ref
            m_cmd = ctx.commands().registerCommand(
                {"sortlines.run", "Sort Selected Lines", "Ctrl+Alt+S", "Sort Lines"},
                [this] { run(); });                          // command handler
            m_menu = ctx.menus().addItem("Plugins/Sort Lines/Sort Selected Lines",
                                         "sortlines.run");
            ctx.log().info("Sort Lines ready.");
            return true;
        }

        void shutdown() noexcept override
        {
            m_menu.reset(); m_cmd.reset(); m_editor = nullptr;
        }

    private:
        void run() { /* use m_editor here */ }

        MTE::plugin::IEditorService* m_editor = nullptr;
        MTE::plugin::CommandToken    m_cmd;
        MTE::plugin::MenuToken       m_menu;
    };
}

// --- Qt factory: keep this shape; rename the class only -------------------
class MyPluginFactory final : public QObject, public MTE::plugin::IPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID MTE_PLUGIN_FACTORY_IID FILE "plugin.json")
    Q_INTERFACES(MTE::plugin::IPluginFactory)
public:
    std::unique_ptr<MTE::plugin::IPlugin> create() override
    {
        return std::make_unique<MyPlugin>();
    }
};

#include "MyPlugin.moc"   // required: name must match this .cpp file
```

## CMake wiring

**Out-of-tree** (against the installed SDK) — this template's `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyPlugin CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(MTEPluginSDK 1.0 REQUIRED)   # point MTEPluginSDK_DIR at <sdk>/lib/cmake/MTEPluginSDK
mte_add_plugin(MyPlugin
    SOURCES  Src/MyPlugin.cpp
    METADATA plugin.json
    TRANSLATIONS Translations/MyPlugin_en.ts Translations/MyPlugin_pl.ts
                 Translations/MyPlugin_de.ts Translations/MyPlugin_fr.ts)
```

`mte_add_plugin()` does everything: makes a Qt MODULE library, links
`MTE::PluginApi` + `Qt6::Core`, enables AUTOMOC, wires `plugin.json` into moc,
stages the `.dll` + `plugin.json` into `Plugins/`, and (with `TRANSLATIONS`)
builds the `.qm` catalogs. You only add `target_include_directories(... Src)` if
you split into multiple files.

**Toolchain (do not deviate).** The plugin is loaded into the editor's process
and the API passes STL types across the boundary, so the build must be
binary-compatible with the editor: Windows — MSVC (Visual Studio 2022, toolset
14.44 or an older 14.x) or `clang-cl`, never MinGW/GCC, **Release** with the
dynamic runtime (`/MD`, the CMake default — never `/MT`, never a Debug plugin
for the Release editor), Qt 6.11 `msvc2022_64`; macOS — Apple clang + libc++
(never GCC), **arm64** or universal, deployment target **14.4**, Qt 6.11
(the official binaries) referenced through `@rpath` (a plugin built against
Homebrew Qt carries
absolute install names — run `install_name_tool` on it, or it will look for Qt
at your machine's path instead of the frameworks bundled in `OctoEdit.app`);
no Apple signature is needed on macOS — the signed `OctoEdit.app` carries the
`com.apple.security.cs.disable-library-validation` entitlement, so it loads
plugins signed by any developer, or by none.
Do not add `CMAKE_MSVC_RUNTIME_LIBRARY` overrides or a newer MSVC toolset than
the editor's: the latter raises the Visual C++ Redistributable requirement for
every user of the plugin.

**In-tree** (contributing to the OctoEdit repo): create
`Components/Plugins/MyPlugin/` with the same files, then add one line to the root
`CMakeLists.txt` next to the other plugins:

```cmake
if (TARGET MTE::PluginApi AND EXISTS
    "${CMAKE_SOURCE_DIR}/Components/Plugins/MyPlugin/CMakeLists.txt")
  add_subdirectory(Components/Plugins/MyPlugin)
endif()
```

## Services available from `IPluginContext`

Call these in `initialize()`; store the reference, not the context:

| Accessor                    | Interface                    | Use for                                                              |
| --------------------------- | ---------------------------- | -------------------------------------------------------------------- |
| `ctx.editor()`              | `IEditorService`             | read/edit buffer, selection, caret, files, search, indentation, split-view |
| `ctx.commands()`            | `ICommandRegistry`           | register/invoke user actions                                         |
| `ctx.menus()`               | `IMenuRegistry`              | add menu items / separators                                          |
| `ctx.contextMenu()`         | `IContextMenuRegistry`       | add dynamic entries to the editor's right-click menu: a provider is asked per click (text or margin, line + byte offset) and its items go below the built-in edit actions |
| `ctx.docks()`               | `IDockRegistry`              | add a dockable side panel; show/hide it (`setPanelVisible`), ask if it is open (`isPanelVisible`); `tabGroup` stacks related panels as tabs |
| `ctx.languages()`           | `ILanguageRegistry`          | enumerate / set / auto-detect a document's language; contribute one  |
| `ctx.documents()`           | `IDocumentTypeRegistry`      | register a first-class MainWindow tab type; `openTab()` hands back a handle for `isTabOpen`/`activateTab`/`closeTab` |
| `ctx.compare()`             | `ICompareService`            | request the two-pane compare view                                    |
| `ctx.diagnostics()`         | `IDiagnosticsSink`           | publish squiggles + margin glyphs (language servers, linters, spell) |
| `ctx.events()`              | `IEventBus`                  | subscribe to / publish editor events                                 |
| `ctx.completions()`         | `ICompletionRegistry`        | contribute auto-completion candidates                                |
| `ctx.snippetSessions()`     | `ISnippetSessionService`     | host-driven snippet sessions: register an expansion provider asked on Tab, or `beginSession` / `expandAtCaret`; the host owns Tab/Shift+Tab/Esc and field tracking |
| `ctx.hover()`               | `IHoverRegistry`             | provide hover text on identifiers (register at a `hover_priority` band) |
| `ctx.lineMarkers()`         | `ILineMarkerService`         | margin glyphs / line tints on document lines that follow edits (breakpoints, change strips); claim the symbol-margin click |
| `ctx.signatureHelp()`       | `ISignatureHelpRegistry`     | provide call tips when typing `(` / `,`                              |
| `ctx.symbols()`             | `ISymbolRegistry`            | provide document + workspace symbols (go-to-symbol, function list)   |
| `ctx.settings()`            | `ISettings`                  | persistent per-plugin key/value config                               |
| `ctx.appSettings()`         | `const ISettings&`           | read app-wide settings (keys in `AppSettingsKeys.h`)                 |
| `ctx.documentSettings()`    | `IDocumentSettings`          | read `.editorconfig`-layered per-document config; namespaced `mte.<id>.<key>` |
| `ctx.settingsRegistry()`    | `ISettingsRegistry`          | add a page to the Settings dialog (the registry is Qt-free; the page is Qt) |
| `ctx.themePalette()`        | `IThemePalette`              | register named theme categories + resolve RGB at paint time          |
| `ctx.statusBar()`           | `IStatusBar`                 | transient messages **and** persistent segments (via `addSegment`)    |
| `ctx.prompts()`             | `IPromptService`             | host-routed modal dialogs: folder / open / save pickers, text input, list pick, warning / information, yes/no — each keyed by a stable id so E2E tests can script it; never call `QFileDialog` / `QMessageBox` yourself |
| `ctx.log()`                 | `ILogger`                    | `trace/debug/info/warning/error`                                     |
| `ctx.pluginDataDir()`       | `std::filesystem::path`      | your private writable dir                                            |
| `ctx.diagnosticsDir()`      | `std::filesystem::path`      | shared crash-artifacts + log directory (read-only for you)           |

### `IEditorService` — the most-used calls

Documents are referenced by `DocumentId` (`0` = none).

```cpp
DocumentId doc = m_editor->activeDocument();
std::string all   = m_editor->text(doc);
std::string sel   = m_editor->selectedText(doc);
m_editor->replaceSelection(doc, "new text");
MatchRange r = m_editor->selectionRange(doc);     // half-open [start,end) bytes
m_editor->setSelection(doc, r);
EditorPosition p = m_editor->caret(doc);          // 0-based line/column
m_editor->setCaret(doc, {line, col});
DocumentId d2 = m_editor->openFile("/path/x.txt");
// Jump somewhere: open/activate + caret + unfold + scroll + focus, clamped.
DocumentId d3 = m_editor->openFileAt("/path/x.txt", {41, 0});
m_editor->revealLine(doc, 120);                   // scroll only; caret stays
m_editor->saveDocument(doc);
DocumentId u = m_editor->createUntitled("contents", "Report");
std::string lang = m_editor->colorizerId(doc);    // "cpp", "" if none
// search, bookmarks, marks, indentation, split-view groups also available — see IEditorService.h
```

Offsets are **byte** offsets into UTF-8 text. `MatchRange` is `{start, end}`;
`noMatch()` signals "not found".

### Events (`ctx.events()`)

```cpp
m_sub = ctx.events().subscribe<MTE::plugin::events::DocumentSaved>(
    [this](const auto& e) { /* e.doc */ });
```

Available events: `DocumentOpened`, `DocumentAboutToClose` (fires while the
document can still be read; be fast, no dialogs, no edits), `DocumentClosed`,
`DocumentSaved`, `DocumentPrinted` (`doc`, `pages`),
`DocumentAboutToSave` (fires **before** the write; you can edit the buffer),
`DocumentEncodingChanged`, `DocumentLineEndingChanged`,
`TextChanged`, `SelectionChanged`, `DocumentModifiedChanged`,
`ActiveDocumentChanged`, `AppAboutToQuit`, `HostWindowShown` (once per run,
after the first frame — defer slow startup work to it), `SettingsChanged`,
`WorkspaceRootChanged`, `WorkspaceFilesChanged`, `CommandShortcutChanged`,
`ThemeChanged`,
`MarginClicked` (a click in the symbol margin: `doc`, `line`, `modifiers`). Keep the
returned `Subscription` token alive; `reset()` it in `shutdown()`. You can also
`publish<Event>()` your own.

### Settings + a Settings dialog page

```cpp
ctx.settings().setBool("wrap", true);
bool wrap = ctx.settings().getBool("wrap", false);   // scoped to your plugin id
```

To add a UI page, include `PluginApi/Qt/ISettingsPage.h` (it pulls in the
Qt-free `PluginApi/ISettingsRegistry.h` for you), implement
`ISettingsPage` (return a `QWidget*` from `createWidget`, write back in
`apply()`), and register it via
`ctx.settingsRegistry().registerPage(std::make_unique<MyPage>(...))` —
keep the returned `SettingsPageToken`.

### Dock panels

Include `PluginApi/IDockRegistry.h`, implement `IDockPanel`
(`nativeWidget()` returns your `QWidget*` as `void*`) + `IDockPanelFactory`, then
`ctx.docks().addPanel({"id","Title",DockArea::Right,true}, std::move(factory))`.

Pass `initiallyVisible = false` so the panel does not pop up on startup,
and reveal it from the command that opens it:

```cpp
m_dock = ctx.docks().addPanel({"id","Title",DockArea::Right,false},
                              std::move(factory));
// ... inside the command handler:
ctx.docks().setPanelVisible(m_dock.id(), true);   // shows AND raises it
```

Never walk up `parentWidget()` looking for the `QDockWidget` -- the host
owns that widget; `setPanelVisible` is the supported way to reach it. The
call is idempotent and unknown tokens are a silent no-op.
`isPanelVisible(m_dock.id())` answers whether the panel is open (a panel
tabbed behind another counts as open) -- remember it before showing your
panels for a task and put it back afterwards. Several panels that belong
together: give their descriptors the same `tabGroup` (e.g.
`"com.acme.debug/panels"`) and the same area, and they share one tabbed
dock by default; a layout the user saved still wins.

### Line markers (breakpoints, change strips, a current-line arrow)

```cpp
#include <PluginApi/ILineMarkerService.h>
MTE::plugin::LineMarkerKind k;
k.glyph      = MTE::plugin::LineMarkerGlyph::Circle;
k.glyphColor = "com.acme.breakpoint";   // a category you registered with ctx.themePalette()
k.zOrder     = 50;
m_kind = ctx.lineMarkers().registerKind(k);    // can FAIL (few engine slots): check valid()
auto id = ctx.lineMarkers().addMarker(m_kind.id(), doc, line);   // 0 = refused
std::int64_t now = ctx.lineMarkers().lineOf(id); // follows edits; -1 = gone
```

Markers are placed once per document and show in every split pane; a whole-
buffer reload keeps their line numbers; closing the document removes them
(re-add on `DocumentOpened`). A click in the symbol margin toggles a bookmark
unless some plugin holds `ctx.lineMarkers().claimMarginClick()`; every click
is published as `events::MarginClicked` either way.

### Languages (syntax colouring)

`ctx.languages()` (`PluginApi/ILanguageRegistry.h`) exposes the core
colouring machinery: `availableLanguages()` to build a picker,
`languageFor(doc)` / `setLanguageFor(doc, id)` to read or override a
document's language (an empty id clears colouring; the switch runs the
same code the Language menu runs), `autoDetectFor(doc)` to undo an
override, and `registerLanguage(def)` to contribute a whole definition:

```cpp
MTE::plugin::LanguageDefinition def;
def.id = "mylang"; def.name = "My Language"; def.lexer = "cpp";
def.extensions = {"mylang"};
def.styles.emplace_back("SCE_C_COMMENT", SyntaxCategory::Comment);
m_language = ctx.languages().registerLanguage(def);   // RAII token
```

Style and keyword-group **names** (not backend ids) — the host resolves
them against the lexer's own metadata, as it does for the shipped
`colorizers/*.json`. Holding the token keeps the language alive;
dropping it withdraws it and restores whatever it replaced. You
contribute a *definition* over an existing lexer, not a new lexer.

### Auto-completion

Implement `ICompletionProvider` (fill `CompletionItem{text,detail,kind}` for a
`CompletionRequest`) and register via `ctx.completions()`.

### Language intelligence (hover, signature help, symbols)

Same pattern as completion — implement one small provider interface per
capability, register via the matching `ctx.…()` registry, keep the returned
token alive:

- `IHoverProvider` → `ctx.hover().registerProvider(provider,
  MTE::plugin::hover_priority::kLanguage)` — asynchronous hover tooltip
  (`markdown` string). Every provider is asked at once; the highest-priority
  non-empty answer is shown (300 ms timeout). Pick the band that describes
  what you answer: `kFallback` (word-level), `kLanguage` (LSP, linters),
  `kActiveSession` (a debugger data tip — reply empty at once when idle).
- `ISignatureHelpProvider` → `ctx.signatureHelp().registerProvider(...)` — call
  tips when the caret enters `(` or a `,` inside a call.
- `ISymbolProvider` → `ctx.symbols().registerProvider(...)` — document symbols
  (Ctrl+Shift+O) and workspace symbols (Ctrl+T). Backs the Function List dock
  too. See the go-to-symbol tests in `PluginHost/Tests/SymbolRegistryTest.cpp`
  for reference request/response shapes.

### Diagnostics (squiggles + margin glyphs)

For push-based diagnostics from a language server / linter / spell checker /
build log:

```cpp
std::vector<Diagnostic> diags = /* build from your source */;
ctx.diagnostics().publishDiagnostics(doc, "my-language-server", diags);
// later: ctx.diagnostics().clearDiagnostics(doc);
```

`Diagnostic` carries `severity`, `range`, `message`, `source`, `code`. The host
renders squiggles + a hover popup + margin glyphs — you don't touch Scintilla.

### First-class MainWindow tabs (log viewer, diff, hex, image, …)

If your feature deserves its own kind of tab (not a text buffer), register an
`IDocumentTabFactory` under a type-id via `ctx.documents().registerType(...)`.
The host slots your `IDocumentTab` into the tab strip alongside editor tabs.
See `MAINWINDOW_TAB_TYPES_PLAN.md` for the shape and lifecycle.

### Checkable menu items (persistent on/off toggles)

For a menu item that represents an on/off state, give it a visible check
mark via `IMenuRegistry::setItemChecked(tokenId, bool)`. The first call
promotes the item to checkable; later calls just flip the mark. Use the
token's non-destructive `id()` accessor (contrast with `release()`, which
gives up ownership):

```cpp
m_toggle = ctx.menus().addItem("View/Auto-open preview", "myplugin.toggle");
ctx.menus().setItemChecked(m_toggle.id(),
                           ctx.settings().getBool("autoOpen", true)); // seed
// inside the command handler, after flipping the setting:
ctx.menus().setItemChecked(m_toggle.id(), nowEnabled);
```

Unknown tokens are a silent no-op, so a delayed callback firing after
shutdown is safe.

### Greying out menu items

When a command needs a precondition (a folder to close, a closed tab to
restore), grey its item out while the precondition is missing instead of
offering an entry that quietly does nothing:

```cpp
m_closeItem = ctx.menus().addItem("File/Close Folder", "myplugin.close");
ctx.menus().setItemEnabled(m_closeItem.id(), false);  // nothing to close yet
// ... from every place that changes the state the command needs:
ctx.menus().setItemEnabled(m_closeItem.id(), !folder.empty());
```

A disabled item stays visible but cannot be triggered, by click or by its
shortcut. The call is idempotent (repeat the same value freely) and items
start out enabled.

### Persistent status-bar segments

Beyond transient `showMessage()`, you can own an always-on indicator:

```cpp
m_segment = ctx.statusBar().addSegment("wordcount.total");
m_segment->setText("2,431 words");
// later: m_segment->setVisible(false);   // or drop the unique_ptr to remove
```

## Rules and gotchas (do not violate)

- **RAII tokens own the registration.** Every `registerCommand` / `addItem` /
  `addPanel` / `subscribe` returns a token; keep it as a member and `reset()` it
  in `shutdown()`. Dropping a token on the floor immediately revokes the thing.
- **Never store `IPluginContext&`** beyond `initialize()`. Store the individual
  service references/pointers you need. Services outlive your plugin.
- **`shutdown()` must be `noexcept`** and idempotent-safe; release everything.
- **No editor Qt/Scintilla types** in your logic — go through `IEditorService`.
  The only Qt you use is your own widgets (for docks/settings pages) and the
  factory glue.
- **One `id`, everywhere.** `plugin.json.id == info().id`, and command ids are
  globally unique (dotted, prefixed with your plugin name).
- **Threading:** all context calls happen on the host's UI thread; do not call
  services from a background thread.
- **`#include "MyPlugin.moc"`** at the end, file name matching the `.cpp`, or the
  Qt factory won't be generated.

## Translations (required if your plugin shows any text)

Every user-visible string (menu titles, dialog text, status messages) must be
translatable and shipped in **all fifteen** catalogs: `en`, `pl`, `de`, `fr`,
`es`, `pt_PT`, `pt_BR`, `nl`, `sv`, `nb`, `da`, `fi`, `it`, `cs`, `sk`.

- Wrap strings with `QObject::tr("...")` (context = your class) where you use
  QObject, or the editor's `tr_()` helper otherwise.
- Provide `Translations/MyPlugin_<locale>.ts` for every locale above and pass
  them to `mte_add_plugin(... TRANSLATIONS ...)`. The build runs `lrelease` to
  produce `.qm` files; the editor loads them by catalog name at runtime.
- Menu path segments, command titles and the command `category` are looked up
  by the host in the shared `PluginMenus` context — ship them there too. The
  category is the *Category* column of Preferences ▸ Shortcuts. Give a bar
  menu title a `&` mnemonic (`"Lo&g Analyzer"`), unique among the bar titles
  in every language.
- A plugin isn't done until all fifteen `.ts` exist and are `lrelease`-clean.

## Build, install, verify

```bash
# Windows
cmake -S . -B build -DMTEPluginSDK_DIR=<sdk>/lib/cmake/MTEPluginSDK
cmake --build build --config Release

# macOS: the template already pins the deployment target to 14.4 (set before
# project()); the flag is optional and overrides it. A CMakeLists without it
# gets the Xcode SDK's default minimum, 27.0 with Xcode 27, which older Macs
# refuse to load.
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=14.4 -DMTEPluginSDK_DIR=<sdk>/lib/cmake/MTEPluginSDK
cmake --build build

# Output: build/Plugins/MyPlugin.dll / .so (+ plugin.json). Copy both into the
# editor's Plugins/ folder, or set MTE_PLUGIN_PATH, then restart the editor.
```

Verify in the running editor: your menu item appears, the command runs, and (if
translated) the strings localise with the UI language. If the plugin doesn't
load, check the editor log (`ctx.log()` output / diagnostics dir) — the most
common causes are an `id`/`apiVersion` mismatch between `plugin.json` and
`info()`, or a missing `#include "MyPlugin.moc"`.

## Tests

Factor pure logic (text transforms, parsing) into plain functions/classes with no
Qt/host dependency and unit-test them with gtest, exactly as the first-party
plugins do (e.g. a `CommentTransform`-style class tested in `Tests/`). Keep the
host-facing glue (`IPlugin`) thin so most behaviour is testable headlessly.
