"""Canonical artifact names with read-only aliases for existing artwork trees."""

from pathlib import Path

# These names are accepted only while reading older, user-provided artwork.
# Every package writes the canonical name; never rename external artwork.
ICONS = {
    "cosmic": ("digifriends.png", "digibobos.png"),
    "windows": ("digifriends.ico", "digibobos.ico"),
}


def icon_path(root: Path, edition: str) -> tuple[str, Path]:
    canonical, legacy = ICONS[edition]
    preferred = root / canonical
    return canonical, preferred if preferred.is_file() else root / legacy
