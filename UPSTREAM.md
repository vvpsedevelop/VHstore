# Upstream attribution

VHstore is being adapted using the publicly available **NULL_store** PS4 project as its technical reference and GPL-3.0 codebase.

- Upstream project: https://github.com/lastrowcritic/null-store-ps4
- Upstream revision reviewed: `56f7f841ffdf285d3ea35fe59e9bd513acc806ce`
- Upstream license: GNU General Public License v3.0; see [LICENSE-NULL_STORE](LICENSE-NULL_STORE).
- Upstream author and contributors retain their original copyright and attribution.

VHstore branding, name, icon, package identifiers, and project-specific changes belong to VHstore. This does not transfer ownership of upstream code, third-party artwork, game assets, catalog entries, or external files.

## Scope of this migration

The upstream project provides useful implementation references for the PS4 renderer, catalogue UI, package installation, queue persistence, and resident worker architecture. The current VHstore source tree is still the earlier SDL2 prototype; this commit records the license and migration baseline, not a completed code transplant. Each imported source file must retain its copyright/license notices, and third-party dependencies keep their own licenses.

## Catalog provenance

NULL_store's bundled catalogue is a third-party index and contains links to external torrent sites. A public listing, repository disclaimer, or GPL license for the application does not grant rights to redistribute commercial game packages. VHstore may reuse factual metadata for discovery, but a download action is enabled only for an official developer release or a source with documented authorization. No torrent/debrid links or commercial game packages are imported by this migration.

## Required notices

VHstore must ship this attribution, the upstream GPL-3.0 license, and any notices for imported third-party components. If upstream GPL-covered code is distributed, the corresponding source and modifications must remain available under GPL-3.0.
