# Use XXH3-128 for ParameterSetID

`ParameterSetID` will use deterministic, non-cryptographic XXH3-128 over the exact serialized parameter-set bytes. C++23 does not guarantee that `std::hash` outputs are stable across executions, while a security-focused hash dependency is unnecessary for this identifier. IDs have a canonical 32-character lowercase hexadecimal spelling, and the registry must detect collisions rather than silently ignore them.
