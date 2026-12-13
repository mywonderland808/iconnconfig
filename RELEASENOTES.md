# Release notes

## 0.6 (current)

- Migrated the build to CMake with `CMakePresets.json` and CPack archives
- Vendored the patched PKControls widgets for offline, reproducible builds
- Added install/uninstall targets and plain CMake build/install workflow
- Added clang-format / clang-tidy integration with changed-lines-only formatting
- Resolved compiler warnings and normalized source line endings
- Reorganized the fork onto a dedicated `main` branch with Conventional Commits

## 0.5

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
