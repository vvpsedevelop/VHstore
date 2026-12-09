# VH detached signed-manifest contract (draft)

## Status

This document defines a narrow verification boundary only. It is **not** a
package format, loader, or release-signing system. The host-side policy
interface and optional OpenSSL Ed25519 adapter are implemented. There is no
production trusted-key allowlist, release key, manifest parser, or PS4 crypto
integration.

## Signature input

- Algorithm: Ed25519.
- Public key: exactly 32 bytes.
- Detached signature: exactly 64 bytes.
- Key identifier: 1–64 ASCII characters from `A-Z`, `a-z`, `0-9`,
  underscore, and hyphen.
- Signed message: the exact manifest byte sequence as stored. No JSON
  reserialization, whitespace normalization, newline conversion, or other
  canonicalization is performed by the policy layer.
- The detached signature covers the complete manifest byte sequence. Any
  change to one byte must invalidate the signature.

A future parser must reject duplicate fields, unknown critical fields,
invalid encodings, oversized input, and ambiguous representations. The byte
sequence verified must be exactly the byte sequence parsed.

## Trust rules

1. Resolve the key identifier only against a locally provisioned, reviewed
   allowlist.
2. Reject unknown keys, duplicate key identifiers, malformed inputs, missing
   verifier backends, and failed signatures.
3. Never accept a key supplied only by the package being checked.
4. Do not provide a permissive fallback or test-key fallback.
5. Key rotation and revocation must be explicit, versioned, and auditable.
6. A valid signature proves only that the corresponding private key signed
   the exact bytes; it does not prove code safety or authorize execution.

## Implemented verification

The generic policy resolves a key ID against the caller-supplied allowlist
and invokes a verifier callback. When OpenSSL Crypto is available at build
time, `ed25519_verify_openssl` uses the OpenSSL EVP Ed25519 API.

CI signs test bytes using an ephemeral deterministic test-only private seed,
then verifies the signature through the real OpenSSL backend. It also checks
that a one-byte message modification and a modified signature are rejected.
This validates the host adapter against the test vectors generated at runtime;
it is not a release-signing setup or a production key ceremony.

## Remaining gaps

- No production trusted public keys or key provisioning/rotation/revocation.
- No strict manifest parser or canonical package format.
- No cryptographic integration for a PS4 target.
- No package reader, module loader, or module execution authorization.

The existing module metadata validator still receives signer/review booleans
as policy inputs. Those booleans are not cryptographic evidence and must not
be treated as proof of signature validity.
