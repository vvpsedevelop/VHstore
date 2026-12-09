# VH detached signed-manifest contract (draft)

## Status

This document defines a narrow verification boundary only. It is **not** a
cryptographic implementation, package format, loader, or release-signing
system. VH currently ships no Ed25519 backend and no production trusted-key
allowlist. Verification must remain unavailable until both are reviewed and
integrated.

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

The manifest parser and the cryptographic verifier are separate stages. A
future parser must reject duplicate fields, unknown critical fields, invalid
encodings, oversized input, and ambiguous representations before policy
evaluation. The byte sequence verified must be exactly the byte sequence
parsed; implementations must not verify one representation and parse another.

## Trust rules

1. Resolve the manifest's key identifier only against a locally provisioned,
   reviewed allowlist.
2. Reject unknown keys, duplicate key identifiers, malformed inputs, missing
   verifier backends, and failed signatures.
3. Never accept a key supplied only by the package being checked.
4. Do not provide a permissive fallback, test-key fallback, or "continue
   anyway" path.
5. Key rotation and revocation must be explicit, versioned, and auditable.
6. A valid signature proves that the corresponding private key signed the
   exact bytes. It does not prove that the code is safe, reviewed, compatible,
   or authorized to execute.

## Current implementation boundary

`signature_policy.hpp/.cpp` implements allowlist selection and fail-closed
callback dispatch. The callback is an integration seam, **not** a cryptographic
backend. The unit tests use a deliberately fake test callback to test control
flow only; they do not validate Ed25519. No private keys, production public
keys, package files, platform storage access, or module execution are included.

The existing module metadata validator still receives signer/review booleans
as policy inputs. Those booleans are not cryptographic evidence and must not be
treated as proof of signature validity. A later integration must derive
signature trust from this verification boundary rather than caller-provided
flags.
