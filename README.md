# iConnConfig

> **Maintained fork (Qt 6).** Check out the `main` branch — this is where
> development continues. The `master` branch is the archived upstream line.

A Linux configuration utility for iConnectivity MIDI interfaces. This Qt 6
fork focuses on the mio10 and the Classic SysEx protocol (command version 1).
It also retains the upstream audio-device configuration code.

The original project was created by Holger Dehnhardt and is MIT licensed;
see [AUTHOR.md](AUTHOR.md) and [LICENSE.md](LICENSE.md).

## Features

- Device detection over ALSA MIDI and USB host device discovery
- Device name and Ethernet/IP configuration
- MIDI routing, filtering, controller and channel remapping
- USB-host device reservation with per-device-port assignment
- Save/restore configuration to/from device flash
- JSON configuration export/import
- Live per-port MIDI activity monitor and SysEx/system log
- Light, dark and system-following themes
- Configurable status LEDs for device link and attached USB MIDI devices

## Build and run

See [BUILD.md](BUILD.md) for dependencies and details. The patched
`PKControls` widgets are vendored in `third_party/PKControls`, so no extra
download is needed.

```bash
cmake --preset default
cmake --build --preset default
./build/iconnconfig
```

## Install / uninstall

```bash
sudo cmake --install build
sudo cmake --build build --target uninstall
```

The install includes the binary, a `.desktop` entry, a 128×128 icon and the
license. The uninstall target removes exactly the installed files. User
settings are stored in `~/.config/iConnConfig/iConnConfig.conf` and are
**not** removed by uninstall. Settings from the old `punkt-k` path are
migrated automatically on first start.

CPack produces distro-neutral `.tar.gz` / `.tar.zst` archives with
`cmake --build build --target package`. AppImage and Flatpak are not
provided: both complicate access to the ALSA sequencer and USB host ports.

## Configuration export / import

The device configuration can be saved to JSON and restored later:

- **File > Export Configuration...** writes a snapshot to disk.
- **File > Import Configuration...** reads it back, writes all settings to
  the device and stores them in flash memory.

Command line equivalents:

```bash
./build/iconnconfig -f backup.json --export   # export
./build/iconnconfig -f backup.json            # import
```

The format is versioned and records product ID and serial number.

## Live monitoring

The **MIDI Activity** dock shows port-level MIDI activity (green = input,
blue = output, cyan = both). The **SysEx Log** dock shows decoded traffic.
Both can be toggled in **View > Panels**.

Support for newer TNG-protocol devices is not implemented. See
[mioctl](https://codeberg.org/pmatilai/mioctl) for those devices.

Historical upstream notes are in [HISTORY.md](HISTORY.md).
