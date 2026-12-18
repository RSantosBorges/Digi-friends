#!/usr/bin/env python3
"""GTK window fallback for desktops without a supported desktop-overlay API."""

import argparse
import fcntl
import math
import os
from pathlib import Path
import signal
import sys
import tempfile
import time
from types import SimpleNamespace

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
        self.view_width = self.view_height = 0
        self.view_scale = 1.0
        self.inset_x = self.inset_y = 0.0
        self.compact = False
        self.monitor_limit = None
        self.region = self.damage = ()
        self.buttons = []
        self.plan = None

        # Use an ordinary toplevel, not override-redirect, desktop-type hints
        # or absolute positioning. In particular GNOME Wayland places it.
        self.toplevel = Gtk.Window(title="DigiFriends")
        self.toplevel.set_keep_above(keep_above)  # advisory; compositor can ignore it
        self.toplevel.connect("destroy", lambda *_: Gtk.main_quit() if Gtk.main_level() else None)

        layout = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
        bar = Gtk.Box(spacing=4, margin_top=4, margin_bottom=4, margin_start=4, margin_end=4)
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
        # The logical Rust canvas has its own minimum. Never impose that
        # minimum on the physical GTK window (notably with 2× desktop scale).
        self.window.set_size_request(96, 64)
        self.window.add_events(Gdk.EventMask.BUTTON_PRESS_MASK | Gdk.EventMask.BUTTON_RELEASE_MASK |
                               Gdk.EventMask.POINTER_MOTION_MASK)
        for event, callback in (("draw", self.draw), ("size-allocate", self.resize),
                                ("button-press-event", self.press), ("motion-notify-event", self.motion),
                                ("button-release-event", self.release)):
            self.window.connect(event, callback)
        layout.pack_start(self.window, True, True, 0)
        self.toplevel.add(layout)
        self.toplevel.connect("configure-event", self.update_monitor)
        self.hint.set_no_show_all(True)
        self.update_monitor()
        self.refresh_menu()
        self.toplevel.show_all()
        if not testing:
            self.window.add_tick_callback(self.tick)

    @staticmethod
    def workarea_for(window):
        display = window.get_display()
        surface = window.get_window()
        monitor = display.get_monitor_at_window(surface) if surface is not None else None
        monitor = monitor or display.get_primary_monitor()
        if monitor is None and display.get_n_monitors():
            monitor = display.get_monitor(0)
        if monitor is not None:
            workarea = monitor.get_workarea()
            return workarea if workarea.width > 0 and workarea.height > 0 else monitor.get_geometry()
        return None

    def update_monitor(self, *_):
        area = self.workarea_for(self.toplevel)
        if area is None:
            limit = 880, 480
        else:
            # GDK workarea uses logical pixels. Reserve room for the window
            # manager's titlebar/border even if the panel is already excluded.
            limit = max(1, area.width - 12), max(1, area.height - 42)
        if limit == self.monitor_limit:
            return False
        first = self.monitor_limit is None
        self.monitor_limit = limit
        self.compact = limit[0] < 650 or limit[1] < 390
        self.hint.set_visible(not self.compact)
        self.refresh_menu()
        if first:
            self.toplevel.set_default_size(min(880, limit[0]), min(480, limit[1]))
        else:
            width, height = self.toplevel.get_size()
            if width > limit[0] or height > limit[1]:
                self.toplevel.resize(min(width, limit[0]), min(height, limit[1]))
        return False

    def control_label(self, button, label, glyph):
        # Font glyphs avoid relying on any particular icon theme/Pixbuf plugin.
        button.set_label(glyph if self.compact else label)
        button.set_tooltip_text(label)
        button.get_accessible().set_name(label)

    def refresh_menu(self):
        super().refresh_menu()
        text = WINDOW_TEXT[self.language]
        self.control_label(self.direct_pause, self.pause_item.get_label(),
                           "▶" if self.paused else "Ⅱ")
        self.control_label(self.direct_hide, self.hide_item.get_label(),
                           "+" if self.hidden else "−")
        self.control_label(self.menu_button, text["menu"], "≡")
        if hasattr(self, "keep_above_item"):
            self.keep_above_item.set_label(text["top"])
        if hasattr(self, "hint"):
            self.hint.set_text(text["tip"])

    def resize(self, _, allocation):
        self.view_width, self.view_height = allocation.width, allocation.height
        # Scale only the canvas if the viewport is too small for legible
        # spacing in the simulation. Buttons above it remain full GTK size.
        # 400×280 leaves room for the existing speech/interaction layouts.
        scale = min(1.0, self.view_width / 400, self.view_height / 280)
        if scale <= 0:
            return
        self.view_scale = scale
        self.width = max(400, math.floor(self.view_width / scale))
        self.height = max(280, math.floor(self.view_height / scale))
        self.inset_x = max(0., (self.view_width - self.width * scale) / 2)
        self.inset_y = max(0., (self.view_height - self.height * scale) / 2)
        self.core.resize(self.state, self.width, self.height)
        self.damage = ()
        self.invalidate()
        self.window.queue_draw()

    def invalidate(self):
        if self.view_scale == 1:
            super().invalidate()
        elif self.width:
            self.plan = self.render_plan()
            self.window.queue_draw()

    def view_point(self, x, y):
        return self.inset_x + x * self.view_scale, self.inset_y + y * self.view_scale

    def logical_event(self, event):
        return SimpleNamespace(button=getattr(event, "button", 0),
                               x=(event.x - self.inset_x) / self.view_scale,
                               y=(event.y - self.inset_y) / self.view_scale)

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
        Gtk.render_background(window.get_style_context(), cr, 0, 0, self.view_width, self.view_height)
        cr.push_group()
        cr.save()
        cr.translate(self.inset_x, self.inset_y)
        cr.scale(self.view_scale, self.view_scale)
        super().draw(window, cr)
        cr.restore()
        cr.pop_group_to_source()
        cr.paint()
        return True

    def press(self, widget, event):
        # The shared simulation smoke passes widget=None and logical events.
        return not self.hidden and super().press(widget, self.logical_event(event) if widget is not None else event)

    def motion(self, widget, event):
        if self.hidden:
            return False
        moved = super().motion(widget, self.logical_event(event) if widget is not None else event)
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
            # Run extra actions after the shared deterministic dialogue test.
            area = app.workarea_for(app.toplevel)
            size = app.toplevel.get_size()
            if area is not None:
                assert size[0] <= area.width and size[1] <= area.height, (size, area.width, area.height)
            for control in (app.direct_pause, app.direct_hide, app.menu_button):
                assert control.get_mapped()
                coords = control.translate_coordinates(app.toplevel, 0, 0)
                allocation = control.get_allocation()
                assert coords is not None and min(coords) >= 0
                assert coords[0] + allocation.width <= size[0]
                assert coords[1] + allocation.height <= size[1]
            print(f"GTK window fits work area: {size[0]}x{size[1]}; canvas scale {app.view_scale:.2f}", flush=True)
            app.direct_hide.clicked()
            assert app.hidden and not app.render_plan()[0] and app.direct_hide.get_visible()
            app.direct_hide.clicked()
            poses, _ = app.render_plan()
            assert not app.hidden and len(poses) == 3
            surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, app.width, app.height)
            app.draw(app.window, cairo.Context(surface))
            pose = dict(poses)[0][2]
            x, y = pose.x + pose.width / 2, pose.y + pose.height / 2
            px, py = app.view_point(x, y)
            tx, ty = app.view_point(x + (40 if x < app.width / 2 else -40), y - 35)
            assert app.press(app.window, SimpleNamespace(button=1, x=px, y=py))
            assert app.motion(app.window, SimpleNamespace(x=tx, y=ty))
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
