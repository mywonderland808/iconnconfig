# History

This file preserves historical notes from the upstream project and its
Qt6 fork. For current changes see [RELEASENOTES.md](RELEASENOTES.md).

## Upstream project

IConnConfig was developed by Holger Dehnhardt with help from Olivier
Humbert and JP Cimalando. Upstream supported command-version-1 devices
including mio, mio2, mio4, mio10, iConnectMIDI1/2+/4+, iConnectAUDIO4+,
iConnectAUDIO2+, PlayAUDIO12, AUDIO4c and ConnectAUDIO2/4.

The upstream project also included audio mixer configuration for audio
enabled devices. Some of that code remains in this fork but is not the
primary focus.

## Upstream development timeline

- 2017-03: project started; device detection and SysEx communication added
- 2017-06: device name, IP, routing and save/restore implemented
- 2019-02: port filters, port info and remapping added
- 2019-03 to 2020-04: audio configuration and mixer added
- 2020-04: Qt 4.8 compatibility work, memory-leak fixes, Windows support

## Qt6 fork

- Ported to Qt 6 with Qt6-compatible controls and palette handling
- Fixed SysEx transaction matching and several startup crashes
- Added USB-host device assignment, config export/import and live monitoring
- Added system/light/dark themes and readable table styling
- Reworked build tooling: CMake out-of-source builds, CPack packaging and
  vendored, patched PKControls widgets for reproducible offline builds
