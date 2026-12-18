#!/usr/bin/env python3
"""Load the selected GTK frontend and report setup errors to the native launcher."""
import sys


def main():
    backend = sys.argv.pop(1)
    try:
        if backend == "layer":
            import digifriends as frontend
        else:
            import digi_generic as frontend
        from gi.repository import Gdk, GLib
    except (ImportError, AttributeError, ValueError, OSError) as error:
        # The ELF knows how to show this failure without PyGObject.
        print(f"DigiFriends: dependência da interface indisponível: {error}", file=sys.stderr)
        return 69

    GLib.set_prgname("digifriends")
    Gdk.set_program_class("DigiFriends")
    return frontend.main() or 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except KeyboardInterrupt:
        # The parent forwards SIGINT and then removes its private runtime tree.
        # Ctrl+C is a normal request to close, not an exception to print.
        raise SystemExit(130) from None
