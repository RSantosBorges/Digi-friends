#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
name=io.prismstation.digifriends
data="${XDG_DATA_HOME:-$HOME/.local/share}"
config="${XDG_CONFIG_HOME:-$HOME/.config}"
bin="$HOME/.local/bin"
app="$data/applications/$name.kde.desktop"
auto="$config/autostart/$name.kde.desktop"
widget="$data/plasma/plasmoids/$name"
assets="$data/digifriends-kde"
marker="$assets/.instalado-pelo-digifriends-kde"
mode=${1:---ajuda}
case "$mode" in
  --check|--instalar|--desinstalar) ;;
  *) printf 'Uso: bash instalar.sh --check | --instalar [--autostart] | --desinstalar\n'; exit 0 ;;
esac
if (( $# > 2 )) || { (( $# == 2 )) && [[ "$mode:${2:-}" != --instalar:--autostart ]]; }; then
    printf 'Opção desconhecida.\n' >&2; exit 2
fi
is_kde_shortcut() {
    local path=$1 executable=${2:-"$bin/digifriends-kde"}
    [[ ! -L "$path" && -f "$path" ]] &&
        grep -Fxq -- "Exec=\"$executable\"" "$path" &&
        grep -Fxq 'OnlyShowIn=KDE;' "$path"
}
lock_install_destinations() {
    if [[ "$mode" == --instalar ]]; then
        mkdir -p -- "$data"
    fi
    [[ -d "$data" ]] || { printf "Nenhuma instalação do DigiFriends encontrada.\n" >&2; exit 3; }
    # O diretório XDG permanece no lugar na instalação e na desinstalação.
    exec {lock}<"$data"
    flock -x "$lock"

    # Adapter for an earlier KDE install: never delete its files or relabel
    # the shared old menu ID, which was also used by a separate COSMIC build.
    if [[ "$mode" == --instalar ]]; then
        local legacy_name=io.prismstation.digibobos
        local legacy_bin="$bin/digibobos"
        local legacy_assets="$data/digibobos"
        if [[ -e "$legacy_assets/.instalado-pelo-digibobos" || -L "$legacy_assets/.instalado-pelo-digibobos" ]] ||
           is_kde_shortcut "$data/applications/$legacy_name.kde.desktop" "$legacy_bin" ||
           is_kde_shortcut "$data/applications/$legacy_name.desktop" "$legacy_bin" ||
           is_kde_shortcut "$config/autostart/$legacy_name.kde.desktop" "$legacy_bin" ||
           is_kde_shortcut "$config/autostart/$legacy_name.desktop" "$legacy_bin"; then
            printf 'Foi encontrada uma edição KDE anterior. Feche-a e use o instalador antigo com --desinstalar antes de instalar o DigiFriends. Nenhum arquivo anterior foi alterado.\n' >&2
            exit 3
        fi
    fi
    for path in "$bin/digifriends-kde" "$widget" "$app" "$assets" "$auto" "$marker"; do
        if [[ -L "$path" ]]; then
            printf 'Link simbólico em um destino do DigiFriends: %s\n' "$path" >&2
            exit 3
        fi
    done
    for path in "$app" "$auto"; do
        if [[ -e "$path" ]] && ! is_kde_shortcut "$path"; then
            printf 'Atalho em uso por outra instalação: %s\n' "$path" >&2
            exit 3
        fi
    done
}
if [[ "$mode" == --desinstalar ]]; then
    lock_install_destinations
    [[ -f "$marker" ]] || { printf "Nenhuma instalação do DigiFriends encontrada.\n" >&2; exit 3; }
    if [[ -x "$bin/digifriends-kde" ]]; then
        "$bin/digifriends-kde" --remove-widget || { printf 'Feche DigiFriends na bandeja e repita dentro da sessão do Plasma.\n' >&2; exit 3; }
    fi
    rm -f -- "$bin/digifriends-kde" "$app" "$auto"
    rm -rf -- "$widget" "$assets"
    printf 'DigiFriends removido.\n'
    exit 0
fi
# Valide a árvore do pacote antes de criar XDG_DATA_HOME ou reservar destinos.
# O checkout puro não inclui os recursos gerados por digi-kde.
ui="$PWD/widget/contents/ui"
required=(
    bandeja/main.cpp bandeja/icone.png widget/metadata.json
    widget/contents/config/main.xml
    "$ui/main.qml" "$ui/Veemon.qml" "$ui/Dueto.js"
    "$ui/DigiEngine/qmldir" "$ui/DigiEngine/libdigi_plasma.so"
)
for pose in small-{0..14} portrait-{0..4}; do required+=("$ui/lopmon/$pose.png"); done
for pet in veemon growlmon; do
    for pose in front-{0..5} back-{0..5} crouch damage hop sit portrait-{0..2} portrait-hop; do
        required+=("$ui/$pet/$pose.png")
    done
done
for path in "${required[@]}"; do
    if [[ ! -f "$path" || ! -r "$path" || ! -s "$path" ]]; then
        printf 'Pacote KDE incompleto: %s. Use o pacote montado pelo alvo digi-kde.\n' "${path#"$PWD/"}" >&2
        exit 1
    fi
done

for tool in c++ pkg-config plasmashell; do
    command -v "$tool" >/dev/null || { printf 'Dependência ausente: %s (veja LEIA-ME.md)\n' "$tool" >&2; exit 1; }
done
pkg-config --exists Qt6Widgets Qt6DBus Qt6Qml || {
    printf 'Faltam os arquivos de desenvolvimento do Qt 6 Base/Declarative (veja LEIA-ME.md).\n' >&2
    exit 1
}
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
# Carregue o mesmo import QML do widget num processo temporário sem interface
# gráfica. Assim Qt/libc/C++ incompatíveis e um diálogo JS inválido aparecem
# antes de copiar o pacote. Não use ldd para executar a inspeção.
cat > "$tmp/check-module.cpp" <<'CPP'
#include <QCoreApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QUrl>
#include <cstdio>
#include <memory>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (app.arguments().size() != 2) return 2;
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"qml(
import "DigiEngine" as Native
import "Dueto.js" as Lines
Native.Behavior { property real probeResult: step(0, 1, 1) }
)qml", QUrl::fromLocalFile(app.arguments().at(1) + "/.digi-check.qml"));
    if (component.isReady()) {
        const std::unique_ptr<QObject> probe(component.create());
        if (probe && probe->property("probeResult").toDouble() == 1.0) return 0;
    }
    for (const auto &error : component.errors())
        std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
    return 1;
}
CPP
# shellcheck disable=SC2046
c++ -std=c++17 -fPIC -Wall -Wextra -Werror "$tmp/check-module.cpp" -o "$tmp/check-module" $(pkg-config --cflags --libs Qt6Qml)
if ! "$tmp/check-module" "$ui"; then
    printf 'O módulo QML do pacote KDE não carregou com as bibliotecas locais. Recompile o alvo digi-kde nesta distribuição.\n' >&2
    exit 1
