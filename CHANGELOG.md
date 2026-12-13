# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/).

## [0.6] - 2026-12-13

### Added

- CMake presets (`default`, `screenshots`) for reproducible out-of-source builds.
- CPack generation of distro-neutral `.tar.gz` and `.tar.zst` archives.
- `clang-format` / `clang-tidy` integration; `format` and `format-check`
  targets format only changed lines, so legacy code is not rewritten.
- An `uninstall` target driven by CMake's `install_manifest.txt`.
- A `main` branch as the canonical fork line; `master` is the archived
  upstream branch.

### Changed

- Build system migrated from qmake to CMake; the version is now defined
  once in `CMakeLists.txt`.
- Installed icon now uses the freedesktop hicolor tree and matches the
  `.desktop` entry; the license is installed too.

### Removed

- `build.sh`, `scripts/install.sh`, `scripts/uninstall.sh`, `PKGBUILD`,
  `iConnConfig.pro`, `.astylerc` and the external PKControls checkout.

### Fixed

- 134 compiler warnings (ALSA header, deprecated Qt APIs, clang-only pragmas).
- Legacy CRLF sources normalized to LF.

## [0.5] - 2026-12-12

### Added

- Qt 6 port with light, dark and system-following palette-driven themes.
- USB host device discovery with per-port assignment, auto-assign,
  release-all and conflict detection.
- Versioned JSON configuration export/import with device identity metadata.
- Live per-port MIDI activity dock, timestamped decoded SysEx log and
  configurable status LEDs.
- Gated developer-only screenshot harness.
- Basic Linux packaging: qmake install rules, `.desktop` file and icons.

### Changed

- QSettings organization changed from `punkt-k` to `iConnConfig`, with a
  one-time automatic migration of existing settings.
- UI: readable values, LED labels, status tips, compact activity layout,
  16-channel column alignment and remembered tabs per port.
- SysEx transaction-ID matching and longer query timeouts for slow replies.

### Fixed

- Qt6 picker table rendering, DisplayRole fallthrough and duplicate port rows.
- SIGSEGV after a device timeout.
- Duplicate Select menu entries and dialog geometry persistence.
- Light-theme contrast, routing labels and remap column readability.

## Earlier versions

See [HISTORY.md](HISTORY.md) for upstream notes and the development timeline.

[0.6]: https://github.com/mywonderland808/iconnconfig/compare/v0.5...v0.6
[0.5]: https://github.com/mywonderland808/iconnconfig/releases/tag/v0.5

