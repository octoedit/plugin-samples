# Copyright (c) 2026 Krzysztof Hawrylewicz
# SPDX-License-Identifier: MIT
# Part of the OctoEdit sample plugins (https://octoedit.com).

"""Hello Python -- sample plugin covering the whole ctx surface.

The editor discovers this package, starts a Python worker process, the
worker imports this module and calls register(ctx). The menu items, dock
panel and Preferences page registered below are then routed back to the
functions in this file as the user interacts with them.

The sections cover, in order: commands, menus and the status bar;
ctx.editor; a declarative dock panel with ctx.ui; a declarative
Preferences page; events.

Documentation: https://docs.octoedit.com/develop/python-plugins/
"""
import mte  # noqa: F401
from mte.ui import Button, Checkbox, Column, Label, LineEdit, NumberSpin, Row


def register(ctx):

    # --------------------------------------------------------------
    # Commands, menus, status bar
    # --------------------------------------------------------------

    @ctx.commands.command(id="helloPython.sayHi",
                          title="Say Hi (Python)",
                          category="Hello",
                          shortcut="Ctrl+Alt+P")
    def _say_hi():
        ctx.status.show("Hello from Python!", timeout_ms=3000)
        ctx.log.info("helloPython: Say Hi command invoked.")

    ctx.menus.add_item("Plugins/Hello Python/Say Hi", "helloPython.sayHi")

    # --------------------------------------------------------------
    # ctx.editor
    # --------------------------------------------------------------

    @ctx.commands.command(id="helloPython.report",
                          title="Report buffer stats (Python)",
                          category="Hello",
                          shortcut="Ctrl+Alt+Shift+P")
    def _report():
        doc = ctx.editor.active_document()
        if not doc:
            ctx.status.show("no document open", level="warning")
            return
        total_chars = ctx.editor.length(doc)
        text = ctx.editor.text(doc)
        word_count = len(text.split())
        line_count = text.count("\n") + 1 if text else 0
        lang = ctx.editor.colorizer_id(doc) or "plain text"
        ctx.status.show(
            f"{line_count} lines · {word_count} words · "
            f"{total_chars} bytes · lang={lang}",
            timeout_ms=5000)
        ctx.log.info(
            f"helloPython: doc {doc}: {line_count}L / {word_count}W / "
            f"{total_chars}B ({lang})")

    ctx.menus.add_item("Plugins/Hello Python/Report buffer stats",
                       "helloPython.report")

    # --------------------------------------------------------------
    # Declarative dock panel + ctx.ui
    #
    # Panel with an input field, checkbox, and two buttons that both
    # (a) read the current input via ctx.ui.get and (b) demonstrate
    # binds + on_change firing back through the RPC callback path.
    # --------------------------------------------------------------

    @ctx.commands.command(id="helloPython.echo",
                          title="Echo greeting (Python)")
    def _echo():
        who = ctx.ui.get("helloPython.panel", "who") or "world"
        loud = (ctx.ui.get("helloPython.panel", "loud") or "false") == "true"
        message = f"HELLO, {who.upper()}!" if loud else f"hello, {who}."
        ctx.status.show(message, timeout_ms=4000)

    @ctx.commands.command(id="helloPython.clear",
                          title="Clear greeting field (Python)")
    def _clear():
        ctx.ui.set("helloPython.panel", "who", "")

    def _on_who_changed(value: str) -> None:
        ctx.log.info(f"helloPython: 'who' changed to {value!r}")

    who_handler = ctx.docks.on_change(_on_who_changed)

    ctx.docks.add_panel(
        id="helloPython.panel",
        title="Hello Python",
        area="right",
        # Start hidden so the sample's dock does not pop up unbidden on
        # every launch (open it from the Window menu when needed).
        initially_visible=False,
        form=Column([
            Label(text="Say hello to:"),
            LineEdit(id="who", placeholder="name...",
                     default="world",
                     binds="settings:lastWho",
                     on_change=who_handler),
            Row([
                Checkbox(id="loud", label="Loud",
                         binds="settings:loud"),
                NumberSpin(id="volume", default=5, min=1, max=10,
                           binds="settings:volume"),
            ]),
            Row([
                Button(text="Echo", on_click="helloPython.echo"),
                Button(text="Clear", on_click="helloPython.clear"),
            ]),
        ]),
    )

    # --------------------------------------------------------------
    # Declarative Preferences page
    # --------------------------------------------------------------

    ctx.settings_page.register(
        category="Plugins/Hello Python",
        title="Hello Python",
        form=Column([
            Label(text="Defaults for the Hello Python side panel:"),
            LineEdit(id="lastWho", placeholder="name...",
                     binds="settings:lastWho"),
            Checkbox(id="loud", label="Shout by default",
                     binds="settings:loud"),
            NumberSpin(id="volume", default=5, min=1, max=10,
                       binds="settings:volume"),
        ]),
    )

    # --------------------------------------------------------------
    # Events
    # --------------------------------------------------------------

    @ctx.events.on_document_saved
    def _on_saved(ev):
        ctx.log.info(f"helloPython: document {ev.document} saved.")
