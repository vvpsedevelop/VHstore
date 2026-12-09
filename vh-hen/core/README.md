# VH HEN safety core

This is a **host-buildable policy library**, not a PS4 payload or jailbreak.

## Implemented policy layer

- strict firmware version parsing;
- exact initial-target matching for firmware 14.02;
- a central feature catalog for diagnostics, FTP, remote package install, BinLoader, Klog, plugin loading, and kernel patches;
- fail-closed handling for unknown feature identifiers;
- runtime features disabled by default;
- persistent-storage writes blocked without a separate consent flag;
- unreviewed runtime implementations remain blocked even after opt-in.

The catalog describes policy only. It does not implement any listed service.

## Build and test (desktop)

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

A passing desktop test validates only this policy library. It does not demonstrate PS4 compatibility, validate an exploit chain, or make any feature safe to run on a console.
