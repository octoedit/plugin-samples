# Guide for Claude — Python plugin authoring

If you are an AI assistant asked to write an OctoEdit Python
plugin, **read the Python authoring guide first**: `PLUGIN_AUTHORING_PYTHON.md`
in the SDK's `share/MTEPluginSDK/` folder (the folder this template is
copied from; online at
https://docs.octoedit.com/develop/python-plugins/authoring-with-claude/).
That file is self-contained: it tells you the plugin folder
layout, every field of `plugin.json`, every method on `ctx`, every
supported event topic with its typed dataclass, a full worked
example, common-tasks recipes, and a list of anti-patterns to avoid.

This template folder is the starting point the human is expected to copy
and edit. Your job:

1. Rename `com.example.myplugin` in `plugin.json` and the id used inside
   `main.py`'s command registrations to something specific to the user's
   task (reverse-DNS, e.g. `org.your-name.wordcount`).
2. Replace the placeholder `myplugin.hello` command in `main.py` with
   what the user actually asked for.
3. Update the menu path (`Plugins/My Plugin/Say Hi`) to reflect the new
   command name.
4. Keep the two files at the top of the folder (`plugin.json`,
   `main.py`) — those are the required minimum. Feel free to add more
   `.py` modules; `main.py` can `import` from siblings via a relative
   import. Third-party packages go into `"pyRequires"` (e.g.
   `["requests>=2.31"]`) — the editor pip-installs them into a
   per-plugin venv on the plugin's first launch and runs the worker
   under it. Prefer the standard library when it does the job (no
   install pause, works offline); never import something that is
   neither stdlib, `mte`, declared in `pyRequires`, nor vendored in
   the folder. If the plugin makes network calls, also declare
   `"permissions": ["network"]` (shown to the user in the Plugins
   page).
5. Follow every hard rule in the authoring guide
   (top-level `def register(ctx):`, no `print`, no third-party imports,
   no Qt / PySide / Scintilla).
