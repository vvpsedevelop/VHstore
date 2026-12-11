# VH HEN Runtime 0.1.2-alpha

This is the first VH-authored PS4 userland payload component. It is a flat x86-64 FreeBSD-targeted image intended for the PS4 browser exploit host to map and start as a thread after the exploit has completed its privilege transition.

## Runtime behaviors

- Serves a self-contained dark local manager page at `http://127.0.0.1:9021/`. The page reads runtime status and sends user-entered notifications through the same-origin notification route; it uses no external assets or network services.
- The `/status` JSON response reports both `status` and `notify` services.

## Included service

- Verifies that the current process reports UID 0 before starting.
- Sends a PS4 system notification for startup and failure states.
- Starts a small HTTP status endpoint on TCP port **9021**, bound only to IPv4 loopback (`127.0.0.1`) so it is not exposed to the local network.
- Responds to `GET /status` with a JSON status document identifying the VH HEN runtime and its version.
- Returns explicit `400`, `404`, and `405` responses for malformed requests, unknown paths, and unsupported methods.
- Exposes an opt-in loopback-only `GET /notify?message=...` route that sends a bounded ASCII message through the PS4 notification device and reports whether the device write succeeded. Percent escapes are validated; control bytes, extra query parameters, empty messages, and oversized messages are rejected.
- Uses a bounded, allocation-free request-line parser; request lines over 256 bytes, control characters, tabs, repeated separators, and unsupported HTTP versions are rejected. Only `GET /`, `GET /status`, and `GET /notify?message=...` are exposed.
- Uses a shared, injectable bounded request-line reader that accumulates fragmented TCP reads, stops at the first `CRLF`, retries `EINTR`, and rejects exhausted buffers. Host tests exercise fragmented input, interruption, EOF, and capacity boundaries; CI also runs the HTTP tests under AddressSanitizer and UndefinedBehaviorSanitizer.
- Rebuilds each HTTP `Content-Length` from the compiled response bytes at send time, avoiding hand-maintained length drift. The shared writer is host-tested for stale lengths, malformed and duplicate length headers, fragmented writes, `EINTR`, missing length headers, and failed writes.
- Completes partial response writes and retries writes interrupted with `EINTR`; invalid interruption-code configuration is rejected to prevent zero-progress retry loops. Other write failures stop the response. The x86-64 syscall wrapper models the result register and condition-code output explicitly.

The local manager and notification endpoint are deliberately limited first services. The page is served by the runtime itself and is available only through the loopback listener. The notification device structure and syscall ABI still require physical-console validation. It does not install packages, modify firmware, patch persistent storage, or load third-party modules.

## Build

Requires Clang, LLD, GNU binutils (readelf, objcopy) and Bash.

\`\`\`sh
./build.sh ./out
\`\`\`

The output \`vh_payload.bin\` is a raw position-independent image with entry point at offset zero. The build first compiles and runs the host-side HTTP reader tests, then builds the payload. It fails if ELF relocations remain or the image size is outside the expected bounds.

See [HARDWARE-VALIDATION.md](HARDWARE-VALIDATION.md) for the explicit prerequisites that must be met before any physical-console test. The current state is blocked; do not launch this payload on a PS4.

## Runtime limits

- This payload is not a complete HEN and does not provide FTP, package installation, Debug Settings, plugin loading, or other HEN services.
- The listener runs in the PS4 browser process. Keep the browser open while testing; closing it ends this first-session runtime.
- The payload has not yet been validated on physical PS4 hardware. Host compilation and parser tests do not prove syscall or ABI compatibility. The listener uses a bounded 512-byte request buffer and handles fragmented request lines. It binds to `127.0.0.1` only; the status endpoint is not intended to be reachable from other devices. It is still sequential and has no per-client read timeout, so a slow client can occupy the listener; do not expose the endpoint to untrusted networks.
- The exploit host is a separately attributed upstream component. VH-authored runtime code remains in this directory.
