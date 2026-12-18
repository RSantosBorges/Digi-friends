#!/usr/bin/env python3
"""Check tray language selection across restarts in an isolated Wayland session."""

import importlib.util
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import traceback


def worker(program, expected, selection):
    spec = importlib.util.spec_from_file_location("digifriends", program)
    app = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(app)
    status = 0

    class CheckedDesktop(app.Desktop):
        def __init__(self, *args, **kwargs):
            super().__init__(*args, **kwargs)
            app.GLib.idle_add(self.check_language)

        def check_language(self):
            nonlocal status
            try:
                self.check_selection(expected)
                if selection:
                    self.language_rows[selection].activate()
                    self.check_selection(selection)
                print(f"COSMIC startup: {expected}; tray selection: {selection or expected}")
            except Exception:
                traceback.print_exc()
                status = 1
            finally:
                app.Gtk.main_quit()
            return False

        def check_selection(self, language):
            assert self.language == language
            assert self.language_item.get_label() == app.MENU_TEXT[language]["language"]
            active = [code for code, row in self.language_rows.items() if row.get_active()]
            assert active == [language]

    app.Desktop = CheckedDesktop
    return app.main() or status


def main(program):
    program = program.resolve(strict=True)
    test = Path(__file__).resolve()
    with tempfile.TemporaryDirectory(prefix="digifriends-restart-") as directory:
        profile = Path(directory)
        runtime = profile / "runtime"
        runtime.mkdir(mode=0o700)
        env = os.environ.copy()
        display = Path(env.get("WAYLAND_DISPLAY", "wayland-0"))
        if not display.is_absolute():
            display = Path(env["XDG_RUNTIME_DIR"]) / display
        env.update(
            XDG_CONFIG_HOME=str(profile / "config"),
            XDG_RUNTIME_DIR=str(runtime),
            WAYLAND_DISPLAY=str(display),
            GDK_BACKEND="wayland",
        )

        def reopen(expected, selection=""):
            subprocess.run(
                [sys.executable, "-B", str(test), "--worker", str(program), expected, selection],
                env=env, check=True, timeout=20,
            )

        reopen("pt", "en")
        reopen("en", "es")
        reopen("es")
        preference = profile / "config" / "digi-friends" / "cosmic-language"
        preference.write_text("invalid\n", encoding="ascii")
        reopen("pt")


if __name__ == "__main__":
    if len(sys.argv) == 5 and sys.argv[1] == "--worker":
        raise SystemExit(worker(Path(sys.argv[2]), sys.argv[3], sys.argv[4]))
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 idiomas.py /path/to/bundle/digifriends.py")
    main(Path(sys.argv[1]))
