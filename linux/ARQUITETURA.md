# Interfaces do DigiFriends no Linux

O arquivo de uso é só **`digi-friends`**, um executável ELF. Não é um script renomeado. O build incorpora os adaptadores Python, o motor Rust e os sprites fornecidos localmente. Python/GTK e as bibliotecas gráficas do ambiente continuam sendo dependências de execução.

## Como a interface é escolhida

1. [`launcher/main.c`](launcher/main.c) lê a sessão atual. A prioridade é `XDG_CURRENT_DESKTOP`, seguida por `XDG_SESSION_DESKTOP` e `DESKTOP_SESSION`. Identificadores como `ubuntu:GNOME` são separados em tokens completos. `XDG_SESSION_TYPE` prevalece; `WAYLAND_DISPLAY` ou `DISPLAY` ajudam quando o tipo não está definido.
2. **COSMIC/KDE Wayland** tentam primeiro o modo desktop, em [`cosmic/digifriends.py`](cosmic/digifriends.py). O adaptador confirma que tem o protocolo *layer-shell* e que consegue carregar GTK Layer Shell e AppIndicator. Se esse modo não estiver disponível, o C inicia o modo janela.
3. **GNOME, XFCE, LXQt, Hyprland, MATE, Cinnamon e desconhecidos** vão diretamente para [`generic/digi_generic.py`](generic/digi_generic.py). Ele usa uma janela normal GTK, em X11 ou Wayland, e oferece os controles também sem bandeja. A janela usa o mesmo catálogo e o mesmo motor dos mascotes.
4. [`kde/`](kde/) continua sendo a opção legada de applet Plasma. O executável unificado não instala applet nem altera a configuração do ambiente.

A janela GTK mede a área útil em pixels lógicos. Quando ela é estreita ou baixa, os controles ficam compactos, mas continuam acessíveis. A escala da área de desenho e a transformação inversa das coordenadas do mouse ficam no adaptador genérico, sem mudança nas medidas lógicas do motor. O inicializador Python transforma falhas de dependência em um código próprio; o C pode mostrar o aviso sem PyGObject enquanto o GTK nativo estiver disponível.

O lançador extrai sua tabela de arquivos para um diretório privado temporário, dentro do cache do usuário quando possível, e o remove ao sair normalmente. Ele chama Python diretamente, sem shell e sem precisar baixar componentes. As preferências PT/EN/ES são compartilhadas pelos dois adaptadores GTK e ficam separadas dos arquivos extraídos.

## Adaptar a outro ambiente

- **Só mudar a aparência da janela GTK:** edite `generic/digi_generic.py`. O adaptador fornece uma área de desenho, as dimensões e os eventos de clique/arrasto. O renderer, os sprites, o layout dos balões e o acesso ao motor ficam compartilhados no adaptador COSMIC.
- **Criar um frontend novo:** inclua o arquivo em [`tools/embed_linux.py`](../tools/embed_linux.py) e nas dependências do alvo `digi-linux` no [CMake](../CMakeLists.txt); depois registre a escolha no lançador em C. Não use `#ifdef` para escolher desktop, pois o mesmo binário pode rodar sob várias sessões. Use detecção do protocolo em execução para não forçar uma interface incompatível.
- **Mudar diálogos e comportamento:** edite [`content/`](../content/) e as rotinas Rust. Evite duplicar o catálogo ou a lógica de movimento na camada gráfica.

## Validar

    cmake --build build --target digi-linux
    ctest --test-dir build --output-on-failure
    bash linux/launcher/test-detection.sh build/bundles/Linux/digi-friends

Em sessão gráfica de teste, use `./build/bundles/Linux/digi-friends --smoke` para testar mascotes, encontros e idioma. `--diagnose` mostra a escolha inicial; `--backend=gtk` permite experimentar o modo janela. O diretório de trabalho não precisa ser a pasta do projeto. Se a edição antiga já estiver rodando, feche-a antes de iniciar a unificada para não ver duas turmas.
