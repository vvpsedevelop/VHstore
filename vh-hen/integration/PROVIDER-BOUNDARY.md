# HEN provider boundary

VH now has a small provider-discovery ABI so the frontend and service manager do not depend directly on one HEN implementation.

## Providers

- `none`: default safe state.
- `external-goldhen`: reserved integration slot. It is discovery-only and does not bundle, launch, patch, or load GoldHEN.
- `native-vh`: reserved for the future VH implementation.

The current provider stub reports both external GoldHEN and native VH as unavailable. It reports no supported firmware. This is intentional: the current PS4 target is 14.02, and the reviewed GoldHEN v2.4b18 release does not document 14.02 support.

## Replacement path

The UI and service manager should depend only on `vh_provider.h`. When a compatible external provider is legitimately available, a separate reviewed adapter can implement the same boundary. When native VH is ready, replace the adapter implementation while keeping the frontend contract stable.

Do not:
- bundle a GoldHEN release binary into a VH package;
- rename a GoldHEN binary as VH;
- assume an installed HEN is compatible based only on its presence;
- enable kernel, memory-write, PRX-loading, or package-install operations through this discovery API.

## Build test

The host-side `vh_provider_tests` target verifies provider identity, unavailable-by-default behavior, and invalid-argument handling. Passing this test validates only the host-side provider contract, not PS4 firmware compatibility.
