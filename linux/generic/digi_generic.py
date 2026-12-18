#!/usr/bin/env python3
"""GTK window fallback for desktops without a supported desktop-overlay API."""

import argparse
import fcntl
import os
from pathlib import Path
import signal
import sys
import tempfile
import time

import cairo
from digifriends import (
    Desktop, Gdk, GLib, GLibUnix, Gtk, LANGUAGE_IDS, MENU_TEXT, Snapshot,
    account_name, language_path, load_engine, load_language, smoke,
)


WINDOW_TEXT = {
    "pt": {
        "menu": "Controles dos mascotes", "top": "Manter acima",
        "tip": "Clique nos mascotes para conversar; arraste para mudar de lugar.",
    },
    "en": {
        "menu": "Pet controls", "top": "Keep above",
        "tip": "Click a pet to chat; drag it to move it around.",
    },
    "es": {
        "menu": "Controles de las mascotas", "top": "Mantener encima",
        "tip": "Haz clic en una mascota para conversar; arrástrala para moverla.",
    },
}


class GenericDesktop(Desktop):
    """Share Rust state, assets, drawing and gestures with the COSMIC adapter."""

    shape_input = False

    def __init__(self, testing=False, config_path=None, keep_above=False):
        # The native adapter creates a layer surface; initialize just its
        # shared state here. New graphical adapters can reuse the same engine
        # and should supply the canvas allocation and local pointer positions.
        self.core = load_engine()
        seed = 15 if testing else time.monotonic_ns() ^ os.getpid()
        self.state = self.core.new(seed)
        self.language_path = config_path if config_path is not None else language_path()
        self.language = load_language(self.language_path)
        self.core.language(self.state, LANGUAGE_IDS[self.language])
        self.snapshot = Snapshot()
        self.name = account_name()
        self.paused = self.hidden = False
        self.width = self.height = 0
        self.region = self.damage = ()
        self.buttons = []
        self.plan = None

        # Use an ordinary toplevel, not override-redirect, desktop-type hints
        # or absolute positioning. In particular GNOME Wayland places it.
        self.toplevel = Gtk.Window(title="DigiFriends")
        self.toplevel.set_default_size(880, 480)
        self.toplevel.set_keep_above(keep_above)  # advisory; compositor can ignore it
        self.toplevel.connect("destroy", lambda *_: Gtk.main_quit() if Gtk.main_level() else None)

        layout = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
        bar = Gtk.Box(spacing=8, margin_top=8, margin_bottom=8, margin_start=8, margin_end=8)
        layout.pack_start(bar, False, False, 0)
        self.direct_pause = Gtk.Button()
        self.direct_pause.connect("clicked", lambda *_: self.pause())
        bar.pack_start(self.direct_pause, False, False, 0)
        self.direct_hide = Gtk.Button()
        self.direct_hide.connect("clicked", lambda *_: self.hide())
        bar.pack_start(self.direct_hide, False, False, 0)
        self.menu_button = Gtk.MenuButton()
        bar.pack_end(self.menu_button, False, False, 0)

        self.menu = Gtk.Menu()
        self.controls()
        top = Gtk.CheckMenuItem.new_with_label(WINDOW_TEXT[self.language]["top"])
        top.set_active(keep_above)
        top.connect("toggled", lambda item: self.toplevel.set_keep_above(item.get_active()))
        self.menu.insert(top, len(self.menu.get_children()) - 1)
        top.show()
        self.keep_above_item = top
        self.menu_button.set_popup(self.menu)

        self.hint = Gtk.Label(xalign=0.0, margin_start=8, margin_end=8, margin_bottom=8)
        self.hint.set_line_wrap(True)
        layout.pack_start(self.hint, False, False, 0)
        self.window = Gtk.DrawingArea()
        self.window.set_size_request(400, 300)
        self.window.add_events(Gdk.EventMask.BUTTON_PRESS_MASK | Gdk.EventMask.BUTTON_RELEASE_MASK |
                               Gdk.EventMask.POINTER_MOTION_MASK)
        for event, callback in (("draw", self.draw), ("size-allocate", self.resize),
                                ("button-press-event", self.press), ("motion-notify-event", self.motion),
                                ("button-release-event", self.release)):
            self.window.connect(event, callback)
        layout.pack_start(self.window, True, True, 0)
        self.toplevel.add(layout)
        self.refresh_menu()
        self.toplevel.show_all()
        if not testing:
            self.window.add_tick_callback(self.tick)

    def refresh_menu(self):
        super().refresh_menu()
        text = WINDOW_TEXT[self.language]
        self.direct_pause.set_label(self.pause_item.get_label())
        self.direct_hide.set_label(self.hide_item.get_label())
        self.menu_button.set_label(text["menu"])
        if hasattr(self, "keep_above_item"):
            self.keep_above_item.set_label(text["top"])
        if hasattr(self, "hint"):
            self.hint.set_text(text["tip"])

    def resize(self, _, allocation):
        self.width, self.height = allocation.width, allocation.height
        self.core.resize(self.state, self.width, self.height)
        self.invalidate()

    def hide(self):
        # Keep the control row available so hiding sprites is reversible.
        self.hidden = self.core.hide(self.state)
        self.refresh_menu()
        self.invalidate()
        if self.hidden:
            self.buttons.clear()

    def render_plan(self):
        return ([], []) if self.hidden else super().render_plan()

    def draw(self, window, cr):
        # The common overlay renderer clears to transparency. Draw into a
        # group so its clear cannot erase the regular GTK window background.
        Gtk.render_background(window.get_style_context(), cr, 0, 0, self.width, self.height)
        cr.push_group()
        super().draw(window, cr)
        cr.pop_group_to_source()
        cr.paint()
        return True

    def press(self, widget, event):
        return not self.hidden and super().press(widget, event)

    def motion(self, widget, event):
        if self.hidden:
            return False
        moved = super().motion(widget, event)
        if moved:
            self.invalidate()
        return moved