6. Prefer the higher-phase services when the task allows:
   - Buffer / caret / selection work → `ctx.editor.text(doc)`,
     `ctx.editor.replace_selection(doc, s)`, `ctx.editor.caret(doc)`.
   - Persistent config → `ctx.settings.get(key, default)` /
     `ctx.settings.set(key, value)`. Read-only app-wide config via
     `ctx.app_settings.get(mte.keys.EDITOR_FONT_SIZE, 11)` — the
     well-known key names live in `mte.keys`. Per-project overrides
     (a repo's `.editorconfig`) via
     `ctx.document_settings.get_bool(doc, key, default)`.
   - Live status-bar state → `seg = ctx.status.add_segment("my.id")`,
     then `seg.set_text(...)` / `seg.set_visible(...)`. Use this, not
     `ctx.status.show()`, for anything that stays on screen —
     `show()` is for transient notifications and they do not clobber
     each other.
   - Squiggles / margin glyphs → `ctx.diagnostics.publish(doc,
     "<your source>", [mte.Diagnostic(start=, end=, message=,
     severity=mte.SEVERITY_WARNING)])`. Send the COMPLETE set each
     time; it replaces what you published before for that source.
   - Colours for your own UI → `ctx.theme.register_category(id,
     label, default_light=, default_dark=)` once, then
     `ctx.theme.resolve_color(id)` when painting, re-reading it on
     `ctx.events.on_theme_changed`.
   - Side-by-side diff → `ctx.compare.open(mte.CompareSource(...),
     mte.CompareSource(...))`; each side is a `path=` or `content=`.
   - Auto-completion → `@ctx.completions.provider(languages=[...])`
     returning a list of `mte.CompletionItem`. The callback must return
     within the host's ~30 ms deadline or its results are dropped for
     that keystroke — it runs on the typing hot path, so answer from a
     prebuilt cache, never do I/O in it.
   - Dock side panels → build a form with `from mte.ui import Column,
     Row, Label, Button, Checkbox, LineEdit, NumberSpin, ComboBox`,
     then `ctx.docks.add_panel(id=, title=, area=, form=)`. Values
     stored in `binds="settings:<key>"` auto-persist through
     `ctx.settings`. Buttons route `on_click` to your registered
     commands; other controls fire `on_change` callbacks allocated
     via `ctx.docks.on_change(callback)`. Read / write live values
     with `ctx.ui.get(panel_id, control_id)` and `ctx.ui.set(...)`.
     Pass `initially_visible=False` so the panel does not pop up on
     startup, then `ctx.docks.set_panel_visible(panel, True)` from the
     command that opens it (it also raises the panel to the front;
     idempotent, unknown ids ignored). Several panels that belong
     together → the same `tab_group="<your.id>/panels"` in one area
     stacks them as tabs of one dock (a saved user layout wins);
     `ctx.docks.is_panel_visible(panel)` says whether one is open (a
     back tab counts as open), so a task can show its panels and put
     back exactly what the user had.
   - Jumping to a place → `ctx.editor.open_file_at(path,
     mte.EditorPosition(line, column))` opens/activates, places the
     caret, unfolds, scrolls and focuses in one call (0-based,
     clamped); `ctx.editor.reveal_line(doc, line)` only scrolls a view
     to a line without moving the caret or taking focus.
   - Marks on lines (breakpoints, change strips, a current-line arrow)
     → `kind = ctx.line_markers.register_kind(glyph=mte.GLYPH_CIRCLE,
     glyph_color="<your theme category>", line_tint="", z_order=0)`
     once in `register()` (it can fail: the editor has few marker
     slots), then `ctx.line_markers.add_marker(kind, doc, line)`; the
     marker follows edits (`line_of(marker)`, `markers(kind, doc)`).
     Colours are theme categories you registered with `ctx.theme`.
   - Clicks in the symbol margin → `@ctx.events.on_margin_clicked`
     (`mte.MarginClicked(document, line, margin, modifiers)`). A click
     there toggles a bookmark unless a plugin holds
     `ctx.line_markers.claim_margin_click()`; claim it only if your
     plugin gives the plain click a meaning of its own.
   - Preferences pages → `ctx.settings_page.register(category=,
     title=, form=)`; same builders, same `binds` semantics. Category
     is a slash-separated path in the Preferences tree.
   - Persistent on/off menu toggles → keep the handler id that
     `ctx.menus.add_item(path, command_id)` returns and call
     `ctx.menus.set_item_checked(item, bool)` with it to show a check
     mark: once at register-time to seed it from the persisted
     setting, again inside the command when the state flips.
   - Asking the user something (a file / folder, one line of text, a
     pick from a list, OK on a message, yes / no) → `ctx.prompts`,
     never a window of your own:
     ```python
     path = ctx.prompts.ask_save_path("myPlugin.exportPath", "Export", "report.txt", "Text files (*.txt)")
     name = ctx.prompts.ask_text("myPlugin.name", "Rename", "New name:")
     i    = ctx.prompts.ask_item("myPlugin.profile", "Profile", "Pick one:", names)
     if ctx.prompts.ask_yes_no("myPlugin.overwrite", "Export", "Overwrite?"): ...
     ctx.prompts.show_warning("myPlugin.failed", "Export", "The folder is read-only.")
     ```
     Also `ask_directory`, `ask_open_path`, `ask_open_paths`,
     `show_information`. The first argument is a stable machine id (never shown;
     tests answer by it); a cancelled prompt answers `None` (`[]` for
     `ask_open_paths`, `False` for `ask_yes_no`). The calls block until
     the user answers: make them from a `def` command handler, never
     from `async def`, completion providers or dock `on_change`
     callbacks.
   - Menu items whose command needs a precondition →
     `ctx.menus.set_item_enabled(item, bool)` greys the item out while
     the precondition is missing (idempotent; items start enabled).
   - Syntax colouring → `ctx.languages`: `available()` lists what the
     host knows, `language_for(doc)` / `set_language_for(doc, id)` read
     or override a document's language ("" clears it),
     `auto_detect_for(doc)` undoes an override, and
     `register(id=, name=, lexer=, extensions=, keywords=, styles=)`
     contributes a whole definition in the same shape the shipped
     `colorizers/*.json` use — style and keyword-group *names*, never
     backend ids. Keep the returned handler id; `unregister(id)`
     withdraws the language and restores whatever it replaced.

When you deliver the plugin, tell the user to install it either way:

- Zip the folder's **contents** (plugin.json at the archive root or
  inside one wrapper folder — both work), name it `<name>.mteplugin`,
  and use **Preferences → Plugins → Install…**. The installer
  validates the manifest and the static `register()` probe before
  touching anything, and prints a specific error dialog when the
  package is malformed.
- Or drop the folder into the per-user plugins directory
  (`%LOCALAPPDATA%\7-bits\OctoEdit\Plugins\` on Windows).

Both need an editor restart to load.

Include a debugging checklist in your response so the user can verify:

- Launch the editor from a shell where Python 3.9+ is on `PATH` (or set
  `MTE_PYTHON`).
- Look for `PluginHost: Python plugin backend enabled;` in the log.
- Look for the `[python:<id>] register() ran` line — proves your
  `register` executed.
- Click the new menu item; watch for the `[python:<id>] …` follow-up.

## Source of truth

If any statement here or in the authoring guide conflicts with what
the `mte` package actually implements (`share/MTEPluginSDK/python/mte/*.py`
in the SDK), the code wins. Read the source
before deciding a behaviour.
