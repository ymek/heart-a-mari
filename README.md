# heart-a-mari

`heart-a-mari` is a GPU-based cross-platform screensaver that fills the screen with animated hearts.

## Features

- Shared C++20 heart simulation and OpenGL renderer
- GPU-rendered heart sprites via shaders
- Color modes:
  - `rainbow` using the requested 12-color palette
  - `black_white`
  - `solid`
- Motion modes:
  - `rain`
  - `fade`
- Platform hosts:
  - macOS `.saver`
  - Windows `.scr`
  - Linux X11/GLX executable

## Build

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Packaging / install helpers

Repo-provided helpers:

```bash
# stage a macOS release folder from an existing build
python3 scripts/package_release.py macos --build-dir build --output-dir dist

# install the built macOS saver for the current user
scripts/install-macos-saver.sh build

# install the Linux binary and desktop/xscreensaver helpers under ~/.local
scripts/install-linux.sh build
```

Windows packaging helper:

```powershell
pwsh -File scripts/package-windows.ps1 -BuildDir build -OutputDir dist
```

You can also use CMake's install flow:

```bash
cmake --install build --prefix ./stage
```

## Configuration

Config persistence is platform-native:

- macOS: serialized through `ScreenSaverDefaults`
- Windows: serialized under `HKCU\Software\heart-a-mari`
- Linux: `~/.config/heart-a-mari/config.ini`

Supported values:

```ini
color_mode=rainbow   # rainbow | black_white | solid
motion_mode=fade     # rain | fade
solid_color=#FF7BAC
background_color=#0A050D
rotate_hearts=true
max_hearts=180
```

### macOS

The macOS saver exposes a native configure sheet with:

- color mode popup
- direction popup
- `NSColorWell` solid-color picker
- `Rotate hearts` checkbox
- `NSColorWell` background-color picker
- `Max hearts` numeric field (placeholder is the default value)

Install `build/dist/heart-a-mari.saver` into `~/Library/Screen Savers/` or `/Library/Screen Savers/`.

### Windows

The Windows saver exposes a configure dialog with:

- color mode popup
- direction popup
- Win32 color chooser
- `Rotate hearts` checkbox
- background color chooser
- `Max hearts` numeric field (placeholder is the default value)

Install the built `.scr` into `%WINDIR%\System32` (or `%WINDIR%\SysWOW64` for 32-bit compatibility).
Or run `scripts/package-windows.ps1` on Windows to create a distributable zip in `dist/`.

### Linux

Use the Linux host directly:

```bash
./heart-a-mari --fullscreen
./heart-a-mari --windowed
./heart-a-mari --window-id 0x123456
```

Optional overrides:

```bash
./heart-a-mari --color-mode solid --motion-mode fade --solid-color '#52A5CE'
```

To install locally on Linux:

```bash
scripts/install-linux.sh build ~/.local
```

#### Desktop notes

- XFCE is the most natural fit for the X11/embedded mode.
- KDE Plasma and GNOME can run the fullscreen host, though modern lock-screen workflows are less friendly to classic third-party animated saver plug-ins.
