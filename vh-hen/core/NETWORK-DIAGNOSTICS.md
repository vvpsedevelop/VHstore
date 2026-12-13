# Network diagnostics provider

This module defines a bounded, provider-neutral snapshot for link state and IPv4 configuration. A caller supplies a provider callback; the core validates the returned state and all address strings before copying the snapshot to the caller.

Supported states are unavailable, disconnected, connecting, connected, and error. Address fields are fixed 16-byte IPv4 text buffers. Connected snapshots must include a valid IPv4 address; non-connected snapshots must not include address data. Gateway and DNS values are optional when connected.

The module deliberately does not create sockets, query interfaces, invoke system calls, or assume a PS4 network ABI. A future platform adapter must be reviewed and tested independently before it can supply real device data.
