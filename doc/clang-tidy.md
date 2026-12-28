# Clang-Tidy Configuration for `fhicl4`

## Overview

`fhicl4` uses `clang-tidy` to enforce C++ Core Guidelines and modern C++23 practices.
The configuration in [`.clang-tidy`](../.clang-tidy) and [`fhiclcpp4/test/.clang-tidy`](../fhiclcpp4/test/.clang-tidy) is aligned with the configuration used by `Framework-R-D/phlex`, with only the project-specific adaptations documented below.

`WarningsAsErrors` is currently empty (`''`) so that new and modified code can be checked locally with diff-scoped gating while existing baseline diagnostics are remediated incrementally.

## Enabled Check Families

The root [`.clang-tidy`](../.clang-tidy) enables the same check families and sub-check exclusions as `phlex`:

- `bugprone-*` (excluding `easily-swappable-parameters` and `exception-escape`)
- `cert-*`
- `clang-analyzer-*`
- `concurrency-*`
- `cppcoreguidelines-*` (excluding `avoid-magic-numbers`, `avoid-c-arrays`, selected `pro-bounds-*` checks, `macro-usage`, and `non-private-member-variables-in-classes`)
- `misc-*` (excluding `non-private-member-variables-in-classes` and `no-recursion`)
- `modernize-*` (excluding `use-trailing-return-type` and `use-nodiscard`)
- `performance-*`
- `portability-*` (excluding `template-virtual-member-function`)
- `readability-*` (excluding `function-cognitive-complexity`, `identifier-length`, `implicit-bool-conversion`, `magic-numbers`, `named-parameter`, and `uppercase-literal-suffix`)

[`fhiclcpp4/test/.clang-tidy`](../fhiclcpp4/test/.clang-tidy) inherits the parent configuration and disables Catch2 macro noise (`misc-use-anonymous-namespace`, `bugprone-throwing-static-initialization`, `cert-err58-cpp`, `readability-function-size`, and `clang-analyzer-optin.core.EnumCastOutOfRange`), matching `phlex/test/.clang-tidy`.

## Header Guards

`llvm-header-guard` is disabled in `.clang-tidy` in favor of [`scripts/fix_header_guards.py`](../scripts/fix_header_guards.py), which enforces `UPPER_CASE` path-derived `#ifndef` / `#define` / `#endif // ...` guards (for example, `FHICLCPP4_PARAMETERSET_H` for `fhiclcpp4/ParameterSet.h`):

```bash
# Verify header guards
python3 scripts/fix_header_guards.py --check --root . fhiclcpp4 tools

# Fix header guards in place
python3 scripts/fix_header_guards.py --root . fhiclcpp4 tools
```

## Justified Differences from `phlex`

Every difference from `phlex`'s configuration corresponds to a concrete architectural, build, or public-interface difference in `fhicl4`:

1. **`HeaderFilterRegex: '.*/(fhiclcpp4|tools)/.*\.h$'`**
   `fhicl4` headers live under `fhiclcpp4/` and `tools/` and use `.h` exclusively.
2. **`ExcludeHeaderFilterRegex: '.*\.tab\.h$'`**
   Bison generates `fhicl_parser.tab.h` inside `<build>/.../fhiclcpp4/fhicl_parser.tab.h`, which is on the include path so internal parser sources can include it. Excluding `*.tab.h` prevents `clang-tidy` from reporting diagnostics in generated Bison skeleton code.
3. **Test override path (`fhiclcpp4/test/.clang-tidy`) and omitted component overrides**
   Tests live under `fhiclcpp4/test/` rather than a top-level `test/` directory. `phlex`'s overrides for `tbb::flow` (`phlex/core/`), ROOT storage (`form/root_storage/`), and CPython C-API bindings (`plugins/python/src/`) are omitted because `fhicl4` contains none of those components (`oneTBB` is test-only in `fhicl4`).
4. **Omitted `performance-unnecessary-value-param.AllowedTypes`**
   `phlex` allowlists `data_cell_cursor;handle`, which are `phlex`-specific types absent from `fhicl4`.
5. **`misc-include-cleaner.IgnoreHeaders`**
   Retains `__[^/]+/.*`, `bits/.*`, and `boost/program_options/.*`; drops `phlex`-only Python and `Boost.Mp11` entries; and adds `boost/algorithm/string/.*` because Boost's `<boost/algorithm/string.hpp>` umbrella header does not export its subheaders via IWYU pragmas.
