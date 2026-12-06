# VHstore Web Catalog

Read-only browser catalogue for the VHstore PS4 homebrew index.

- Responsive desktop and mobile layout.
- Search by title, description, publisher, category and license.
- Category filters.
- Uses the same \`catalog/catalog.json\` as the native and desktop clients.
- Opens official upstream project/release pages only.
- No downloads, installation, package relay or console control.

## Deployment
The \`Deploy VHstore Web Catalog\` workflow publishes the site to GitHub Pages
whenever \`web/**\` or \`catalog/catalog.json\` changes.

If Pages is not enabled, open **Settings → Pages** and set
**Build and deployment → Source** to **GitHub Actions**.

Public address: https://vvpsedevelop.github.io/VHstore/
