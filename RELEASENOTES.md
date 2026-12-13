# Release notes

## 0.5 (current)

- Qt 6 port with palette-driven light/dark/system themes
- mio10 Classic SysEx support: device info, IP, routing, filters, remaps,
  USB-host reservations, save/restore
- USB host dialog with automatic or manual device-port assignment
- JSON configuration export/import with device identity metadata
- Live MIDI activity dock using `GetMIDIMonitor` (0x70)
- Timestamped, decoded SysEx log dock with filtering and export
- Status LEDs for device link and attached USB MIDI devices
- Many GUI fixes: checkbox contrast, column alignment, remembered tabs,
  compact activity layout and corrected routing labels
- Build tooling: out-of-source builds via `./build.sh`, pkg-config for
  ALSA/libusb, single version constant, Arch PKGBUILD, install/uninstall
  scripts

## Earlier versions

See [HISTORY.md](HISTORY.md) for upstream notes and the development timeline.