6. **`readability-identifier-naming` `*IgnoredRegexp` patterns**
   `fhicl4` keeps `phlex`'s `lower_case` rules for namespaces, functions, variables, parameters, constants, typedefs, and `_`-suffixed private/protected/constant members, and `UPPER_CASE` for macros, while adding targeted `IgnoredRegexp` patterns for:
   - `CamelCase` classes, structs, enums, and type aliases (`^[A-Z][A-Za-z0-9]*$` and `^[A-Z][A-Za-z0-9]*(_t)?$`), preserving public `fhiclcpp4` types (`ParameterSet`, `Atom`, `Sequence`, `Table`, `Tuple`, `Quantity`, `NullaryConfigPredicate_t`, `Protection`, `Name`, `Comment`, `KeysToIgnore`) and typed-configuration `Config` structs;
   - `UPPER_CASE` enum constants (`^[A-Z][A-Z0-9_]*$`), preserving `Protection` and `extended_value` enumerators; and
   - the 9 preserved public `camelBack` member functions (`hasValue`, `hasEmpty`, `categoryCode`, `returnCode`, `codeToString`, `putEmptySequence`, `putEmptyTable`, `putNil`, `get_PSet`).

## Toolchain Version Requirements

- **Without `mp-units` (`-DFHICL4_ENABLE_MP_UNITS=OFF`)**: `clang-tidy` 22 or newer works cleanly.
- **With `mp-units` (`-DFHICL4_ENABLE_MP_UNITS=ON`)**: `clang-tidy` **23 or newer** is required. Clang 22 fails to satisfy C++23 structural NTTP constraints in `mp-units` 2.5.0 (`scaled_unit<unit_magnitude<...>>`), producing frontend errors during analysis.

## Local Usage

### CMake Integration Details

- Top-level [`CMakeLists.txt`](../CMakeLists.txt) enables `CMAKE_EXPORT_COMPILE_COMMANDS` by default.
- [`fhiclcpp4/CMakeLists.txt`](../fhiclcpp4/CMakeLists.txt) sets `EXPORT_COMPILE_COMMANDS OFF` on the secondary static archive target `fhiclcpp4S` when `fhiclcpp4` (shared) is also present, avoiding duplicate per-TU analysis, and sets `SKIP_LINTING ON` on generated Flex/Bison sources for CMake 3.27+ build-time `CMAKE_CXX_CLANG_TIDY` runs.
- `cet_test(... COMPILE_ONLY ...)` negative compilation tests configure in isolated CTest subprojects at test runtime and are automatically absent from `compile_commands.json`.

### Running `scripts/tidy.sh` (Recommended)

[`scripts/tidy.sh`](../scripts/tidy.sh) runs `run-clang-tidy` against either an MPD project or a standalone build directory. If `run-clang-tidy` and `clang-tidy` are not on `PATH`, pass `--clang-tidy-dir DIR` or set `CLANG_TIDY_DIR`.

```bash
# MPD workspace: check lines modified on the current branch
bash srcs/fhicl4/scripts/tidy.sh --project <mpd-project-name> --diff-only

# MPD workspace with an explicit LLVM bin directory: check a single translation unit
bash srcs/fhicl4/scripts/tidy.sh --project <mpd-project-name> \
  --clang-tidy-dir /path/to/llvm/bin -- fhiclcpp4/ParameterSet.cc

# MPD workspace: scan all translation units
bash srcs/fhicl4/scripts/tidy.sh --project <mpd-project-name> --all-tus

# Standalone build: configure with the clang-tidy preset and scan all translation units
cmake -S . --preset clang-tidy -G Ninja -B build-clang-tidy
bash scripts/tidy.sh --build-dir build-clang-tidy --all-tus
```

### Summarizing Findings by Check Name

[`scripts/clang_tidy_check_summary.py`](../scripts/clang_tidy_check_summary.py) produces a deduplicated Markdown checklist from either a `clang-tidy` text log (using only the Python standard library) or an `-export-fixes` YAML file (when `PyYAML` is installed):

```bash
bash scripts/tidy.sh --build-dir build-clang-tidy --all-tus > build-clang-tidy/tidy.log || true
python3 scripts/clang_tidy_check_summary.py build-clang-tidy/tidy.log --links -o summary.md
```

### Build-Time Checks

To run `clang-tidy` automatically during compilation on a standalone build:

```bash
cmake -S . -B build -G Ninja -DCMAKE_CXX_CLANG_TIDY='clang-tidy'
cmake --build build
```
