# DigiFriends

[Português](README.md) · English · [Español](README.es.md)

Lopmon, Veemon and Growlmon roam your desktop. Click to talk, drag to move a friend, or open the tray menu to invite a pair or the trio. Each friend can show a separate speech bubble and respond independently.

DigiFriends preserves the supplied sprites, tray actions and 1.4 dialogue, and adds 14 interactions about the Digital World, Digi-Eggs, RAM data and low-energy downloads. The jokes are fictional. The app does not measure download traffic.

![Lopmon, Growlmon and Veemon on the desktop](docs/captura-desktop.png)

Click a friend to talk or drag them to a new spot.

![The DigiFriends tray menu shown in Portuguese](docs/captura-bandeja.png)

Use the tray to pause your friends, hide the group, invite a pair or the trio, and choose who stays visible.

**Language:** choose **Language → Português / English / Español**. In window mode, find this under **Pet controls**. The choice is saved, and the English and Spanish dialogue have their own jokes.

## Project layout

The [Windows](windows/) interface lives separately from the Linux editions for [COSMIC](linux/cosmic/) and [KDE Plasma](linux/kde/). The shared core and dialogue catalog live in [src/](src/) and [content/](content/). Run the CMake commands from the project root.

## Ready-to-run packages

Test packages are currently local. Publishing them in **Releases** requires clearance to redistribute the artwork. The repository does not contain executables or sprites.

| System | File | How to launch |
| --- | --- | --- |
| Windows x64 | `DigiFriends.exe` | Open the standalone executable. No extra files to extract. |
| **Linux x86-64** | `digi-friends` | Open the executable. It selects the interface for your session; no installer or desktop-specific package selection is needed. |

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

Open **`digi-friends`** in your file manager. If a downloaded copy lost its execute permission, allow it in file properties or run `chmod +x digi-friends` once. The executable includes the engine and artwork, but uses your distribution’s **Python 3, GTK 3, PyGObject/GTK introspection, and Pycairo**. The local x86-64 build requires **glibc 2.35 or later**; on older systems, rebuild using a compatible toolchain.

- **COSMIC and KDE Wayland:** tries to place the pets directly on the desktop when *layer-shell* and the GTK Layer Shell and AppIndicator libraries are available. If not, it opens the GTK window.
- **GNOME, XFCE, LXQt, Hyprland, MATE, Cinnamon, and other desktops:** opens the GTK window on Wayland or X11. Pet sprites, clicking, dragging, and dialogue still work. No GNOME extension or tray icon is necessary. Window mode does not put the pets on top of your desktop. On small or high-DPI displays, the window fits the available area and uses compact controls. If a dependency is missing, the app tries to display a dialog and also reports the error in the terminal.

To build, install Rust and Cargo 1.85+, CMake 3.20+, a C compiler, and Python 3. Use a compatible local artwork tree:

    cmake -S . -B build -DDIGI_ASSET_ROOT="/path/to/local-art"
    cmake --build build --target digi-linux
    ./build/bundles/Linux/digi-friends

Use `digi-friends --diagnose` to see the selected mode or `digi-friends --backend=gtk` to try window mode. For custom frontends, see the [Linux architecture guide](linux/ARQUITETURA.md). The [legacy Plasma widget](linux/kde/LEIA-ME.md) remains available for maintenance but is not required by the single executable.

## Engine, tests and artwork

Rust handles simulation and bubble placement on Wayland. On Windows, it handles encounters, movement and sprite drawing. In Plasma, it selects lines and calculates encounter geometry. Win32, GTK and Qt/QML keep the native controls. Run **cargo test --locked** without artwork or a graphical session. After configuring with CMake, use **ctest --test-dir build --output-on-failure**.

The project’s own code is available under [MIT](LICENSE). The code license does not cover third-party sprites, characters or icons. [Artwork credits and file layout](THIRD_PARTY_ASSETS.md)
