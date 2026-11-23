# Alternatives to SHA-1 for `fhicl4::ParameterSetID`

## What the ID is used for

`ParameterSetID` is a deterministic, content-derived identifier, not an
authentication token. The current implementation hashes the expanded
`ParameterSet::to_string()` representation, caches the result, and renders the
20-byte SHA-1 digest as 40 lowercase hexadecimal characters
([`ParameterSetID.cc`](../fhiclcpp4/ParameterSetID.cc),
[`ParameterSet.cc`](../fhiclcpp4/ParameterSet.cc)).

The string is used as a key in the SQLite `ParameterSets` table and in compact
parameter-set serialization. Inserts use `INSERT OR IGNORE`, and stage-in
trusts the stored ID rather than re-hashing the blob
([`ParameterSetRegistry.cc`](../fhiclcpp4/ParameterSetRegistry.cc)).
Consequently, reproducibility across runs and a very low accidental-collision
rate matter even though cryptographic attack resistance does not.

There is a correctness edge case in the current implementation:
`ParameterSetID::reset` passes `hash.c_str()` to the SHA-1 implementation,
which treats it as a null-terminated string. If the serialized data contains
an embedded NUL, hashing stops there. A replacement should hash an explicit
byte range (`data()` and `size()`).

## Does C++23 provide a suitable hash?

No standard C++23 hash has the required persistent-output guarantee.
`std::hash` is specified for use with unordered containers; its result need
only remain consistent for equal inputs during one program execution. The
standard does not require the same output across runs, implementations, or
versions ([C++ draft: hash requirements](https://eel.is/c++draft/hash.requirements),
[unordered hash requirements](https://eel.is/c++draft/unord.hash)).
It is therefore unsuitable for stored IDs. oneTBB's default hash comparator
also delegates to `std::hash`, so oneTBB does not supply a stable persistent
hash ([oneTBB `_hash_compare.h`](https://github.com/uxlfoundation/oneTBB/blob/master/include/oneapi/tbb/detail/_hash_compare.h)).

## Options

| Option | Stability and size | Dependency | Assessment |
|---|---|---|---|
| **XXH3-128** | Stable output across platforms and finalized releases; 128 bits (32 hex characters) | Small, dependency-free BSD-2-Clause library; can be compiled as a C source or used header-only | Best balance for a persisted, non-security ID |
| **FNV-1a-128** | Deterministic byte-wise output; 128 bits | Can be implemented in-tree with no dependency | Smallest dependency footprint, but weaker diffusion and less attractive as a persisted database key |
| **XXH3-64 / FNV-64** | 64 bits (16 hex characters) | None for FNV; same small library for XXH3 | Too small for a large accumulated registry without explicit collision detection |
| **`std::hash` / oneTBB default hash** | Not required to be stable across executions | C++ standard library / oneTBB | Do not use for persisted IDs |

The xxHash project documents identical results across platforms and stable
outputs for finalized algorithms, recommends XXH3-128 when 128 bits are
needed, and explicitly states that xxHash is not cryptographic. Its project
has no external library dependencies and uses the BSD-2-Clause license
([xxHash README](https://github.com/Cyan4973/xxHash/blob/v0.8.4/README.md),
[xxHash specification](https://github.com/Cyan4973/xxHash/blob/v0.8.4/doc/xxhash_spec.md),
[license](https://github.com/Cyan4973/xxHash/blob/v0.8.4/LICENSE)).
The upstream header is relatively large (about 280 KB), so vendoring the
entire header is a trade-off rather than a tiny implementation detail.

FNV-1a is a very small byte-wise algorithm with published constants and test
vectors, but its own specification warns that it is not suitable for
cryptographic use and describes weaknesses in its diffusion properties
([IETF FNV draft, sections 2, 5, and 7](https://www.ietf.org/archive/id/draft-eastlake-fnv-21.txt)).
The cited document is an expired Internet-Draft, not a standards-track
specification.

## Collision scale

For uniformly distributed `b`-bit outputs, the approximate birthday-bound
collision probability after `n` distinct values is `n² / 2^(b+1)`.
This gives approximately:

| Output width | 1 million IDs | 1 billion IDs |
|---|---:|---:|
| 64 bits | 2.7 × 10⁻⁸ | 2.7% |
| 128 bits | 1.5 × 10⁻²⁷ | 1.5 × 10⁻²¹ |

These are estimates, not guarantees; the assumption is that outputs are
uniformly distributed. Since the current SQLite insertion path can silently
ignore a colliding insert, collision handling should compare the stored blob
with the incoming serialized parameter set and report a mismatch rather than
silently accepting a collision.

## Recommendation

Use **XXH3-128** over the exact serialized byte range and encode its canonical
128-bit result as fixed-width lowercase hexadecimal. This avoids OpenSSL and any
security-oriented package while providing a documented, portable,
deterministic 128-bit hash. Add known-answer tests for representative
parameter-set byte strings, including an embedded NUL case.

If avoiding all third-party code is more important than hash quality, use
FNV-1a-128 in-tree and document its non-cryptographic, weaker diffusion
properties. Do not use `std::hash` for this persisted identifier.

Use the 32-character width consistently in the `ParameterSetID` string
constructor and compact serialization, including any size threshold.
