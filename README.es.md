# DigiFriends

[Português](README.md) · [English](README.en.md) · Español

Lopmon, Veemon y Growlmon pasean por tu escritorio. Haz clic para conversar, arrastra para mover una mascota o abre la bandeja para invitar a una pareja o al trío. Cada mascota puede mostrar su propio bocadillo y responder de forma independiente.

DigiFriends continúa Digibobos. Conserva los sprites suministrados, las acciones de la bandeja y los diálogos de la versión 1.4, y añade 14 interacciones sobre el Mundo Digital, los digihuevos, los datos de la RAM y las descargas con poca energía. Los chistes son ficticios. La aplicación no mide el tráfico de descargas.

![Diagrama con bocadillos independientes, arrastre y bandeja](docs/desktop.svg)

**1** Haz clic en una mascota y elige una respuesta si aparece. **2** Arrastra para moverla. **3** Abre el menú de la bandeja.

![Diagrama del menú de la bandeja](docs/tray.svg)

**1** Invita a cualquier pareja o al trío. **2** Pausa o reanuda. **3** Oculta o muestra al grupo o a una mascota. **4** Cierra la aplicación. Los diagramas son esquemas y el aspecto depende del sistema.

## Estructura del proyecto

La interfaz de [Windows](windows/) está separada de las ediciones Linux para [COSMIC](linux/cosmic/) y [KDE Plasma](linux/kde/). El núcleo compartido y el catálogo de diálogos están en [src/](src/) y [content/](content/). Ejecuta CMake desde la raíz del proyecto.

## Paquetes listos para usar

Por ahora, los paquetes de prueba son locales. Publicarlos en **Releases** requiere confirmar el permiso para redistribuir el material gráfico. El repositorio no incluye ejecutables ni sprites.

| Sistema | Archivo | Cómo abrirlo |
| --- | --- | --- |
| Windows x64 | `DigiFriends.exe` | Abre el ejecutable único. No necesitas extraer otros archivos. |
| Linux COSMIC | `DigiFriends-COSMIC-1.5.0.tar.gz` | Extráelo, entra en la carpeta y ejecuta `bash instalar-menu.sh --instalar`. Abre **Digibobos** desde el menú de aplicaciones. |
| Linux KDE Plasma 6 | `DigiFriends-KDE-1.5.0.tar.gz` | Extráelo, entra en la carpeta y ejecuta `bash instalar.sh --check` y luego `bash instalar.sh --instalar`. Abre **Digibobos** desde el menú. |

Los paquetes de Linux requieren las dependencias de las secciones siguientes. La compilación para Windows se probó en Wine; falta probarla en Windows nativo.

## Windows 10 y 11 x64

Abre **DigiFriends.exe** y pulsa **Win+D** para ver el escritorio. El ejecutable incorpora los recursos gráficos al compilarlo. Cierra cualquier versión anterior desde la bandeja. El icono puede estar bajo la flecha de iconos ocultos.

Para compilar, instala Rust y Cargo 1.85+, Zig 0.15.2, CMake 3.20+, Ninja y Python 3 con Pycairo. Abre PowerShell en la carpeta del código. También puedes compilar para Windows desde Linux.

    rustup target add x86_64-pc-windows-gnu
    cmake -S . -B build -G Ninja -DDIGI_ASSET_ROOT="C:/ruta/al/arte-local"
    cmake --build build --target digi-windows
    .\build\bundles\Windows\DigiFriends.exe

Ejecuta **DigiFriends.exe --self-test** en una sesión gráfica para la prueba integrada.

## Linux

Instala Rust y Cargo 1.85+, CMake 3.20+ y Python 3. Elige la edición correspondiente a tu escritorio.

### COSMIC

Necesitas Wayland con layer-shell. En CachyOS, usa **python-gobject**, **python-cairo**, **gtk3**, **gtk-layer-shell** y **libappindicator**. En Pop!_OS, usa **python3-gi**, **python3-gi-cairo**, **gir1.2-gtk-3.0**, **gir1.2-gtklayershell-0.1** y **gir1.2-appindicator3-0.1**.

    cmake -S . -B build -DDIGI_ASSET_ROOT="/ruta/al/arte-local"
    cmake --build build --target digi-cosmic
    cd build/bundles/Digibobos-COSMIC
    bash instalar-menu.sh --instalar

Abre **Digibobos** desde el menú. Vuelve a registrar el acceso si mueves la carpeta. Para abrirlo directamente, usa **GDK_BACKEND=wayland /usr/bin/python3 digibobos.py**. Elimina el acceso con **bash instalar-menu.sh --desinstalar**.

### KDE Plasma 6

Necesitas Plasma 6, un compilador de C++, pkg-config y los archivos de desarrollo de Qt 6 Base y Declarative. En Fedora, usa **gcc-c++**, **pkgconf-pkg-config**, **qt6-qtbase-devel** y **qt6-qtdeclarative-devel**. En CachyOS y Arch, usa **gcc**, **pkgconf**, **qt6-base** y **qt6-declarative**.

    cmake -S . -B build -DDIGI_WITH_KDE=ON -DDIGI_ASSET_ROOT="/ruta/al/arte-local"
    cmake --build build --target digi-kde
    cd build/bundles/Digibobos-Linux
    bash instalar.sh --check
    bash instalar.sh --instalar

Abre **Digibobos** desde el menú. Para abrirlo al iniciar sesión, usa **bash instalar.sh --instalar --autostart**. Para desinstalar, cierra la aplicación desde la bandeja y ejecuta **bash instalar.sh --desinstalar** en Plasma.

## Motor, pruebas y arte

Rust controla la simulación y la colocación de los bocadillos en Wayland. En Windows controla los encuentros, el movimiento y el dibujo de sprites. En Plasma selecciona diálogos y calcula la geometría de los encuentros. Win32, GTK y Qt/QML conservan los controles nativos. Ejecuta **cargo test --locked** sin arte ni sesión gráfica. Tras configurar CMake, usa **ctest --test-dir build --output-on-failure**.

El código propio se ofrece bajo [MIT](LICENSE). La licencia no cubre sprites, personajes ni iconos de terceros. [Créditos y estructura de los recursos](THIRD_PARTY_ASSETS.md)