fi
# pkg-config retorna uma lista de argumentos, não um único argumento.
# shellcheck disable=SC2046
c++ -std=c++17 -O2 -fPIC -Wall -Wextra -Werror bandeja/main.cpp -o "$tmp/digifriends-kde" $(pkg-config --cflags --libs Qt6Widgets Qt6DBus)
if [[ "$mode" == --check ]]; then
    printf 'Compilação da bandeja e carregamento do módulo QML OK.\n'
    "$tmp/digifriends-kde" --check-plasma
    exit
fi
lock_install_destinations
for path in "$bin/digifriends-kde" "$assets/icone.png"; do
    case "$path" in
        *'$'*|*'`'*|*'%'*|*'\'*|*'"'*|*$'\n'*|*$'\r'*|*$'\t'*)
            printf 'Caminho incompatível com o atalho: %s\n' "$path" >&2; exit 2 ;;
    esac
done
if [[ ! -f "$marker" ]]; then
    for path in "$bin/digifriends-kde" "$widget" "$app" "$assets" "$auto"; do
        if [[ -e "$path" ]]; then
            printf 'Destino existente sem marcador do instalador: %s\n' "$path" >&2
            exit 3
        fi
    done
    # Reserve os destinos antes de copiar arquivos. O marcador também permite
    # repetir uma tentativa interrompida depois desta etapa.
    staged_assets=$(mktemp -d -- "$data/.digifriends-kde.XXXXXXXX")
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
    pending=$(mktemp -- "$(dirname -- "$destination")/.digifriends-kde.XXXXXXXX")
    install -m "$mode" -- "$source" "$pending"
    mv -fT -- "$pending" "$destination"
    pending=
}

mkdir -p -- "$widget" "$bin" "$data/applications"
cat > "$tmp/digifriends-kde.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=DigiFriends
Comment=Lopmon, Veemon e Growlmon na área de trabalho
Exec="$bin/digifriends-kde"
Icon=$assets/icone.png
Terminal=false
OnlyShowIn=KDE;
Categories=Utility;Amusement;
StartupNotify=false
DESKTOP
cp -a -- widget/. "$widget/"
publish_file 644 bandeja/icone.png "$assets/icone.png"
publish_file 755 "$tmp/digifriends-kde" "$bin/digifriends-kde"
publish_file 644 "$tmp/digifriends-kde.desktop" "$app"
if [[ "${2:-}" == --autostart ]]; then
    mkdir -p -- "$config/autostart"
    publish_file 644 "$tmp/digifriends-kde.desktop" "$auto"
fi
printf 'Instalado. Procure por DigiFriends no menu do KDE ou execute: "%s"\n' "$bin/digifriends-kde"
