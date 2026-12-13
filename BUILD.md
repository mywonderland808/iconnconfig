# Building iConnConfig

iConnConfig is a Qt 6 / C++17 application. It uses the Classic SysEx
protocol to configure iConnectivity MIDI interfaces such as the mio10.

## Requirements

- CMake 3.21 or newer
- Qt 6 development packages (Core, Gui, Widgets)
- ALSA development headers
- libusb-1.0 development headers
- A C++17 compiler (GCC or Clang)

The patched `PKControls` widget library is vendored in
`third_party/PKControls`, so no network access or extra checkout is needed.

On Fedora:

```bash
sudo dnf install cmake qt6-qtbase-devel alsa-lib-devel \
                 libusb1-devel gcc-c++
```

On Debian/Ubuntu:

```bash
sudo apt install cmake qt6-base-dev libasound2-dev \
                 libusb-1.0-0-dev g++
```

## Recommended build

From the repository root:

```bash
cmake --preset default
cmake --build --preset default
./build/iconnconfig
```

The `default` preset configures a Release build in `build/` with an install
prefix of `/usr/local`. You can override any cache variable at configure
time:

```bash
cmake --preset default -DCMAKE_INSTALL_PREFIX=/usr
```

The project supports ordinary out-of-source builds without presets as well:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Install / uninstall

```bash
sudo cmake --install build
sudo cmake --build build --target uninstall
```

The install includes the binary, a `.desktop` entry, a 128×128 icon and the
license. The uninstall target uses `build/install_manifest.txt`, so it
removes exactly what was installed. User settings under
`~/.config/iConnConfig` are kept.

Packagers can stage into a directory without root privileges:

```bash
DESTDIR=/tmp/iconnconfig-stage cmake --install build
DESTDIR=/tmp/iconnconfig-stage cmake --build build --target uninstall
```

## Debug screenshot harness

A developer-only `--screenshots <dir>` option renders all pages and dialogs
to PNG files. It is not compiled into normal builds. A separate preset keeps
it out of the regular build tree:

```bash
cmake --preset screenshots
cmake --build --preset screenshots
./build-screenshots/iconnconfig --screenshots /tmp/iconnconfig-shots
```

## Code style and analysis

Source formatting uses `clang-format`, configured by `.clang-format`. The
`format` target relies on `git-clang-format`, which formats only the lines
changed since `HEAD` (the working tree). This keeps formatting diffs scoped
to new or edited code instead of rewriting the whole project:

```bash
cmake --build build --target format        # apply to changed lines
cmake --build build --target format-check  # fail if changed lines need formatting
```

To include formatting of the most recent commit as well, configure with
`-DICONNCONFIG_FORMAT_BASE=HEAD~1`. Both targets are skipped with a message
if clang-format is not installed.

Static analysis with `clang-tidy` is opt-in and configured by `.clang-tidy`:

```bash
cmake -S . -B build -DICONNCONFIG_ENABLE_CLANG_TIDY=ON
cmake --build build
```

This also writes `build/compile_commands.json` for editor tooling.

## Packaging

CPack produces distro-neutral archives that need no distro-specific
tooling on the build host:

```bash
cmake --preset default -DCMAKE_INSTALL_PREFIX=/usr
cmake --build --preset default
cmake --build build --target package   # build/*.tar.gz and build/*.tar.zst
```

CPack does not provide an Arch Linux (`.pkg.tar.*`) generator. Arch users
can install from the staged install tree with their own `PKGBUILD`, or use
`cmake --install` directly. AppImage and Flatpak are not provided: both
complicate access to the ALSA sequencer and USB host ports.
