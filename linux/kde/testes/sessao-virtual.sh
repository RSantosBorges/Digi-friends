#!/usr/bin/env bash
# Verificação opcional: inicia Plasma e KWin separados, sem acesso à sessão principal.
set -euo pipefail
if [[ ${1:-} != --internal ]]; then
    exec dbus-run-session -- bash "$0" --internal
fi
project=$(cd -- "$(dirname -- "$0")/.." && pwd)
testroot=$(mktemp -d)
kwin= plasma= launcher_pid=
cleanup() {
    for pid in "$launcher_pid" "$plasma" "$kwin"; do
        [[ -n "$pid" ]] && kill "$pid" 2>/dev/null || true
    done
    wait 2>/dev/null || true
    if command -v fusermount3 >/dev/null; then fusermount3 -u "$testroot/run/doc" >/dev/null 2>&1 || true; fi
    rm -rf -- "$testroot" || true
}
trap cleanup EXIT
mkdir -p "$testroot"/{home,run,config,data,cache}
chmod 700 "$testroot/run"
unset DISPLAY WAYLAND_DISPLAY QT_WAYLAND_RECONNECT
export HOME="$testroot/home" XDG_CONFIG_HOME="$testroot/config"
export XDG_DATA_HOME="$testroot/data" XDG_CACHE_HOME="$testroot/cache"
export XDG_RUNTIME_DIR="$testroot/run" XDG_CURRENT_DESKTOP=KDE KDE_SESSION_VERSION=6
export QT_QUICK_BACKEND=software QT_FORCE_STDERR_LOGGING=1 KWIN_COMPOSE=Q
export PATH="/usr/bin:/bin"
kwin_wayland --virtual --width 1920 --height 1080 --socket digifriends-kde-test >"$testroot/kwin.log" 2>&1 &
kwin=$!
for i in {1..30}; do
    [[ -S "$XDG_RUNTIME_DIR/digifriends-kde-test" ]] && break
    if ! kill -0 "$kwin" 2>/dev/null; then cat "$testroot/kwin.log" >&2; exit 10; fi
    sleep .2
done
test -S "$XDG_RUNTIME_DIR/digifriends-kde-test"
export WAYLAND_DISPLAY=digifriends-kde-test QT_QPA_PLATFORM=wayland
dbus-update-activation-environment HOME XDG_RUNTIME_DIR XDG_CONFIG_HOME XDG_DATA_HOME XDG_CACHE_HOME WAYLAND_DISPLAY QT_QPA_PLATFORM XDG_CURRENT_DESKTOP KDE_SESSION_VERSION
bash "$project/instalar.sh" --instalar --autostart
plasmashell --no-respawn >"$testroot/plasma.log" 2>&1 &
plasma=$!
for i in {1..20}; do
    if "$HOME/.local/bin/digifriends-kde" --check-plasma >/dev/null 2>&1; then break; fi
    sleep .4
done
"$HOME/.local/bin/digifriends-kde" --check-plasma || { tail -35 "$testroot/plasma.log" >&2; exit 11; }
qdbus=
for path in qdbus6 qdbus-qt6 /usr/lib64/qt6/bin/qdbus /usr/lib/qt6/bin/qdbus; do
    if command -v "$path" >/dev/null; then qdbus=$path; break; fi
