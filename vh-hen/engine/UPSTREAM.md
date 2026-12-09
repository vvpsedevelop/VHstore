# VH HEN exploit-host dependency

VH HEN uses the PS4 path from **ufm42/wobkot**, pinned to commit \`728f9889e9ebf65fb2f010494fab36f10f4413e6\` (2026-12-07).

- Upstream: https://github.com/ufm42/wobkot
- License: MIT; see \`LICENSE.txt\`.
- The PS4 path is used only for the 14.02 target in this alpha.
- VH changes the loader to use the VH-authored flat payload, to resolve assets relative to this engine directory, and to report engine state to the VH page.
- The VH payload source is maintained under \`vh-hen/runtime/v0.1/\`.

The upstream repository credits the WebKit and kernel research lineage in its README. This dependency is not presented as VH-authored exploit research. Do not remove its license or attribution when modifying or redistributing the engine.
