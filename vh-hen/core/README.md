# VH HEN safety core

This is a **host-buildable policy library**, not a PS4 payload or jailbreak.

It currently provides:
- strict firmware version parsing;
- exact initial-target matching for 14.02;
- a fail-closed feature gate;
- unit tests for malformed versions and disabled/unimplemented features.

It deliberately does not contain kernel exploit code, kernel patches, payload execution, package installation, or persistent system modifications.

## Build and test (desktop)

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

A passing desktop test validates only this policy library. It does not demonstrate PS4 compatibility or make any feature safe to run on a console.
