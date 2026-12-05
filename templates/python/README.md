# Python plugin starter for OctoEdit

Two files, one folder. Rename, edit, drop next to the editor. That's
it — no compiler, no CMake, no build step.

## Quick start

1. **Copy this folder** somewhere outside the OctoEdit source tree and rename it to
   your plugin's short name (e.g. `wordcount/`).
2. **Edit `plugin.json`** — change these four fields:
   - `id` — reverse-DNS (`org.your-name.wordcount`); must be unique per
     installed plugin.
   - `name` — human-readable display name.
   - `vendor` — you or your team.
   - `description` — one line about what it does.
3. **Edit `main.py`** — replace the `myplugin.hello` command with what
   your plugin should actually do.
4. **Install it** — either way works:
    - Zip the folder's contents, name the archive `<anything>.mteplugin`
      (plain `.zip` works too), and install it via
      **Preferences → Plugins → Install…**; or
    - drop the folder into the editor's plugins directory:
      - **Windows**: `%LOCALAPPDATA%\7-bits\OctoEdit\Plugins\`
      - **macOS**:   `~/Library/Application Support/7-bits/OctoEdit/Plugins/`
      - **Linux**:   `~/.local/share/7-bits/OctoEdit/Plugins/`
5. **Restart the editor**. Look for
   `PluginHost: Python plugin backend enabled; …` in the diagnostics
   log — that proves the interpreter was found. Then look for your
   command under **Plugins → My Plugin → Say Hi**.

## Where the docs are

- Concise Claude-facing reference: **`PLUGIN_AUTHORING_PYTHON.md`** in
  the SDK's `share/MTEPluginSDK/` folder, next to this template (online:
  https://docs.octoedit.com/develop/python-plugins/authoring-with-claude/).
  Hand this to an AI assistant along with your feature request; the
  `CLAUDE.md` in this folder points Claude Code at it.
- Full human reference: **Documentation site → Develop → Python plugins**
  (https://docs.octoedit.com/develop/python-plugins/) — one page per
  service (`ctx.commands` / `ctx.menus` / `ctx.events` / `ctx.log` /
  `ctx.status`) plus events, packaging, and troubleshooting.

## Hard rules you should not break

- `register(ctx)` **must** be a top-level function, `def` on column 0.
  Not a method, not a class attribute, not `async def`.
- Never `print()`. The worker's stdout is the RPC channel. Use
  `ctx.log.info(...)`.
- No `import` beyond the Python standard library + `mte` unless you
  declared it in `plugin.json`'s `pyRequires` (installed into a
  per-plugin venv on first launch) or vendored it inside the plugin
  folder with a `sys.path` prepend at the top of `main.py`.
- No Qt / PySide / Scintilla imports. They are not available in the
  worker process.

## What's included today (Phase 1 + Phase 2)

- `ctx.commands` — menu-driven actions with keyboard shortcuts.
- `ctx.menus` — menu items and separators, path-based (`Plugins/…/…`).
- `ctx.events` — typed subscriptions to
  opened / closed / saved / selection changed / active document
  changed / app about to quit.
- `ctx.log` — `trace/debug/info/warning/error` diagnostics.
- `ctx.status` — transient notifications on the status bar.
- **`ctx.editor` (Phase 2)** — sync buffer / selection / caret / search /
  file ops / indentation. Every call returns a plain Python value:
  ``text = ctx.editor.text(doc)``.
- **`ctx.settings` / `ctx.app_settings` (Phase 2)** — persistent typed
  key/value config, scoped per plugin; `app_settings` is a read-only view
  of the editor's global config.
- **`ctx.completions` (Phase 2)** — register a completion provider with
  ``@ctx.completions.provider(languages=[...])``. Runs with a small
  deadline: return fast or your candidates get dropped for that
  keystroke.
- **`ctx.docks` / `ctx.settings_page` / `ctx.ui` (Phase 3)** —
  declarative dock panels and Preferences pages built from
  `mte.ui` form builders; `binds="settings:<key>"` values persist
  automatically, `ctx.ui.get/set` reads and writes live controls.
- **`ctx.line_markers`** — margin glyphs and line tints on document
  lines that follow edits (breakpoints, change strips), plus the claim
  on the symbol-margin click; `ctx.events.on_margin_clicked` reports the
  clicks. `ctx.editor.open_file_at` / `reveal_line` navigate;
  `ctx.docks.add_panel(tab_group=...)` / `is_panel_visible` group and
  query panels.
- **`.mteplugin` packages (Phase 4)** — zip of this folder, installed
  from Preferences → Plugins.
- **Per-plugin venv (Phase 5)** — declare pip requirements in
  `pyRequires` (e.g. `["requests>=2.31"]`) and the editor provisions
  a virtual environment for your plugin on first launch and runs it
  there. Offline machines can ship a pre-built `venv/` folder inside
  the package instead. A `permissions` array (e.g. `["network"]`)
  shows up read-only in the Plugins page.

All planned phases have shipped.
See `Implementation Specs/PYTHON_PLUGINS_PLAN.md`.