def run(testing, keep_above, config_path=None):
    app = GenericDesktop(testing, config_path, keep_above)
    signal_source = GLibUnix.signal_add(
        GLib.PRIORITY_DEFAULT, signal.SIGTERM, lambda: Gtk.main_quit() or False,
    )
    try:
        if testing:
            # Reuse the native smoke (sprites, answers, encounters and UI
            # language) plus the window-only control path.
            assert all(control.get_visible() for control in (
                app.direct_pause, app.direct_hide, app.menu_button,
            ))
            app.smoke_status = 0
            smoke(app)
        Gtk.main()
        if testing and app.smoke_status == 0:
            from types import SimpleNamespace

            # Run extra actions after the shared deterministic dialogue test.
            app.direct_hide.clicked()
            assert app.hidden and not app.render_plan()[0] and app.direct_hide.get_visible()
            app.direct_hide.clicked()
            poses, _ = app.render_plan()
            assert not app.hidden and len(poses) == 3
            surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, app.width, app.height)
            app.draw(app.window, cairo.Context(surface))
            pose = dict(poses)[0][2]
            x, y = pose.x + pose.width / 2, pose.y + pose.height / 2
            assert app.press(None, SimpleNamespace(button=1, x=x, y=y))
            assert app.motion(None, SimpleNamespace(x=x + (40 if x < app.width / 2 else -40), y=y - 35))
            assert app.release(None, SimpleNamespace(button=1))
            new_pose = dict(app.render_plan()[0])[0][2]
            assert (new_pose.x, new_pose.y) != (pose.x, pose.y)
            print("GTK window smoke OK: drag and visible controls without a tray extension", flush=True)
        return app.smoke_status if testing else 0
    finally:
        if GLib.MainContext.default().find_source_by_id(signal_source) is not None:
            GLib.source_remove(signal_source)
        app.toplevel.destroy()
        app.core.free(app.state)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--smoke", action="store_true", help="test in an isolated graphical session")
    parser.add_argument("--keep-above", action="store_true", help="request a window above other windows")
    args = parser.parse_args()
    if not Gtk.init_check()[0]:
        print("DigiFriends GTK precisa de uma sessão gráfica Wayland ou X11.", file=sys.stderr)
        return 2
    if args.smoke:
        with tempfile.TemporaryDirectory(prefix="digifriends-gtk-smoke-") as directory:
            return run(True, args.keep_above, Path(directory) / "language")
    runtime = Path(GLib.get_user_runtime_dir())
    runtime.mkdir(parents=True, exist_ok=True, mode=0o700)
    fd = os.open(runtime / "digifriends-gtk.lock", os.O_CREAT | os.O_RDWR | os.O_NOFOLLOW, 0o600)
    try:
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            return 0
        return run(False, args.keep_above)
    finally:
        os.close(fd)


if __name__ == "__main__":
    raise SystemExit(main())
