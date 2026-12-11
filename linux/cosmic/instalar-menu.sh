#!/usr/bin/env bash
set -euo pipefail

base=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
applications="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
launcher="$applications/io.prismstation.digibobos.cosmic.desktop"
mode=${1:---ajuda}

if (( $# > 1 )); then
    printf 'Uso: bash instalar-menu.sh --instalar | --desinstalar\n' >&2
    exit 2
fi
case "$mode" in
    --instalar) ;;
    --desinstalar) [[ -d "$applications" ]] || exit 0 ;;
    --ajuda)
        printf 'Uso: bash instalar-menu.sh --instalar | --desinstalar\n'
        exit 0 ;;
    *)
        printf 'Uso: bash instalar-menu.sh --instalar | --desinstalar\n' >&2
        exit 2 ;;
esac

if [[ "$mode" == --instalar ]]; then
    # Exec tem regras de escape próprias. Recuse caminhos que exigem escapes.
    case "$base" in
        *'$'*|*'`'*|*'%'*|*'\'*|*'"'*|*$'\n'*|*$'\r'*|*$'\t'*)
            printf 'Caminho incompatível com o atalho: %s\n' "$base" >&2
            exit 2 ;;
    esac
    [[ -r "$base/digibobos.py" && -r "$base/digibobos.png" &&
       -r "$base/libdigi_friends_core.so" && -d "$base/sprites" ]] || {
        printf 'Mantenha juntos o script, a imagem, o motor Rust e a pasta de sprites.\n' >&2
        exit 2
    }
    mkdir -p -- "$applications"
fi

exec {lock}<"$applications"
flock -x "$lock"
if [[ -e "$launcher" || -L "$launcher" ]]; then
    if [[ -L "$launcher" || ! -f "$launcher" ]] ||
       ! grep -Fxq 'X-Digibobos-Menu-Installer=true' "$launcher"; then
        printf 'Já existe um atalho com esse nome: %s\n' "$launcher" >&2
        exit 3
    fi
fi

if [[ "$mode" == --desinstalar ]]; then
    rm -f -- "$launcher"
    exit 0
fi

temp=$(mktemp -- "$applications/.digibobos-cosmic.XXXXXXXX")
trap 'rm -f -- "$temp"' EXIT
cat > "$temp" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Digibobos
Comment=Lopmon, Veemon e Growlmon passeiam pelo desktop
Exec=/usr/bin/env GDK_BACKEND=wayland PYTHONDONTWRITEBYTECODE=1 /usr/bin/python3 "$base/digibobos.py"
TryExec=/usr/bin/python3
Icon=$base/digibobos.png
Terminal=false
OnlyShowIn=COSMIC;
Categories=Utility;Amusement;
StartupNotify=false
X-Digibobos-Menu-Installer=true
DESKTOP
chmod 644 -- "$temp"
mv -fT -- "$temp" "$launcher"
printf 'Atalho instalado. Procure por Digibobos no menu do COSMIC.\n'
