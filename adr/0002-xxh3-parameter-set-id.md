# Use XXH3-128 for ParameterSetID

`ParameterSetID` will use deterministic, non-cryptographic XXH3-128 over the exact serialized parameter-set bytes.
C++23 does not guarantee that `std::hash` outputs are stable across executions, while a security-focused hash dependency is unnecessary for this identifier.
IDs have a canonical 32-character lowercase hexadecimal spelling, and the registry must detect collisions rather than silently ignore them.
See the [ParameterSetID alternatives analysis](../doc/parameter-set-id-alternatives.md) for collision estimates and full trade-offs.

## Considered Options

- **SHA-1 / OpenSSL:** Preserved historical 40-hex IDs, but brought in a security-oriented dependency for a non-cryptographic content-addressing key (and the legacy path truncated at embedded NUL bytes via `c_str()`).
- **`std::hash` / oneTBB default hash:** No external dependency, but not guaranteed stable across runs, platforms, or library versions.
- **64-bit hashes (XXH3-64, FNV-64):** Shorter keys, but birthday-bound collision risk rises quickly in large accumulated registries (~2.7% at 1 billion IDs).
- **In-tree FNV-1a-128:** Avoids any third-party dependency, but has weaker diffusion properties than XXH3-128.
