#!/usr/bin/env bash
# Development test only. Users launch the ELF, not this script.
set -euo pipefail
app=$(realpath "${1:?usage: test-detection.sh /path/to/digi-friends}")
check() {
  local desktop=$1 session=$2 expect_name=$3 expect_backend=$4 result
  result=$(env -i XDG_CURRENT_DESKTOP="$desktop" XDG_SESSION_TYPE="$session" "$app" --diagnose)
  grep -Fxq "desktop=$expect_name" <<<"$result"
  grep -Fxq "session=$session" <<<"$result"
  grep -Fxq "backend=$expect_backend" <<<"$result"
}
check 'ubuntu:GNOME' wayland GNOME gtk
check GNOME x11 GNOME gtk
check XFCE x11 XFCE gtk
check XFCE wayland XFCE gtk
check KDE wayland KDE 'layer (fallback: gtk)'
check KDE x11 KDE gtk
check COSMIC wayland COSMIC 'layer (fallback: gtk)'
check MATE x11 MATE gtk
check X-Cinnamon x11 Cinnamon gtk
check 'NotKDE' wayland generic gtk
check 'Other' x11 generic gtk
check LXQt x11 LXQt gtk
check Hyprland wayland Hyprland gtk
env -i DISPLAY=:1 XDG_SESSION_DESKTOP=plasma "$app" --diagnose | grep -Fxq 'session=x11'
env -i WAYLAND_DISPLAY=wayland-1 DESKTOP_SESSION=cosmic "$app" --diagnose | grep -Fxq 'backend=layer (fallback: gtk)'
env -i "$app" --diagnose --backend=layer | grep -Fxq 'backend=layer'
if env -i "$app" > /dev/null 2>&1; then
  printf '%s\n' 'Execution without a graphical session erroneously succeeded.' >&2
  exit 1
fi
printf '%s\n' '17 session/override checks passed.'
