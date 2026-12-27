# Isolate optional `mp-units` integration behind `fhiclcpp4::mp_units`

Typed physical-quantity support in `fhicl4` will use `mp-units` (`>= 2.5.0`) as an optional, header-only C++23 dependency isolated behind a dedicated `fhiclcpp4::mp_units` target.
The library is licensed under the MIT License, which is compatible with `fhicl4` distribution, and will always be configured with `MP_UNITS_API_CONTRACTS=NONE` so neither `gsl-lite` nor `ms-gsl` is required.

For text formatting, the default standalone configuration uses C++23 `<format>` (`MP_UNITS_API_STD_FORMAT=1`), giving `fhiclcpp4::mp_units` zero additional third-party dependencies.
Because some downstream projects standardize on `fmt`, builders and packagers may alternatively select `fmt` formatting (`MP_UNITS_API_STD_FORMAT=0`).
Mixed configurations are disallowed: both CMake (by validating `fhicl4`'s selected formatting option against `mp-units::core`'s exported `INTERFACE_COMPILE_DEFINITIONS` at configure time and failing fast on mismatch) and the Spack recipe (by matching the `fhicl4` and `mp-units` formatting variants in the dependency constraint) must ensure that `fhicl4` and `mp-units` are built with the same formatting backend.

Core `fhiclcpp4::fhiclcpp4` and `fhiclcpp4::types` (as well as `fhiclcpp4::tools`) will never expose, include, or depend on `mp-units` or `fmt`—neither in public headers nor in private sources or link interfaces.
Instead, core `fhiclcpp4` owns `unit_system` and a `value_codec<T>` customization seam so `fhiclcpp4::mp_units` layers `Quantity<U, Rep>` and catalog construction on top without imposing compile-time or deployment overhead on non-unit consumers.

## Considered Options

- **Require `mp-units` directly inside `fhiclcpp4::fhiclcpp4` and `fhiclcpp4::types`:**
  Rejected because every consumer would have to install `mp-units` and pay C++23 template compilation costs even when using only unitless configurations.
- **Hardcode `std::format` only (`MP_UNITS_API_STD_FORMAT=1`) with no `fmt` option:**
  Rejected because downstream ecosystems standardized on `fmt` cannot pass `mp-units` quantities directly to `fmt::format` unless `mp-units` is built with `MP_UNITS_API_STD_FORMAT=0`, and enforcing a consistent formatting choice across `fhicl4` and `mp-units` in CMake and Spack is straightforward.
- **Allow mixed `fhicl4` / `mp-units` formatting configurations:**
  Rejected because overriding `MP_UNITS_API_STD_FORMAT` against an installed `mp-units::core` target risks macro redefinition errors, missing `fmt::fmt` links, and divergent `std::formatter` vs. `fmt::formatter` expectations.
- **Implement a custom in-tree C++23 dimensional-analysis library:**
  Rejected because `mp-units` (`>= 2.5.0`) already provides ISQ/SI/HEP systems, `is_kind` specialized physics kinds, rational exponents, and compile-time scale checks aligned with the C++ standardization direction.
- **Use `Boost.Units`:**
  Rejected because its C++03 template design lacks C++23 NTTP unit symbols, `is_kind` quantity specifications, and `std::format` / `fmt` integration.

## Consequences

- Consumers who do not enable or request `fhiclcpp4::mp_units` continue to configure, build, and link `fhiclcpp4::fhiclcpp4`, `fhiclcpp4::types`, and `fhiclcpp4::tools` with zero `mp-units`, `fmt`, or `gsl-lite` dependencies.
- Build and packaging configurations that enable `fhiclcpp4::mp_units` require `mp-units >= 2.5.0` with `MP_UNITS_API_CONTRACTS=NONE`, default to `MP_UNITS_API_STD_FORMAT=1` (`<format>`), optionally permit `MP_UNITS_API_STD_FORMAT=0` (`fmt`), and reject mixed `<format>`/`fmt` combinations at CMake configure and Spack concretization time.
- All `mp-units` headers, types, formatting backend choices, and C++23 template diagnostics stay confined to `fhiclcpp4::mp_units` and downstream unit-aware code.
