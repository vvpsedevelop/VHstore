# VHstore architecture

## Client

- Native PS4 application for GoldHEN.
- SDL2 rendering and DualShock navigation.
- Versioned JSON catalog manifest.
- Game detail, category, search, favorites, queue, library and settings views.
- Network and download operations must run outside the render loop.

## Download pipeline

1. Resolve a catalog item to its authorized official artifact.
2. Check free space and destination.
3. Download to a temporary file with progress reporting.
4. Support HTTP range resume only when the origin advertises byte ranges.
5. Verify the published SHA-256.
6. Move the verified PKG into the install queue.
7. Ask the user to confirm installation through the supported GoldHEN/package installation mechanism.

## Background transfers

Background transfers require a separately validated PS4 service or worker. The UI must never claim a transfer continues after closing unless the worker is installed, running, and its status can be queried. Rest mode behavior is not assumed.

## Compatibility

Target firmware and GoldHEN compatibility must be tested on real hardware. CI success only proves that the package was built, not that it launches on a console.