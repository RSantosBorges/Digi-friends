# DigiFriends

[Português](README.md) · English · [Español](README.es.md)

Lopmon, Veemon and Growlmon roam your desktop. Click to talk, drag to move a friend, or open the tray menu to invite a pair or the trio. Each friend can show a separate speech bubble and respond independently.

DigiFriends continues Digibobos. It preserves the supplied sprites, tray actions and 1.4 dialogue, and adds 14 interactions about the Digital World, Digi-Eggs, RAM data and low-energy downloads. The jokes are fictional. The app does not measure download traffic.

![Diagram showing independent bubbles, dragging and the tray](docs/desktop.svg)

**1** Click a friend and choose a reply if offered. **2** Drag to move a friend. **3** Open the tray menu.

![Diagram of the tray menu](docs/tray.svg)

**1** Invite any pair or the trio. **2** Pause or resume. **3** Hide or show the group or a friend. **4** Quit. The diagrams illustrate the controls. Their appearance depends on your system.

## Project layout

The [Windows](windows/) interface lives separately from the Linux editions for [COSMIC](linux/cosmic/) and [KDE Plasma](linux/kde/). The shared core and dialogue catalog live in [src/](src/) and [content/](content/). Run the CMake commands from the project root.

## Ready-to-run packages

Test packages are currently local. Publishing them in **Releases** requires clearance to redistribute the artwork. The repository does not contain executables or sprites.

| System | File | How to launch |
| --- | --- | --- |
| Windows x64 | `DigiFriends.exe` | Open the standalone executable. No extra files to extract. |
| Linux COSMIC | `DigiFriends-COSMIC-1.5.0.tar.gz` | Extract it, enter the package folder and run `bash instalar-menu.sh --instalar`. Open **Digibobos** from the app menu. |
| Linux KDE Plasma 6 | `DigiFriends-KDE-1.5.0.tar.gz` | Extract it, enter the package folder and run `bash instalar.sh --check`, then `bash instalar.sh --instalar`. Open **Digibobos** from the app menu. |

Linux packages require the dependencies listed below. The Windows build was tested in Wine; native Windows testing is still pending.

## Windows 10 and 11 x64

Open **DigiFriends.exe** and press **Win+D** to see the desktop. This is a standalone executable with artwork embedded at build time. Quit a previous version from the tray if it is running. The tray icon may be under the hidden-icons arrow.

Building requires Rust and Cargo 1.85+, Zig 0.15.2, CMake 3.20+, Ninja and Python 3 with Pycairo. Open PowerShell in the source directory. You can build the same Windows target from Linux.

    rustup target add x86_64-pc-windows-gnu
    cmake -S . -B build -G Ninja -DDIGI_ASSET_ROOT="C:/path/to/local-art"
    cmake --build build --target digi-windows
    .\build\bundles\Windows\DigiFriends.exe

Run **DigiFriends.exe --self-test** in a graphical session for the built-in test.

## Linux

Install Rust and Cargo 1.85+, CMake 3.20+ and Python 3. Choose the edition for your desktop.

### COSMIC

Use a Wayland session with layer-shell. On CachyOS, use **python-gobject**, **python-cairo**, **gtk3**, **gtk-layer-shell** and **libappindicator**. On Pop!_OS, use **python3-gi**, **python3-gi-cairo**, **gir1.2-gtk-3.0**, **gir1.2-gtklayershell-0.1** and **gir1.2-appindicator3-0.1**.

    cmake -S . -B build -DDIGI_ASSET_ROOT="/path/to/local-art"
    cmake --build build --target digi-cosmic
    cd build/bundles/Digibobos-COSMIC
    bash instalar-menu.sh --instalar

Open **Digibobos** from the menu. Register the shortcut again if you move the folder. Run it directly with **GDK_BACKEND=wayland /usr/bin/python3 digibobos.py**. Remove the shortcut with **bash instalar-menu.sh --desinstalar**.

### KDE Plasma 6

Use Plasma 6, a C++ compiler, pkg-config and Qt 6 Base and Declarative development files. Fedora packages include **gcc-c++**, **pkgconf-pkg-config**, **qt6-qtbase-devel** and **qt6-qtdeclarative-devel**. On CachyOS and Arch, use **gcc**, **pkgconf**, **qt6-base** and **qt6-declarative**.

    cmake -S . -B build -DDIGI_WITH_KDE=ON -DDIGI_ASSET_ROOT="/path/to/local-art"
    cmake --build build --target digi-kde
    cd build/bundles/Digibobos-Linux
    bash instalar.sh --check
    bash instalar.sh --instalar

Open **Digibobos** from the menu. For autostart, use **bash instalar.sh --instalar --autostart**. To uninstall, quit from the tray and run **bash instalar.sh --desinstalar** in Plasma.

## Engine, tests and artwork

Rust handles simulation and bubble placement on Wayland. On Windows, it handles encounters, movement and sprite drawing. In Plasma, it selects lines and calculates encounter geometry. Win32, GTK and Qt/QML keep the native controls. Run **cargo test --locked** without artwork or a graphical session. After configuring with CMake, use **ctest --test-dir build --output-on-failure**.

The project’s own code is available under [MIT](LICENSE). The code license does not cover third-party sprites, characters or icons. [Artwork credits and file layout](THIRD_PARTY_ASSETS.md)
