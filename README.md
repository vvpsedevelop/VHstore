# VH MODS

Minimal PS4 browser landing page for firmware 14.02.

## GitHub Pages

- Site: https://vvpsedevelop.github.io/VHstore/
- Entry point: `index.html`
- Hosting: GitHub Pages via GitHub Actions
- Repository: https://github.com/vvpsedevelop/VHstore

## Flow

1. Displays the target firmware version and one central **JAILBREAK** button.
2. Opens the community loader in a new tab.
3. After the user completes the process on the console, they manually confirm success.
4. The page then displays **VH MODS installed!** and **Приятной игры!**

The page cannot detect GoldHEN/kernel state from ordinary browser JavaScript. The success confirmation is therefore manual, not an automatic verification. GoldHEN and the loader remain separate third-party projects.
