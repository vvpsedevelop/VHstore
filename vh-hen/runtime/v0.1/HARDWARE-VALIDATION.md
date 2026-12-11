# VH HEN runtime 0.1 hardware validation gate

**Status: BLOCKED — do not launch this payload on a PS4.**

This document is a release gate, not a user test procedure. Host CI passing does not establish PS4 compatibility.

## Required before any console test

- [ ] The exact firmware on the target console is read directly from Settings → System → System Information. The repository's 14.02 research target is not evidence that a particular console runs 14.02.
- [ ] The payload entry contract is verified against the actual host that will load it: calling convention, thread entry signature, stack alignment, register state, and lifetime of the mapped image.
- [ ] Every syscall number and syscall argument convention is checked against an authoritative PS4/FreeBSD target reference for the exact firmware.
- [ ] The `sockaddr_in` layout and byte order are verified against the target SDK or an independently validated platform header.
- [ ] The `/dev/notification0` request structure, field offsets, write semantics, and required permissions are verified against authoritative target documentation or independently validated code.
- [ ] The source and license review for every external prerequisite is complete. No unresolved or unlicensed code is copied into VH.
- [ ] The host integration has an independently reviewed failure/cleanup path. A failed start must not leave persistent changes.
- [ ] A recovery plan exists and has been reviewed before a physical test.

## Current evidence

- Desktop safety-core tests pass.
- HTTP parser and response-writer tests pass, including fragmented input, partial writes, `EINTR`, stale and multi-digit content lengths, empty bodies, malformed headers, and failure cases.
- HTTP tests pass under AddressSanitizer and UndefinedBehaviorSanitizer.
- CI builds the raw host-targeted payload twice and confirms byte-for-byte identical output.
- None of these checks execute the payload on PS4 hardware or validate the target syscall/device ABI.

## Release blockers

- No integrated browser-to-kernel chain is present in VH.
- No VH-authored kernel component or kernel patch set is present.
- No verified PS4 loader/entry ABI is present.
- The notification device structure remains unverified on hardware.
- No physical-console validation or recovery test has been completed.

## Decision

Keep the payload marked **not ready** until every prerequisite above is supported by reviewable evidence. Do not ask a user to launch it, and do not publish it as a jailbreak or HEN release, before that gate is cleared.
