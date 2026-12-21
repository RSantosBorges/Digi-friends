"""Canonical artifact names with read-only aliases for existing artwork trees."""

from pathlib import Path

# These names are accepted only while reading older, user-provided artwork.
# Every package writes the canonical name; never rename external artwork.
ICONS = {
    "cosmic": ("digifriends.png", "digibobos.png"),
    "windows": ("digifriends.ico", "digibobos.ico"),
}


LOPMON_FRAMES = (
    *(f"small-{i}.png" for i in range(15)),
    *(f"portrait-{i}.png" for i in range(5)),
)


def lopmon_frame(root: Path, name: str) -> Path:
    """Read legacy flat artwork only when the per-character frame is absent."""
    canonical = root / "lopmon" / name
    legacy = root / name
    return legacy if not canonical.is_file() and legacy.is_file() else canonical


def icon_path(root: Path, edition: str) -> tuple[str, Path]:
    canonical, legacy = ICONS[edition]
    preferred = root / canonical
    return canonical, preferred if preferred.is_file() else root / legacy
