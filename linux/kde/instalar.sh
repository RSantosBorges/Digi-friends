#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
name=io.prismstation.digibobos
data="${XDG_DATA_HOME:-$HOME/.local/share}"
config="${XDG_CONFIG_HOME:-$HOME/.config}"
bin="$HOME/.local/bin"
legacy_app="$data/applications/$name.desktop"
legacy_auto="$config/autostart/$name.desktop"
app="$data/applications/$name.kde.desktop"
auto="$config/autostart/$name.kde.desktop"
widget="$data/plasma/plasmoids/$name"
assets="$data/digibobos"
marker="$assets/.instalado-pelo-digibobos"
mode=${1:---ajuda}
case "$mode" in
  --check|--instalar|--desinstalar) ;;
  *) printf 'Uso: bash instalar.sh --check | --instalar [--autostart] | --desinstalar\n'; exit 0 ;;
esac
if (( $# > 2 )) || { (( $# == 2 )) && [[ "$mode:${2:-}" != --instalar:--autostart ]]; }; then
    printf 'Opção desconhecida.\n' >&2; exit 2
fi
is_kde_shortcut() {
    local path=$1
    [[ ! -L "$path" && -f "$path" ]] &&
        grep -Fxq -- "Exec=\"$bin/digibobos\"" "$path" &&
        grep -Fxq 'OnlyShowIn=KDE;' "$path"
}
if [[ "$mode" != --check ]]; then
    if [[ "$mode" == --instalar ]]; then
        mkdir -p -- "$data"
    fi
    [[ -d "$data" ]] || { printf "Nenhuma instalação do Digibobos encontrada.\n" >&2; exit 3; }
    # O diretório XDG permanece no lugar na instalação e na desinstalação.
    exec {lock}<"$data"
    flock -x "$lock"

    # Mantenha os atalhos de uma instalação KDE anterior. O nome antigo
    # também foi usado pelo COSMIC, que tem um Exec diferente.
    if [[ -f "$marker" ]]; then
        if [[ ! -e "$app" && ! -L "$app" ]] && is_kde_shortcut "$legacy_app"; then
            app=$legacy_app
        fi
        if [[ ! -e "$auto" && ! -L "$auto" ]] && is_kde_shortcut "$legacy_auto"; then
            auto=$legacy_auto
        fi
    fi
    for path in "$bin/digibobos" "$widget" "$app" "$assets" "$auto" "$marker"; do
        if [[ -L "$path" ]]; then
            printf 'Link simbólico em um destino do Digibobos: %s\n' "$path" >&2
            exit 3
        fi
    done
    for path in "$app" "$auto"; do
        if [[ -e "$path" ]] && ! is_kde_shortcut "$path"; then
            printf 'Atalho em uso por outra instalação: %s\n' "$path" >&2
            exit 3
        fi
    done
fi
if [[ "$mode" == --desinstalar ]]; then
    [[ -f "$marker" ]] || { printf "Nenhuma instalação do Digibobos encontrada.\n" >&2; exit 3; }
    if [[ -x "$bin/digibobos" ]]; then
        "$bin/digibobos" --remove-widget || { printf 'Feche Digibobos na bandeja e repita dentro da sessão do Plasma.\n' >&2; exit 3; }
    fi
    rm -f -- "$bin/digibobos" "$app" "$auto"
    rm -rf -- "$widget" "$assets"
    printf 'Digibobos removido.\n'
    exit 0
fi
for tool in c++ pkg-config plasmashell; do
    command -v "$tool" >/dev/null || { printf 'Dependência ausente: %s (veja LEIA-ME.md)\n' "$tool" >&2; exit 1; }
done
pkg-config --exists Qt6Widgets Qt6DBus || { printf 'Faltam os arquivos de desenvolvimento do Qt 6 (veja LEIA-ME.md).\n' >&2; exit 1; }
tmp=$(mktemp -d)
pending=
staged_assets=
cleanup() {
    if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi
    if [[ -n "$staged_assets" ]]; then rm -rf -- "$staged_assets"; fi
    rm -rf -- "$tmp"
}
trap cleanup EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM
# pkg-config retorna uma lista de argumentos, não um único argumento.
# shellcheck disable=SC2046
c++ -std=c++17 -O2 -fPIC -Wall -Wextra -Werror bandeja/main.cpp -o "$tmp/digibobos" $(pkg-config --cflags --libs Qt6Widgets Qt6DBus)
if [[ "$mode" == --check ]]; then
    printf 'Compilação OK.\n'
    "$tmp/digibobos" --check-plasma
    exit
fi
for path in "$bin/digibobos" "$assets/icone.png"; do
    case "$path" in
        *'$'*|*'`'*|*'%'*|*'\'*|*'"'*|*$'\n'*|*$'\r'*|*$'\t'*)
            printf 'Caminho incompatível com o atalho: %s\n' "$path" >&2; exit 2 ;;
    esac
done
if [[ ! -f "$marker" ]]; then
    for path in "$bin/digibobos" "$widget" "$app" "$assets" "$auto"; do
        if [[ -e "$path" ]]; then
            printf 'Destino existente sem marcador do instalador: %s\n' "$path" >&2
            exit 3
        fi
    done
    # Reserve os destinos antes de copiar arquivos. O marcador também permite
    # repetir uma tentativa interrompida depois desta etapa.
    staged_assets=$(mktemp -d -- "$data/.digibobos.XXXXXXXX")
    touch -- "$staged_assets/${marker##*/}"
    mv -nT -- "$staged_assets" "$assets"
    if [[ -e "$staged_assets" ]]; then
        printf 'O destino apareceu durante a instalação: %s\n' "$assets" >&2
        exit 3
    fi
    staged_assets=
fi

publish_file() {
    local mode=$1 source=$2 destination=$3
    pending=$(mktemp -- "$(dirname -- "$destination")/.digibobos.XXXXXXXX")
    install -m "$mode" -- "$source" "$pending"
    mv -fT -- "$pending" "$destination"
    pending=
}

mkdir -p -- "$widget" "$bin" "$data/applications"
cat > "$tmp/digibobos.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Digibobos
Comment=Lopmon, Veemon e Growlmon na área de trabalho
Exec="$bin/digibobos"
Icon=$assets/icone.png
Terminal=false
OnlyShowIn=KDE;
Categories=Utility;Amusement;
StartupNotify=false
DESKTOP
cp -a -- widget/. "$widget/"
publish_file 644 bandeja/icone.png "$assets/icone.png"
publish_file 755 "$tmp/digibobos" "$bin/digibobos"
publish_file 644 "$tmp/digibobos.desktop" "$app"
if [[ "${2:-}" == --autostart ]]; then
    mkdir -p -- "$config/autostart"
    publish_file 644 "$tmp/digibobos.desktop" "$auto"
fi
printf 'Instalado. Procure por Digibobos no menu do KDE ou execute: "%s"\n' "$bin/digibobos"
