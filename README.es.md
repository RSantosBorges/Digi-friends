# DigiFriends

[Português](README.md) · [English](README.en.md) · Español

Lopmon, Veemon y Growlmon pasean por tu escritorio. Haz clic para conversar, arrastra para mover una mascota o abre la bandeja para invitar a una pareja o al trío. Cada mascota puede mostrar su propio bocadillo y responder de forma independiente.

DigiFriends conserva los sprites suministrados, las acciones de la bandeja y los diálogos de la versión 1.4, y añade 14 interacciones sobre el Mundo Digital, los digihuevos, los datos de la RAM y las descargas con poca energía. Los chistes son ficticios. La aplicación no mide el tráfico de descargas.

![Lopmon, Growlmon y Veemon en el escritorio](docs/captura-desktop.png)

Haz clic en una mascota para conversar o arrástrala a otro lugar.

![Menú de la bandeja de DigiFriends en portugués](docs/captura-bandeja.png)

Desde la bandeja puedes pausar a las mascotas, ocultar el grupo, invitar a una pareja o al trío y elegir quién queda visible.

**Idioma:** elige **Idioma → Português / English / Español**. En el modo ventana, el menú está en **Controles de las mascotas**. La elección se guarda y los diálogos en inglés y español tienen sus propios chistes.

## Estructura del proyecto

La interfaz de [Windows](windows/) está separada de las ediciones Linux para [COSMIC](linux/cosmic/) y [KDE Plasma](linux/kde/). El núcleo compartido y el catálogo de diálogos están en [src/](src/) y [content/](content/). Ejecuta CMake desde la raíz del proyecto.

## Paquetes listos para usar

Los ejecutables se generan al compilar. Los recursos gráficos están en `src/assets/`; consulta los créditos y términos del material gráfico. Cada paquete guarda a Lopmon, Veemon y Growlmon en carpetas separadas con sus propios fotogramas y retratos.

| Sistema | Archivo | Cómo abrirlo |
| --- | --- | --- |
| Windows x64 | `DigiFriends.exe` | Abre el ejecutable único. No necesitas extraer otros archivos. |
| **Linux x86-64** | `digi-friends` | Abre el ejecutable. Detecta la sesión y elige la interfaz; no necesitas un instalador ni elegir un paquete por escritorio. |

Los paquetes de Linux requieren las dependencias de las secciones siguientes. La compilación para Windows se probó en Wine; falta probarla en Windows nativo.

## Windows 10 y 11 x64

Abre **DigiFriends.exe** y pulsa **Win+D** para ver el escritorio. El ejecutable incorpora los recursos gráficos al compilarlo. Cierra cualquier versión anterior desde la bandeja. El icono puede estar bajo la flecha de iconos ocultos.

Para compilar, instala Rust y Cargo 1.85+, Zig 0.15.2, CMake 3.20+, Ninja y Python 3 con Pycairo. Abre PowerShell en la carpeta del código. También puedes compilar para Windows desde Linux.

    rustup target add x86_64-pc-windows-gnu
    cmake -S . -B build -G Ninja
    cmake --build build --target digi-windows
    .\build\bundles\Windows\DigiFriends.exe

Ejecuta **DigiFriends.exe --self-test** en una sesión gráfica para la prueba integrada.

## Linux

Abre **`digi-friends`** desde el gestor de archivos. Si una copia descargada perdió el permiso de ejecución, actívalo en las propiedades del archivo o ejecuta `chmod +x digi-friends` una vez. El ejecutable incluye el motor y el arte, pero usa **Python 3, GTK 3, PyGObject/introspección GTK y Pycairo** de tu distribución. La compilación local para x86-64 requiere **glibc 2.35 o posterior**; en sistemas más antiguos, recompila con herramientas compatibles.

- **COSMIC y KDE Wayland:** intenta mostrar las mascotas directamente en el escritorio si están disponibles *layer-shell*, GTK Layer Shell y AppIndicator. Si no, abre la ventana GTK.
- **GNOME, XFCE, LXQt, Hyprland, MATE, Cinnamon y otros escritorios:** abre la ventana GTK en Wayland o X11. Puedes usar los mismos sprites, arrastrar las mascotas y conversar con ellas. No necesitas una extensión de GNOME ni un icono en la bandeja. Este modo no coloca las mascotas por encima del escritorio. En pantallas pequeñas o con escala alta, la ventana se ajusta al espacio disponible y usa controles compactos. Si falta una dependencia, la aplicación intenta mostrar un aviso y también informa del error en la terminal.

Para compilar, instala Rust y Cargo 1.85+, CMake 3.20+, un compilador C y Python 3. CMake usa `src/assets/` de forma predeterminada. Para usar otro directorio compatible, añade `-DDIGI_ASSET_ROOT=/ruta/al/arte`.

    cmake -S . -B build
    cmake --build build --target digi-linux
    ./build/bundles/Linux/digi-friends

Usa `digi-friends --diagnose` para ver el modo elegido o `digi-friends --backend=gtk` para probar el modo ventana. Para crear otra interfaz, consulta la [guía de arquitectura de Linux](linux/ARQUITETURA.md). El [applet anterior de Plasma](linux/kde/LEIA-ME.md) sigue disponible para mantenimiento, pero no lo necesita el ejecutable único.

## Motor, pruebas y arte

Rust controla la simulación y la colocación de los bocadillos en Wayland. En Windows controla los encuentros, el movimiento y el dibujo de sprites. En Plasma selecciona diálogos y calcula la geometría de los encuentros. Win32, GTK y Qt/QML conservan los controles nativos. Ejecuta **cargo test --locked** sin arte ni sesión gráfica. Tras configurar CMake, usa **ctest --test-dir build --output-on-failure**.

El código propio se ofrece bajo [MIT](LICENSE). La licencia no cubre sprites, personajes ni iconos de terceros.
