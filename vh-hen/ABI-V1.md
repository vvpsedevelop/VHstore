# VH Payload ABI v1 — draft contract

**Status:** interface draft only. No PS4 loader or module execution exists.

## Compatibility

- ABI major must match exactly.
- A module may require an ABI minor no newer than the host.
- All public structs begin with `vh_abi_version` where applicable and include `struct_size`.
- The ABI is C-compatible. Do not expose C++ classes, STL types, exceptions, RTTI, or compiler-specific object layouts across the boundary.
- The host owns memory passed to callbacks. A module must not retain callback-owned pointers after the call unless a future contract explicitly permits it.

## Lifecycle

1. The host validates firmware, module metadata, signature, hash, capability policy, and user consent.
2. The host may query module metadata without starting it.
3. A module may be started only after every gate succeeds.
4. The host can request stop at any time; modules must make stop idempotent and bounded.
5. The host considers cleanup complete only after the module confirms stop and the host verifies all registered resources are released.
6. Startup persistence and auto-start are prohibited in ABI v1.

## Host API

The initial host API is intentionally small:

- bounded logging callback;
- read-only firmware version query;
- stop request callback.

No arbitrary file access, raw syscalls, kernel memory access, package installation, or unrestricted network API is exposed through this draft.

## Capability rules

Requested capability bits are declarations, not grants. The host must authorize each operation independently. Unknown bits, unknown module IDs, incompatible ABI versions, invalid firmware ranges, untrusted signatures, and unreviewed modules fail closed.

## Error handling

Modules return explicit `vh_status` values. They must not throw exceptions across the C ABI. A host callback failure must be treated as a failed operation, not silently ignored.

## Safety boundary

This ABI does not implement an exploit, kernel patch, payload loader, plugin loader, signature verifier, or service. It is a reviewable interface proposal for future work and is compiled only as a header-compatibility check on desktop.
