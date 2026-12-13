# Building iConnConfig

iConnConfig is a Qt 6 / C++17 application. It uses the Classic SysEx
protocol to configure iConnectivity MIDI interfaces such as the mio10.

## Requirements

- Qt 6 development packages (Core, Widgets; `qt6-tools` for `qmake6`)
- ALSA development headers
- libusb-1.0 development headers
- A C++17 compiler (GCC or Clang)
- Git (to fetch the sibling `PKControls` widget library)

On Fedora:

```bash
sudo dnf install qt6-qtbase-devel qt6-qttools-devel alsa-lib-devel \
                 libusb1-devel gcc-c++ git
```

On Debian/Ubuntu:

```bash
sudo apt install qt6-base-dev qt6-tools-dev libasound2-dev \
                 libusb-1.0-0-dev g++ git
```

## Recommended build

From the repository root:

```bash
./build.sh
```

This fetches the `PKControls` dependency into a sibling folder, applies
`patches/PKControls-qt6.patch` if needed, then builds out of source in
`build/`. The resulting binary is `build/iconnconfig`.

To install system-wide:

```bash
./scripts/install.sh /usr/local
```

or with explicit qmake targets:

```bash
./build.sh /usr/local
sudo make -C build install
```

This installs the binary, the `.desktop` file and the 128×128 icon under
the configured prefix (default `/usr/local`). To remove those installed
files later:

```bash
./scripts/uninstall.sh
# or: sudo make -C build uninstall
```

Uninstall uses the prefix configured in `build/Makefile` and keeps user
settings under `~/.config/iConnConfig`.

## Manual build

The project supports both in-source and out-of-source qmake builds:

```bash
./scripts/setup-pkcontrols.sh
mkdir -p build && cd build
qmake6 ../iConnConfig.pro PREFIX=/usr
make -j$(nproc)
```

## Debug screenshot harness

A developer-only `--screenshots <dir>` option renders all pages and dialogs
to PNG files. It is not compiled into normal builds:

```bash
cd build
rm -f main.o iconnconfig   # force rebuild with the new define
qmake6 ../iConnConfig.pro "CONFIG+=debug_screenshots"
make
./iconnconfig --screenshots /tmp/iconnconfig-shots
```

## Packaging

An Arch Linux `PKGBUILD` is included (`makepkg -si`). AppImage and Flatpak
packages are not provided: both complicate the ALSA sequencer and USB
access that this tool needs.
