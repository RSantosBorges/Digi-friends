#!/usr/bin/env python3
"""Build platform bundles from separately supplied artwork."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
SCENE_KEYS = ("0-1", "0-2", "1-2", "0-1-2")
SCENE_MASKS = (3, 5, 6, 7)
ADAPTED_LANGUAGES = ("en", "es")


def require(path):
    if not path.exists():
        raise SystemExit(f"Missing local artwork or build input: {path}. See THIRD_PARTY_ASSETS.md.")
    return path


def copy_art(source, output):
    for item in require(source).iterdir():
        destination = output / item.name
        if item.is_dir():
            shutil.copytree(item, destination, dirs_exist_ok=True)
        else:
            shutil.copy2(item, destination)


def scenes():
    old = json.loads((ROOT / "content/legado.json").read_text(encoding="utf-8"))
    new = json.loads((ROOT / "content/novas.json").read_text(encoding="utf-8"))
    for earlier, added in zip(old["solo"], new["solo"], strict=True):
        earlier.extend(added)
    for name in SCENE_KEYS:
        old[name].extend(new[name])
    return old, new


def adapted_catalogs():
    return {
        language: json.loads((ROOT / f"content/{language}.json").read_text(encoding="utf-8"))
        for language in ADAPTED_LANGUAGES
    }


def write_kde_lines(target, new):
    body = (ROOT / "content/kde-legado.js").read_text(encoding="utf-8")

    def extend(name, rows):
        nonlocal body
        start = body.index(f"const {name} = [")
        end = body.index("\n]", start)
        additions = ",\n".join(f"    {json.dumps(row, ensure_ascii=False)}" for row in rows)
        body = body[:end] + ",\n" + additions + body[end:]

    for name, rows in zip(("lopmon", "veemon", "growlmon"), new["solo"], strict=True):
        extend(name, rows)
    extend("duos", [
        [a[1], b[1], a[0], item["action"]]
        for item in new["0-1"]
        for a, b in [item["turns"]]
    ])
    for name, group in (("lopmonGrowlmon", "0-2"), ("veemonGrowlmon", "1-2"), ("trios", "0-1-2")):
        extend(name, new[group])
    localized = {
        language: {
            "solo": data["solo"],
            "scenes": {mask: data[key] for mask, key in zip(SCENE_MASKS, SCENE_KEYS, strict=True)},
        }
        for language, data in adapted_catalogs().items()
    }
    body += f"\nconst localized = {json.dumps(localized, ensure_ascii=False)}\n"
    target.write_text(body, encoding="utf-8")


def cosmic(args):
    require(args.art / "cosmic/sprites")
    require(args.art / "cosmic/digibobos.png")
    for file in ("digibobos.py", "instalar-menu.sh"):
        shutil.copy2(ROOT / "linux" / "cosmic" / file, args.output)
    copy_art(args.art / "cosmic", args.output)
    shutil.copy2(require(args.library), args.output)


def kde(args):
    require(args.art / "kde/widget")
    require(args.art / "kde/bandeja/icone.png")
    shutil.copytree(
        ROOT / "linux/kde", args.output, dirs_exist_ok=True,
        ignore=shutil.ignore_patterns("engine.rs"),
    )
    copy_art(args.art / "kde", args.output)
    ui = args.output / "widget/contents/ui"
    _, new = scenes()
    write_kde_lines(ui / "Dueto.js", new)
    if args.library:
        module = ui / "DigiEngine"
        module.mkdir(exist_ok=True)
        shutil.copy2(require(args.library), module)


def windows(args):
    require(args.art / "windows/sprites")
    require(args.art / "windows/digibobos.ico")
    build = args.output / ".build"
    build.mkdir(exist_ok=True)
    for file in ("digibobos.c", "digibobos.rc", "windows-engine.h", "embed.py"):
        shutil.copy2(ROOT / "windows" / file, build)
    copy_art(args.art / "windows", build)
    old, _ = scenes()
    for suffix, data in {"": old, **{f".{lang}": data for lang, data in adapted_catalogs().items()}}.items():
        (build / f"cenas{suffix}.json").write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
    subprocess.run([sys.executable, str(build / "embed.py")], check=True, cwd=build)
    env = {**os.environ, "ZIG_GLOBAL_CACHE_DIR": str(build / "zig-cache")}
    subprocess.run([args.zig, "rc", "/fo", "digibobos.res", "digibobos.rc"], check=True, cwd=build, env=env)
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-gnu", "-O2", "-Wall", "-Wextra", "-Werror",
        "-c", "digibobos.c", "-o", "digibobos.o",
    ], check=True, cwd=build, env=env)
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-gnu", "-s", "-Wl,--subsystem,windows",
        "digibobos.o", "digibobos.res", str(require(args.library)), "-luser32", "-lgdi32", "-lshell32",
        "-ladvapi32", "-lbcrypt", "-lws2_32", "-luserenv", "-lntdll", "-lunwind", "-o",
        str(args.output / "DigiFriends.exe"),
    ], check=True, cwd=build, env=env)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platform", choices=("cosmic", "kde", "windows"))
    parser.add_argument("--art", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--library", type=Path)
    parser.add_argument("--zig")
    args = parser.parse_args()
    args.output = args.output.resolve()
    args.art = args.art.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    {"cosmic": cosmic, "kde": kde, "windows": windows}[args.platform](args)


if __name__ == "__main__":
    main()
