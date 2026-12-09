# VH detached signed-manifest contract (draft)

## Status

This defines a narrow verification boundary only. It is **not** a package
format, loader, or release-signing system. The host-side policy interface,
optional OpenSSL Ed25519 adapter, and bounded fixed-order metadata parser
are implemented. There is no production trusted-key allowlist, release-key
ceremony, package reader, or PS4 crypto integration.

## Signature input

- Algorithm: Ed25519.
- Public key: exactly 32 bytes.
- Detached signature: exactly 64 bytes.
- Key identifier: 1–64 ASCII characters from `A-Z`, `a-z`, `0-9`,
  underscore, and hyphen.
- Signed message: the exact manifest byte sequence as stored. No JSON
  reserialization, whitespace normalization, newline conversion, or other
  canonicalization is performed.
- The detached signature covers the complete manifest byte sequence. Any
  change to one byte must invalidate the signature.
- The parser consumes the same caller-owned byte view and returns string
  views into that buffer; the input buffer must remain alive while those
  views are used.

## VH-MANIFEST/1 format

The parser accepts at most 1024 bytes, LF line endings, one final LF, exactly
ten lines, printable ASCII field content, and the exact field order below. It rejects duplicate, reordered,
missing, unknown, empty, or additional fields; CR, NUL, and tab bytes;
unsupported headers; non-decimal or non-canonical integers; and 32-bit
integer overflow.

```text
VH-MANIFEST/1
id=sample_diag
version=1.2.0
firmware_min=14.00
firmware_max=14.02
sha256=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef
abi_major=1
abi_minor=0
capabilities=1
auto_start=0
```

This is illustrative metadata, not a signed or installable module. Parsing
does not validate semantic rules such as identifier syntax, firmware
compatibility, digest meaning, capability authorization, review status, or
signer trust. Trust and review are not fields in this format and must never
be inferred from it.

## Trust rules

1. Resolve the key identifier only against a locally provisioned, reviewed
   allowlist.
2. Reject unknown keys, duplicate key identifiers, revoked or disabled keys,
   malformed inputs, missing verifier backends, and failed signatures.
3. Never accept a key supplied only by the package being checked.
4. Do not provide a permissive fallback or test-key fallback.
5. Key rotation and revocation must be explicit, versioned, and auditable.
6. A valid signature proves only that the corresponding private key signed
   the exact bytes; it does not prove code safety or authorize execution.

## Implemented verification

The generic policy resolves a key ID against the caller-supplied allowlist,
rejects duplicate, revoked, or disabled key records, and invokes a verifier callback. When OpenSSL Crypto is available at build
time, `ed25519_verify_openssl` uses the OpenSSL EVP Ed25519 API.

CI signs test bytes using an ephemeral deterministic test-only private seed,
then verifies the signature through the real OpenSSL backend. It also checks
that a one-byte message modification and a modified signature are rejected.
This is a host test, not a release-signing setup or production key ceremony.

## Signed module validation

The host library also exposes `verify_signed_module_bytes`. It verifies the exact manifest bytes, parses the same bytes, checks the caller-supplied module byte view against the SHA-256 digest in the signed manifest, and validates firmware range, ABI, capability bits, and a separately supplied local-review decision. The local-review input is an external policy assertion, never a manifest field. CI exercises this pipeline using a real ephemeral Ed25519 test key and rejects module-byte substitution.

The caller-buffer API accepts bytes already supplied by its caller. A second API, `verify_signed_module_stream`, accepts a caller-provided read callback and hashes with a fixed 4 KiB maximum buffer and a hard byte limit. Neither API is a package reader or accesses PS4 storage, unpacks an archive, installs, maps, or executes a module.

## Remaining gaps

- No production trusted public keys or persistent key provisioning/rotation/revocation service.
- No signed package container/envelope or key-ID/signature transport format.
- No cryptographic integration for a PS4 target.
- No package reader, module loader, or module execution authorization.

The existing module metadata validator still receives signer/review booleans
as policy inputs. Those booleans are not cryptographic evidence and must not
be treated as proof of signature validity.
