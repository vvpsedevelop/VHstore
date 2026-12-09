# VH HEN exploit-host research reference

The pinned upstream research reference is **ufm42/wobkot**, commit \`728f9889e9ebf65fb2f010494fab36f10f4413e6\` (2026-12-07).

- Upstream: https://github.com/ufm42/wobkot
- Declared license: MIT; see \`LICENSE.txt\`.
- The upstream README lists PS4 firmware 9.00–14.02.
- Only the generic \`misc.js\` and \`userland.js\` helper files are currently vendored for evaluation. The PS4 exploit engine and kernel stage are **not integrated** into VH HEN.
- No upstream payload binary is bundled or relabeled as VH HEN.
- The VH-authored runtime payload source is maintained under \`vh-hen/runtime/v0.1/\`.

The upstream repository credits the WebKit and kernel research lineage in its README. This dependency is not presented as VH-authored exploit research. Do not remove its license or attribution when modifying or redistributing the vendored files.
