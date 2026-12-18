#!/usr/bin/env python3
"""Build the internal file table for the standalone Linux ELF launcher.

Files have fixed, relative bundle names. The launcher extracts only that table
to a private directory and never shells out to an archive extractor.
"""

import argparse
import json
from pathlib import Path
import re

from artwork import icon_path

ROOT = Path(__file__).resolve().parents[1]
SAFE_COMPONENT = re.compile(r"[a-zA-Z0-9_.-]+")
FRAMES = tuple(f"{pose}-{i}.png" for pose in ("front", "back") for i in range(6)) + (
    "crouch.png", "hop.png", "sit.png", "portrait-0.png", "portrait-1.png",
    "portrait-2.png", "portrait-hop.png", "damage.png",
)


def assets(root):
    # Keep the legacy images unchanged; package only the frames the app uses.
    names = [f"sprites/small-{i}.png" for i in range(15)]
    names += [f"sprites/portrait-{i}.png" for i in range(5)]
    names += [f"sprites/{pet}/{frame}" for pet in ("veemon", "growlmon") for frame in FRAMES]
    return [icon_path(root, "cosmic"), *((name, root / name) for name in names)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--art", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    inputs = [
        ("bootstrap.py", ROOT / "linux/launcher/bootstrap.py"),
        ("digifriends.py", ROOT / "linux/cosmic/digifriends.py"),
        ("digi_generic.py", ROOT / "linux/generic/digi_generic.py"),
        ("libdigi_friends_core.so", args.library),
        *assets(args.art / "cosmic"),
    ]
    for name, source in inputs:
        if not source.is_file() or any(
            part in {".", ".."} or not SAFE_COMPONENT.fullmatch(part)
            for part in name.split("/")
        ):
            parser.error(f"Arquivo obrigatório do pacote inválido: {source}")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    temp = args.output.with_suffix(".tmp")
    try:
        with temp.open("w", encoding="ascii", newline="\n") as out:
            out.write('#include "payload.h"\n')
            for i, (_, source) in enumerate(inputs):
                out.write(f"static const unsigned char file_{i}[] = {{\n")
                data = source.read_bytes()
                if not data:
                    parser.error(f"Arquivo obrigatório vazio: {source}")
                for j in range(0, len(data), 24):
                    out.write(",".join(f"0x{x:02x}" for x in data[j : j + 24]) + ",\n")
                out.write("};\n")
            out.write("const struct digi_file digi_payload[] = {\n")
            for i, (name, _) in enumerate(inputs):
                out.write(f"    {{{json.dumps(name)}, file_{i}, sizeof(file_{i})}},\n")
            out.write("};\nconst size_t digi_payload_count = sizeof(digi_payload) / sizeof(digi_payload[0]);\n")
        temp.replace(args.output)
    finally:
        temp.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