done
test -n "$qdbus"
ev() { "$qdbus" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$1"; }
launcher="$XDG_DATA_HOME/applications/io.prismstation.digifriends.kde.desktop"
desktop-file-validate "$launcher"
name=io.prismstation.digifriends
widget_count="let n=0; desktops().forEach(d=>n+=d.widgets('$name').length); print(String(n));"
# Preserve choices written by the previous KDE edition.
mkdir -p "$XDG_CONFIG_HOME/DigiFriends"
printf '[General]\nlanguage=en\n' > "$XDG_CONFIG_HOME/DigiFriends/KDE.ini"

# An applet added by the user is not managed or removed by the tray.
ev "desktopsForActivity(currentActivity())[0].addWidget('$name');" >/dev/null
[[ $(ev "$widget_count") == 1 ]]
if timeout 10 "$HOME/.local/bin/digifriends-kde" >"$testroot/manual.log" 2>&1; then exit 16; fi
grep -F 'adicionado manualmente' "$testroot/manual.log"
[[ $(ev "$widget_count") == 1 ]]
if bash "$project/instalar.sh" --desinstalar >"$testroot/manual-uninstall.log" 2>&1; then exit 17; fi
grep -F 'adicionado manualmente' "$testroot/manual-uninstall.log"
test -e "$launcher"
[[ $(ev "$widget_count") == 1 ]]
ev "desktops().forEach(d=>d.widgets('$name').forEach(w=>w.remove()));" >/dev/null

# Compatibility fixture: an independently placed widget with the old ID.
legacy=io.prismstation.digibobos
widgets="$XDG_DATA_HOME/plasma/plasmoids"
mkdir -p -- "$widgets/$legacy/contents/ui"
sed "s/$name/$legacy/g" "$widgets/$name/metadata.json" > "$widgets/$legacy/metadata.json"
cat > "$widgets/$legacy/contents/ui/main.qml" <<'QML'
import org.kde.plasma.plasmoid
PlasmoidItem {}
QML
legacy_count="let n=0; desktops().forEach(d=>n+=d.widgets('$legacy').length); print(String(n));"
ev "desktopsForActivity(currentActivity())[0].addWidget('$legacy');" >/dev/null
[[ $(ev "$legacy_count") == 1 ]]
if timeout 10 "$HOME/.local/bin/digifriends-kde" >"$testroot/legacy.log" 2>&1; then exit 18; fi
grep -F 'edição KDE antiga' "$testroot/legacy.log"
[[ $(ev "$legacy_count") == 1 ]]
[[ $(ev "$widget_count") == 0 ]]
ev "desktops().forEach(d=>d.widgets('$legacy').forEach(w=>w.remove()));" >/dev/null

gio launch "$launcher" >"$testroot/tray.log" 2>&1
for i in {1..35}; do
    [[ -s "$XDG_RUNTIME_DIR/digifriends-kde.lock" ]] && break
    sleep .2
done
read -r launcher_pid < "$XDG_RUNTIME_DIR/digifriends-kde.lock"
[[ $(readlink "/proc/$launcher_pid/exe") == "$HOME/.local/bin/digifriends-kde" ]]
echo 'OK: o atalho KDE iniciou o binário Qt.'
for i in {1..15}; do
    [[ $(ev "$widget_count") == 1 ]] && break
    sleep .6
done
if [[ $(ev "$widget_count") != 1 ]]; then tail -40 "$testroot/plasma.log" >&2; cat "$testroot/tray.log" >&2; exit 12; fi
"$HOME/.local/bin/digifriends-kde"
if "$HOME/.local/bin/digifriends-kde" --remove-widget 2>/dev/null; then echo 'FAIL: permitiu remover com bandeja aberta' >&2; exit 13; fi
for i in {1..15}; do
    if "$qdbus" org.kde.StatusNotifierWatcher /StatusNotifierWatcher org.kde.StatusNotifierWatcher.RegisteredStatusNotifierItems >"$testroot/sni.log" 2>/dev/null &&
        grep -q "StatusNotifierItem" "$testroot/sni.log"; then break; fi
    sleep .4
done
grep -q "StatusNotifierItem" "$testroot/sni.log"
cat "$testroot/sni.log"
widget_js="const w=desktops().find(d=>d.widgets('io.prismstation.digifriends').length>0).widgets('io.prismstation.digifriends')[0]; w.currentConfigGroup=['General'];"
[[ $(ev "$widget_js print(w.readConfig('accountName',''));") == "${USER:-amigo}" ]]
[[ $(ev "$widget_js print(w.readConfig('language',''));") == "en" ]]
echo 'OK: idioma salvo na edição anterior foi preservado.'
check_scene() {
    local key=$1 message=$2 before after
    before=$(grep -Fc "$message" "$testroot/plasma.log" || true)
    ev "$widget_js w.writeConfig('$key',1); w.reloadConfig();" >/dev/null
    for i in {1..65}; do
        after=$(grep -Fc "$message" "$testroot/plasma.log" || true)
        if (( after > before )); then printf 'OK: %s\n' "$message"; return; fi
        sleep 1
    done
    tail -80 "$testroot/plasma.log" >&2
    return 15
}
check_scene partyRequest 'cena da dupla concluída, grupo 3'
check_scene lopmonGrowlmonRequest 'cena da dupla concluída, grupo 5'
check_scene veemonGrowlmonRequest 'cena da dupla concluída, grupo 6'
check_scene trioRequest 'cena do trio concluída'
if grep -E 'io\.prismstation\.digifriends.*(Cannot open|Failed to load|ReferenceError|TypeError)' "$testroot/plasma.log"; then exit 14; fi
kill "$launcher_pid"
for i in {1..15}; do
    if ! kill -0 "$launcher_pid" 2>/dev/null; then break; fi
    sleep .2
done
launcher_pid=
bash "$project/instalar.sh" --desinstalar
sleep 1
[[ $(ev "$widget_count") == 0 ]]
test ! -e "$XDG_CONFIG_HOME/autostart/io.prismstation.digifriends.kde.desktop"
printf 'OK: instalação, bandeja, widget, três duplas, trio e desinstalação.\n'
