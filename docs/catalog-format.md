# VHstore catalog format

VHstore separates descriptive metadata from downloadable files. A catalog entry is not itself permission to redistribute a package.

## Required fields

- `id`: stable lowercase identifier
- `title`: display title
- `description`: factual short description
- `category`: Games, Utilities, Emulators, Tools
- `platform`: PS4
- `publisher`: author or project owner
- `sourceUrl`: official project or release page
- `license`: SPDX identifier or explicit upstream license note
- `artworkUrl`: artwork URL only when reuse is permitted
- `downloadMode`: `official-release-page` or `authorized-direct-file`
- `redistributionPermission`: evidence URL or `not-granted`

## Download policy

The app may directly download a package only when the project license or an explicit author grant permits redistribution and the exact artifact is from the official project. Otherwise, open the upstream release page.

Do not ingest torrent indexes, debrid-only links, third-party mirrors, console game dumps, or commercial PKG links without permission. A disclaimer does not replace redistribution rights.

## Future catalog service

The native app will consume a versioned JSON manifest over HTTPS. The manifest should include an ETag/version, timestamp, item IDs, metadata, permitted artwork URLs, and integrity hashes for authorized direct packages. The downloader must verify SHA-256 before installation and retain the source attribution in the detail page.