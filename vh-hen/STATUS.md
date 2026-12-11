# VH HEN status

**Project state:** research prototype and desktop safety core.  
**Target under research:** PS4 system software 14.02 (research target only; not confirmation of the user's console firmware).  
**Release state:** not a jailbreak release; no installable VH HEN package exists.

## Implemented and host-tested

- Read-only browser diagnostics page.
- Strict firmware parsing and exact 14.02 research-target gate.
- Fail-closed feature policy and runtime lifecycle state machine.
- Bounded fixed-order manifest parser.
- SHA-256 and bounded callback-based stream hashing.
- Detached Ed25519 signature policy with caller-supplied trusted keys and explicit in-memory disabled/revoked key states.
- Explicit in-memory signing-key enabled/revoked checks.
- Signed-manifest verification before parsing the exact same bytes.
- Signed-module validation for digest, firmware, ABI, and separate local review.
- Streaming signed-module verification with a fixed 4 KiB maximum buffer and caller-set byte limit.
- C-compatible ABI header draft and C11 compile smoke test.
- CI tests using OpenSSL EVP Ed25519 and test-only keys.

These components are desktop-side policy and verification code. They do not communicate with or modify a PS4.

## Not implemented

- First VH-authored userland payload v0.1.2-alpha exists: UID gate, PS4 notification, and HTTP status endpoint on TCP 9021. The endpoint serves a self-contained loopback manager page at `/`, runtime status at `/status`, and a bounded `/notify?message=...` notification command. It returns explicit 400/404/405 responses plus 202/503 for notification attempts, and has host tests for request parsing and safe query decoding. The local page, syscall ABI, and notification device structure still require physical-console validation. Response writes use a shared host-tested framing writer that recalculates `Content-Length`, handles partial progress and retries `EINTR`; tests cover stale and multi-digit lengths, empty bodies, malformed and duplicate length headers, fragmented writes, `EINTR`, missing headers, invalid interruption-code configuration, and failed writes. The HTTP test binary also passes AddressSanitizer and UndefinedBehaviorSanitizer in CI. CI builds the flat host-targeted payload twice and confirms byte-for-byte identical output. The x86-64 syscall wrapper explicitly models the result register and condition-code output. The payload remains host-built only and has not been run on a console.
- No integrated browser-to-kernel exploit chain or complete VH HEN runtime.
- No VH-authored kernel exploit or kernel patch set.
- No PS4-compatible Ed25519 backend or verified PS4 ABI.
- No dynamic module loader or plugin runtime.
- No package container, package reader, installer, or installable VH HEN PKG.
- No FTP, BinLoader, Klog, Debug Settings, Remote Package Install, or other HEN services.
- No production signing keys, persistent trust store, or release-signing process.
- No physical-console validation or recovery test.

## Firmware and source boundary

The 14.02 research record identifies Wobkot and Afterglow as separate upstream research components. They have not been integrated into this repository. Afterglow's Slopkit-derived files have unresolved licensing status and are excluded from copying. Upstream maintainer reports are not VH validation.

## Release gate

VH HEN must remain marked **not ready** until the complete chain, all imported source and licenses, a VH-authored runtime, platform crypto/ABI, cleanup behavior, recovery path, and repeated physical-console tests are independently reviewed. Desktop CI passing is not a substitute.

Do not install or execute experimental artifacts on a PS4.
