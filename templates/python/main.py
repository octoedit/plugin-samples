# Copyright (c) 2026 Krzysztof Hawrylewicz
# SPDX-License-Identifier: MIT

"""My Plugin -- starter Python plugin for OctoEdit.

Replace the id, command title, and menu path with your own. See
PLUGIN_AUTHORING_PYTHON.md in the SDK's share/MTEPluginSDK/ folder (or
https://docs.octoedit.com/develop/python-plugins/) for the full ctx
API and hard rules.

Everything on `ctx` is synchronous from your callback's perspective --
``ctx.editor.text(doc)`` blocks until the host returns the value.
Callbacks run on a worker thread, so blocking is safe. Never ``print()``:
use ``ctx.log.info(...)`` instead (worker stdout is the RPC channel).
"""
import mte  # noqa: F401  -- pulls in the event-payload dataclasses


def register(ctx):
    """Called once when the editor loads this plugin.

    Register your commands, menu items, event subscriptions, completion
    providers, dock panels, and settings pages here. Keep it fast --
    register() itself runs on the worker's thread pool, but if it
    blocks for a long time the host waits for it to finish before
    showing the plugin as ready.
    """
    ctx.log.info("myplugin: register() ran")

    # --- Commands + menu ------------------------------------------------
    @ctx.commands.command(id="myplugin.hello",
                          title="Say Hi",
                          shortcut="Ctrl+Alt+Y",
                          category="MyPlugin")
    def _hello():
        # Sync access to editor buffer / caret / selection.
        doc = ctx.editor.active_document()
        if not doc:
            ctx.status.show("no document open", level="warning")
            return
        ctx.status.show(
            f"Hello from MyPlugin! ({ctx.editor.length(doc)} bytes)",
            timeout_ms=2500)
        ctx.log.info(f"myplugin: hello -- doc {doc}, "
                     f"{ctx.editor.length(doc)} bytes")

    ctx.menus.add_item("Plugins/My Plugin/Say Hi", "myplugin.hello")

    # --- Events (typed payloads) ----------------------------------------
    @ctx.events.on_document_saved
    def _saved(ev: mte.DocumentSaved):
        ctx.log.info(f"myplugin: document {ev.document} saved")

    # --- Settings (per-plugin, plugins/<id>/-scoped) --------------------
    # Increment a launch counter each time the plugin loads.
    launches = ctx.settings.get("launches", 0)
    ctx.settings.set("launches", launches + 1)
    ctx.log.info(f"myplugin: launch #{launches + 1}")

    # --- Read-only app-wide settings ------------------------------------
    # Keys defined in the C++ header AppSettingsKeys.h.
    # tab_width = ctx.app_settings.get("editor.tabWidth", 4)

    # --- Auto-completion (uncomment to enable) --------------------------
    # @ctx.completions.provider(languages=["python"])
    # def _complete(req: mte.CompletionRequest):
    #     if not req.prefix:
    #         return []
    #     return [mte.CompletionItem(text=w, kind=mte.KIND_KEYWORD)
    #             for w in ("hello", "hello_world", "helper")
    #             if w.startswith(req.prefix)]

    # --- Dock panel (uncomment to enable) -------------------------------
    # Declarative side panel with binds + on_click + on_change. Values
    # persist through ctx.settings; on_click routes to registered
    # commands; on_change fires a Python callback on user edits.
    #
    # from mte.ui import Column, Row, Label, LineEdit, Checkbox, Button
    #
    # def _on_needle_changed(value: str) -> None:
    #     ctx.log.info(f"myplugin: needle -> {value!r}")
    #
    # needle_h = ctx.docks.on_change(_on_needle_changed)
    #
    # ctx.docks.add_panel(
    #     id="myplugin.panel", title="My Plugin", area="right",
    #     form=Column([
    #         Label(text="Search:"),
    #         LineEdit(id="needle", placeholder="text...",
    #                  binds="settings:lastNeedle",
    #                  on_change=needle_h),
    #         Checkbox(id="cs", label="Case sensitive",
    #                  binds="settings:caseSensitive"),
    #         Row([Button(text="Run", on_click="myplugin.hello")]),
    #     ]),
    # )

    # --- Preferences page (uncomment to enable) -------------------------
    # Adds a page under Preferences > Plugins > My Plugin.
    #
    # from mte.ui import Column, Checkbox, NumberSpin
    # ctx.settings_page.register(
    #     category="Plugins/My Plugin", title="My Plugin",
    #     form=Column([
    #         Checkbox(id="verbose", label="Verbose logging",
    #                  binds="settings:verbose"),
    #         NumberSpin(id="cap", default=100, min=1, max=10000,
    #                    binds="settings:resultCap"),
    #     ]),
    # )

    # --- Runtime ctx.ui access ------------------------------------------
    # After registering a panel above, you can drive its widgets from
    # any command:
    #
    #   current = ctx.ui.get("myplugin.panel", "needle")
    #   ctx.ui.set("myplugin.panel", "needle", "")


# Optional -- called once when the editor unloads this plugin.
# Delete this function if you have nothing to clean up.
def unregister(ctx):
    ctx.log.info("myplugin: unregister() ran")
