# DigiFriends

Português · [English](README.en.md) · [Español](README.es.md)

Lopmon, Veemon e Growlmon passeiam pela área de trabalho. Clique para conversar, arraste para reposicionar e use a bandeja para reunir uma dupla ou o trio. Cada mascote pode ter seu próprio balão e responder de forma independente.

O DigiFriends continua o Digibobos. A atualização preserva os sprites fornecidos, as ações da bandeja e as falas da versão 1.4, e acrescenta 14 interações sobre o Mundo Digital, DigiOvos, dados da RAM e downloads sem energia. As piadas são ficção. O programa não mede o tráfego de downloads.

![Diagrama com balões independentes, arraste e bandeja](docs/desktop.svg)

**1** Clique no mascote e escolha uma resposta se aparecer no balão. **2** Arraste para reposicionar. **3** Abra a bandeja.

![Diagrama do menu da bandeja](docs/tray.svg)

**1** Convide qualquer dupla ou o trio. **2** Pause ou retome. **3** Guarde ou mostre a turma ou um mascote. **4** Saia. Os desenhos são esquemas e os controles seguem a aparência do sistema.

## Estrutura do projeto

A interface do [Windows](windows/) fica separada das versões [COSMIC](linux/cosmic/) e [KDE Plasma](linux/kde/) do Linux. Em [src/](src/) e [content/](content/) ficam o núcleo compartilhado e o catálogo de falas. Os comandos do CMake partem da raiz.

## Pacotes prontos

Nesta etapa, os pacotes de teste são locais. A publicação em **Releases** depende da confirmação da redistribuição das artes. O repositório não inclui executáveis nem sprites.

| Sistema | Arquivo | Como abrir |
| --- | --- | --- |
| Windows x64 | `DigiFriends.exe` | Abra o executável único. Não precisa extrair outros arquivos. |
| Linux COSMIC | `DigiFriends-COSMIC-1.5.0.tar.gz` | Extraia, entre na pasta do pacote e execute `bash instalar-menu.sh --instalar`. Abra **Digibobos** no menu. |
| Linux KDE Plasma 6 | `DigiFriends-KDE-1.5.0.tar.gz` | Extraia, entre na pasta do pacote e execute `bash instalar.sh --check`, depois `bash instalar.sh --instalar`. Abra **Digibobos** no menu. |

Os pacotes Linux precisam das dependências descritas nas seções abaixo. O Windows foi testado no Wine; o teste nativo ainda está pendente.

## Windows 10 e 11 x64

Abra **DigiFriends.exe** e use **Win+D** para ver a área de trabalho. O executável é único e incorpora a arte durante o build. Feche a edição anterior pela bandeja, se estiver aberta. O ícone pode aparecer sob a seta de ícones ocultos.

Para compilar, instale Rust e Cargo 1.85+, Zig 0.15.2, CMake 3.20+, Ninja e Python 3 com Pycairo. No PowerShell, na pasta do código, execute os comandos abaixo. O mesmo alvo compila para Windows a partir do Linux.

    rustup target add x86_64-pc-windows-gnu
    cmake -S . -B build -G Ninja -DDIGI_ASSET_ROOT="C:/caminho/para/arte-local"
    cmake --build build --target digi-windows
    .\build\bundles\Windows\DigiFriends.exe

Execute **DigiFriends.exe --self-test** numa sessão gráfica para rodar o autoteste.

## Linux

Instale Rust e Cargo 1.85+, CMake 3.20+ e Python 3. Escolha a edição da sua área de trabalho.

### COSMIC

Use Wayland com layer-shell. No CachyOS, as dependências são **python-gobject**, **python-cairo**, **gtk3**, **gtk-layer-shell** e **libappindicator**. No Pop!_OS, use **python3-gi**, **python3-gi-cairo**, **gir1.2-gtk-3.0**, **gir1.2-gtklayershell-0.1** e **gir1.2-appindicator3-0.1**.

    cmake -S . -B build -DDIGI_ASSET_ROOT="/caminho/para/arte-local"
    cmake --build build --target digi-cosmic
    cd build/bundles/Digibobos-COSMIC
    bash instalar-menu.sh --instalar

Abra **Digibobos** no menu. Se mover a pasta, registre o atalho novamente. Para abrir pelo terminal, use **GDK_BACKEND=wayland /usr/bin/python3 digibobos.py**. Remova a entrada de menu com **bash instalar-menu.sh --desinstalar**.

### KDE Plasma 6

Use Plasma 6, um compilador C++, pkg-config e os arquivos de desenvolvimento de Qt 6 Base e Declarative. No Fedora, instale **gcc-c++**, **pkgconf-pkg-config**, **qt6-qtbase-devel** e **qt6-qtdeclarative-devel**. No CachyOS e Arch, use **gcc**, **pkgconf**, **qt6-base** e **qt6-declarative**.

    cmake -S . -B build -DDIGI_WITH_KDE=ON -DDIGI_ASSET_ROOT="/caminho/para/arte-local"
    cmake --build build --target digi-kde
    cd build/bundles/Digibobos-Linux
    bash instalar.sh --check
    bash instalar.sh --instalar

Abra **Digibobos** no menu. Para iniciar com a sessão, use **bash instalar.sh --instalar --autostart**. Para desinstalar, feche pela bandeja e execute **bash instalar.sh --desinstalar** no Plasma.

## Motor, testes e arte

O Rust executa a simulação e posiciona os balões no Wayland. No Windows, controla encontros, movimento e desenho dos sprites. No Plasma, seleciona falas e calcula a geometria dos encontros. Win32, GTK e Qt/QML mantêm os controles nativos. Use **cargo test --locked** para testar o núcleo sem a arte ou uma sessão gráfica. Se já configurou com CMake, use **ctest --test-dir build --output-on-failure**.

O código próprio é disponibilizado sob [MIT](LICENSE). A licença do código não cobre sprites, personagens ou ícones de terceiros. [Créditos e estrutura da arte local](THIRD_PARTY_ASSETS.md)
