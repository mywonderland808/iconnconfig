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
- Build tooling: CMake presets and out-of-source builds, pkg-config for
  ALSA/libusb, vendored PKControls, CPack distro-neutral archives, an
  uninstall target and a single version constant

## Earlier versions

See [HISTORY.md](HISTORY.md) for upstream notes and the development timeline.
