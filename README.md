# DigiFriends

Português · [English](README.en.md) · [Español](README.es.md)

Lopmon, Veemon e Growlmon passeiam pela área de trabalho. Clique para conversar, arraste para reposicionar e use a bandeja para reunir uma dupla ou o trio. Cada mascote pode ter seu próprio balão e responder de forma independente.

O DigiFriends preserva os sprites fornecidos, as ações da bandeja e as falas da versão 1.4, e acrescenta 14 interações sobre o Mundo Digital, DigiOvos, dados da RAM e downloads sem energia. As piadas são ficção. O programa não mede o tráfego de downloads.

![Lopmon, Growlmon e Veemon na área de trabalho](docs/captura-desktop.png)

Clique em um mascote pra conversar e arraste pra mudar de lugar.

![Menu da bandeja do DigiFriends em português](docs/captura-bandeja.png)

Na bandeja, você pode pausar os mascotes, esconder a turma, convidar uma dupla ou o trio e escolher quem fica visível.

**Idioma:** use **Idioma → Português / English / Español**. No modo de janela, esse menu fica em **Controles dos mascotes**. A escolha fica salva, e as falas em inglês e espanhol têm piadas próprias.

## Estrutura do projeto

A interface do [Windows](windows/) fica separada das versões [COSMIC](linux/cosmic/) e [KDE Plasma](linux/kde/) do Linux. Em [src/](src/) e [content/](content/) ficam o núcleo compartilhado e o catálogo de falas. Os comandos do CMake partem da raiz.

## Pacotes prontos

Nesta etapa, os pacotes de teste são locais. A publicação em **Releases** depende da confirmação da redistribuição das artes. O repositório não inclui executáveis nem sprites.

| Sistema | Arquivo | Como abrir |
| --- | --- | --- |
| Windows x64 | `DigiFriends.exe` | Abra o executável único. Não precisa extrair outros arquivos. |
| **Linux x86-64** | `digi-friends` | Abra o executável. Ele escolhe a interface ao detectar a sessão; não precisa executar instalador ou escolher um pacote por ambiente. |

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

Abra **`digi-friends`** no gerenciador de arquivos. Se uma cópia baixada perder a permissão de execução, marque **Permitir execução** nas propriedades ou use `chmod +x digi-friends` uma vez. O executável contém o motor e as artes, mas usa **Python 3, GTK 3, PyGObject/GTK introspection e Pycairo** da distribuição. A compilação local para x86-64 requer **glibc 2.35 ou posterior**; em um sistema mais antigo, recompile com uma cadeia de ferramentas compatível.

- **COSMIC e KDE Wayland:** tenta mostrar os mascotes direto na área de trabalho se houver *layer-shell* e as bibliotecas GTK Layer Shell e AppIndicator. Se não houver suporte, abre a janela GTK.
- **GNOME, XFCE, LXQt, Hyprland, MATE, Cinnamon e outros ambientes:** abre a janela GTK em Wayland ou X11. Os mesmos sprites, cliques, arrastos e falas ficam à disposição. Não precisa instalar extensão de GNOME nem ativar ícone de bandeja. O modo de janela não posiciona mascotes por cima da área de trabalho. Em telas pequenas ou com escala alta, a janela se ajusta à área útil e usa controles compactos. Se faltar uma dependência, o app tenta mostrar um aviso gráfico e também informa o erro no terminal.

Para compilar, instale Rust e Cargo 1.85+, CMake 3.20+, um compilador C e Python 3. Use uma árvore local de arte compatível:

    cmake -S . -B build -DDIGI_ASSET_ROOT="/caminho/para/arte-local"
    cmake --build build --target digi-linux
    ./build/bundles/Linux/digi-friends

Para identificar o modo escolhido, use `digi-friends --diagnose`; para testar o modo de janela, use `digi-friends --backend=gtk`. Quem quiser criar uma interface pode começar no [guia da arquitetura Linux](linux/ARQUITETURA.md). O [applet Plasma anterior](linux/kde/LEIA-ME.md) segue disponível para manutenção; ele não é necessário para o executável único.

## Motor, testes e arte

O Rust executa a simulação e posiciona os balões no Wayland. No Windows, controla encontros, movimento e desenho dos sprites. No Plasma, seleciona falas e calcula a geometria dos encontros. Win32, GTK e Qt/QML mantêm os controles nativos. Use **cargo test --locked** para testar o núcleo sem a arte ou uma sessão gráfica. Se já configurou com CMake, use **ctest --test-dir build --output-on-failure**.

O código próprio é disponibilizado sob [MIT](LICENSE). A licença do código não cobre sprites, personagens ou ícones de terceiros. [Créditos e estrutura da arte local](THIRD_PARTY_ASSETS.md)
