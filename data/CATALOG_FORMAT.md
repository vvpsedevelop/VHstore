# VHstore catalog format

The storefront at `/store/` reads `data/catalog.json`.

Only include homebrew, freeware, public-domain software, or PKG files distributed with the rights-holder's permission.

Each item supports:
- `title` (required): display name
- `category`: category shown in filters
- `description`: short description
- `cover`: HTTPS image URL for the cover
- `pkg_url`: direct HTTPS/HTTP URL to an authorized PKG file
- `firmware`: compatibility label, e.g. `PS4 / GoldHEN`
- `size`: file size in bytes
- `version`: release version
- `updated`: ISO date, e.g. `2026-12-13`

Example structure:

```json
{
  "version": 1,
  "items": [
    {
      "title": "Example homebrew app",
      "category": "Homebrew",
      "description": "Short description.",
      "cover": "https://example.org/cover.jpg",
      "pkg_url": "https://example.org/app.pkg",
      "firmware": "PS4 / GoldHEN",
      "size": 12345678,
      "version": "1.0.0",
      "updated": "2026-12-13"
    }
  ]
}
```

The storefront validates URLs as HTTP(S), renders cards and cover images, supports search, category filters and sorting, and opens the PKG URL. It does not install packages from a browser.
