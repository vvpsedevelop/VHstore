# VH HEN safety core

This is a **host-buildable policy library**, not a PS4 payload or jailbreak.

## Implemented policy layer

- strict firmware version parsing;
- exact initial-target matching for firmware 14.02;
- a central feature catalog for diagnostics, FTP, remote package install, BinLoader, Klog, plugin loading, and kernel patches;
- fail-closed handling for unknown feature identifiers;
- runtime features disabled by default;
- persistent-storage writes blocked without a separate consent flag;
- unreviewed runtime implementations remain blocked even after opt-in;
- a pure runtime lifecycle state machine: Dormant → Prepared → Active → Stopping → Stopped, with failure and cleanup-confirmed reset paths;
- shutdown transitions remain available even when the feature gate denies activation.

The catalog and lifecycle state machine describe policy only. They do not implement any listed service, execute a payload, or communicate with a PS4.

## Build and test (desktop)

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

A passing desktop test validates only this policy library. It does not demonstrate PS4 compatibility, validate an exploit chain, or make any feature safe to run on a console.
