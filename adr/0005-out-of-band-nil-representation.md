# Represent `@nil` out-of-band with a private `detail::nil_t` tag

`@nil` values stored in `std::any` (in both `extended_value` and `ParameterSet`) are represented by an empty tag struct `fhicl4::detail::nil_t` defined privately in `fhiclcpp4/coding.cc`, rather than an in-band 9-NUL-byte string sentinel.
`detail::encode(std::nullptr_t)` returns `std::any` out-of-line from `coding.cc`, and `detail::is_nil(std::any const&)` checks `val.type() == typeid(nil_t)` in the same translation unit.
Keeping both the `std::any` construction and the `typeid` check inside `libfhiclcpp4` prevents cross-DSO `std::type_info` mismatches when downstream libraries compile with `-fvisibility=hidden`, while eliminating implicit conversions, sentinel duplication, and raw NUL bytes in `extended_value::to_string()`.

## Considered Options

- **In-band 9-NUL-byte string sentinel (`std::string(9, '\0')`):**
  Rejected because every `std::string` consumer had to remember to check for the sentinel, `extended_value::to_string()` leaked literal NUL bytes instead of `"@nil"`, and duplicating the magic literal across files caused bugs such as #1.
- **Store `std::nullptr_t` directly in `std::any`:**
  Rejected because `std::nullptr_t` carries C++ implicit conversions outside `std::any` (to pointer types and `bool`) and blurs FHiCL `@nil` with a generic null pointer in diagnostics.
- **Header-defined `detail::nil_t` returned by value from `encode(std::nullptr_t)`:**
  Rejected because header templates (`ParameterSet::put`, `intermediate_table::putNil`) would construct `std::any(nil_t{})` in caller translation units, where `-fvisibility=hidden` can emit a separate `std::type_info` that fails to match `libfhiclcpp4`'s `typeid(nil_t)`.

## Consequences

- `extended_value::to_string()` now returns `"@nil"` for `NIL` values instead of nine NUL bytes, and `extended_value::operator atom_t()` throws `std::bad_any_cast` on `NIL`.
- Serialized `ParameterSet` output (`"@nil"`) and XXH3-128 `ParameterSetID` hashes are unchanged.
- `detail::is_nil(std::any const&)` remains internal (`fhicl4::detail`), consistent with `detail::is_table` and `detail::is_sequence`; external `ParameterSetWalker::atom` overrides can no longer assume every `std::any` holds `ps_atom_t` without failing fast on `@nil`.
