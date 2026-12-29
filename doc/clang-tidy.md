# Clang-Tidy Configuration for `fhicl4`

## Overview

`fhicl4` uses `clang-tidy` to enforce C++ Core Guidelines and modern C++23 practices.
The configuration in [`.clang-tidy`](../.clang-tidy) and [`fhicl4/test/.clang-tidy`](../fhicl4/test/.clang-tidy) is aligned with the configuration used by `Framework-R-D/phlex`, with only the project-specific adaptations documented below.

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

[`fhicl4/test/.clang-tidy`](../fhicl4/test/.clang-tidy) inherits the parent configuration and disables Catch2 macro noise (`misc-use-anonymous-namespace`, `bugprone-throwing-static-initialization`, `cert-err58-cpp`, `readability-function-size`, and `clang-analyzer-optin.core.EnumCastOutOfRange`), matching `phlex/test/.clang-tidy`.

## Header Guards

`llvm-header-guard` is disabled in `.clang-tidy` in favor of [`scripts/fix_header_guards.py`](../scripts/fix_header_guards.py), which enforces `UPPER_CASE` path-derived `#ifndef` / `#define` / `#endif // ...` guards (for example, `FHICL4_PARAMETERSET_H` for `fhicl4/ParameterSet.h`):

```bash
# Verify header guards
python3 scripts/fix_header_guards.py --check --root . fhicl4 tools

# Fix header guards in place
python3 scripts/fix_header_guards.py --root . fhicl4 tools
```

## Justified Differences from `phlex`

Every difference from `phlex`'s configuration corresponds to a concrete architectural, build, or public-interface difference in `fhicl4`:

1. **`HeaderFilterRegex: '.*/(fhicl4|tools)/.*\.h$'`**
   `fhicl4` headers live under `fhicl4/` and `tools/` and use `.h` exclusively.
2. **`ExcludeHeaderFilterRegex: '.*\.tab\.h$'`**
   Bison generates `fhicl_parser.tab.h` inside `<build>/.../fhicl4/fhicl_parser.tab.h`, which is on the include path so internal parser sources can include it. Excluding `*.tab.h` prevents `clang-tidy` from reporting diagnostics in generated Bison skeleton code.
3. **Test override path (`fhicl4/test/.clang-tidy`) and omitted component overrides**
   Tests live under `fhicl4/test/` rather than a top-level `test/` directory. `phlex`'s overrides for `tbb::flow` (`phlex/core/`), ROOT storage (`form/root_storage/`), and CPython C-API bindings (`plugins/python/src/`) are omitted because `fhicl4` contains none of those components (`oneTBB` is test-only in `fhicl4`).
4. **Omitted `performance-unnecessary-value-param.AllowedTypes`**
   `phlex` allowlists `data_cell_cursor;handle`, which are `phlex`-specific types absent from `fhicl4`.
5. **`misc-include-cleaner.IgnoreHeaders`**
   Retains `__[^/]+/.*`, `bits/.*`, and `boost/program_options/.*`; drops `phlex`-only Python and `Boost.Mp11` entries; and adds `boost/algorithm/string/.*` because Boost's `<boost/algorithm/string.hpp>` umbrella header does not export its subheaders via IWYU pragmas.
6. **`readability-identifier-naming` `*IgnoredRegexp` patterns**
   `fhicl4` keeps `phlex`'s `lower_case` rules for namespaces, functions, variables, parameters, constants, typedefs, and `_`-suffixed private/protected/constant members, and `UPPER_CASE` for macros, while adding targeted `IgnoredRegexp` patterns for:
   - `CamelCase` classes, structs, enums, and type aliases (`^[A-Z][A-Za-z0-9]*$` and `^[A-Z][A-Za-z0-9]*(_t)?$`), preserving public `fhicl4` types (`ParameterSet`, `Atom`, `Sequence`, `Table`, `Tuple`, `Quantity`, `NullaryConfigPredicate_t`, `Protection`, `Name`, `Comment`, `KeysToIgnore`) and typed-configuration `Config` structs;
   - `UPPER_CASE` enum constants (`^[A-Z][A-Z0-9_]*$`), preserving `Protection` and `extended_value` enumerators; and
   - the 9 preserved public `camelBack` member functions (`hasValue`, `hasEmpty`, `categoryCode`, `returnCode`, `codeToString`, `putEmptySequence`, `putEmptyTable`, `putNil`, `get_PSet`).

## Toolchain Version Requirements

- **Without `mp-units` (`-DFHICL4_ENABLE_MP_UNITS=OFF`)**: `clang-tidy` 22 or newer works cleanly.
- **With `mp-units` (`-DFHICL4_ENABLE_MP_UNITS=ON`)**: `clang-tidy` **23 or newer** is required. Clang 22 fails to satisfy C++23 structural NTTP constraints in `mp-units` 2.5.0 (`scaled_unit<unit_magnitude<...>>`), producing frontend errors during analysis.

## Local Usage

### CMake Integration Details

- Top-level [`CMakeLists.txt`](../CMakeLists.txt) enables `CMAKE_EXPORT_COMPILE_COMMANDS` by default.
- [`fhicl4/CMakeLists.txt`](../fhicl4/CMakeLists.txt) sets `EXPORT_COMPILE_COMMANDS OFF` on the secondary static archive target `fhicl4S` when `fhicl4` (shared) is also present, avoiding duplicate per-TU analysis, and sets `SKIP_LINTING ON` on generated Flex/Bison sources for CMake 3.27+ build-time `CMAKE_CXX_CLANG_TIDY` runs.
- `cet_test(... COMPILE_ONLY ...)` negative compilation tests configure in isolated CTest subprojects at test runtime and are automatically absent from `compile_commands.json`.

### Running `scripts/tidy.sh` (Recommended)

[`scripts/tidy.sh`](../scripts/tidy.sh) invokes the [Python runner](../scripts/tidy.py) (Python 3.9+, standard library) against either an MPD project or a standalone build directory. If `run-clang-tidy` and `clang-tidy` are not on `PATH`, pass `--clang-tidy-dir DIR` or set `CLANG_TIDY_DIR`. Use `-j N` to limit parallel jobs.

```bash
# From the MPD workspace: check branch changes, including local edits
bash srcs/fhicl4/scripts/tidy.sh --project "$project" --diff-only

# Only uncommitted changes, using the existing compilation database
bash srcs/fhicl4/scripts/tidy.sh --build-dir build --worktree --diff-only

# Choose a comparison branch explicitly
bash srcs/fhicl4/scripts/tidy.sh --build-dir build --base origin/master --diff-only

# MPD workspace with an explicit LLVM bin directory: check a single translation unit
bash srcs/fhicl4/scripts/tidy.sh --project "$project" \
  --clang-tidy-dir /path/to/llvm/bin -- fhicl4/ParameterSet.cc

# MPD workspace: scan all translation units
bash srcs/fhicl4/scripts/tidy.sh --project "$project" --all-tus

# From the source checkout: configure and scan a standalone build
cmake -S . --preset clang-tidy -G Ninja -B build-clang-tidy
bash scripts/tidy.sh --build-dir build-clang-tidy --all-tus
```

Set `project` to the MPD project name before using `--project`. That mode selects the project in MPD. `--build-dir` uses an existing database without changing the selected MPD project.

### Comparison and Coverage

By default the runner compares the **merge base** of the default branch and `HEAD` to the current working tree. This includes committed feature work, staged and unstaged edits, and non-ignored untracked sources and headers. It does not include changes made only on the default branch since the fork.

- Discovery uses locally recorded remote `HEAD` targets (`upstream`, then `origin`, then other remotes). Without one, the runner tries `main`, `master`, then `develop`, checking `upstream`, `origin`, then the local branch for each name. It does not fetch. If no base is available, it fails rather than silently comparing against `HEAD`.
- `--base REF` overrides discovery and uses the merge base with `REF`. `--worktree` is equivalent to `--base HEAD`; do not combine the two options.
- Normally only changed sources with compilation commands are selected. A changed header (including a new or deleted header) expands the scan to all project translation units under `fhicl4/` and `tools/`, just like `--all-tus`. This can be slower. Headers are checked through the units that include them, subject to the configured header filters; unused headers may not be exercised.
- Explicit `-- FILE...` arguments replace change-based selection. Use paths relative to the current directory or the checkout. An explicit header also expands the scan. Explicit files and `--all-tus` do not require Git comparison unless `--diff-only` is set.
- `--diff-only` limits **reported diagnostics**, not the analysis, to added or modified lines. All lines of untracked files count as added. Without it, warnings and errors anywhere in the checkout reported by the selected units fail the run.

The runner prints the comparison ref and commit when applicable, and reports `selected=N analyzed=M` on standard error. `selected` counts distinct matching database paths; `analyzed` counts completed invocations from LLVM's progress output, not warnings. An empty change set reports zero for both without launching LLVM. A nonempty selection with no database matches, any missing explicit source, missing or incomplete progress, and tool failures return nonzero. Automatic selection reports missing database entries but can continue with the remaining matches (for example, negative compilation tests are normally absent). Check the build configuration if expected files are missing.

Run `python3 scripts/test_tidy.py` from the checkout to test selection and diagnostic filtering in disposable Git repositories. The tests use a recording stand-in for `run-clang-tidy` and require neither LLVM nor an MPD installation.

### CI Analysis

CI reuses the standalone **core** compilation database after the build has generated the parser headers. From the checkout, with `run` pointing to the directory containing the `core` verification directory:

```bash
bash scripts/tidy.sh --build-dir "$run/core/build" --clang-tidy-dir /usr/lib/llvm-22/bin \
  --base origin/master --diff-only --core-only --informational --jobs 4
```

- Automatic selection excludes the separate `scripts/consumer/` project. `--core-only` additionally excludes the `fhicl4/mp_units/` and `fhicl4/test/mp_units/` trees and the `fhicl4/test/types/bad_*.cc` negative compile tests. These are checked separately by consumer builds and CTest.
- `--informational` prints warnings and their count without failing the job. Git errors, a missing database, no matches for a nonempty selection, failed tools and incomplete **selected invocations** still fail. A partial match in automatic mode lists the missing paths and proceeds with the matches. Omit the flag for the normal local gate.
- Pull requests use the event's base commit and regular pushes use the previous tip. New branches and forced pushes compare against the default branch when it has a common ancestor other than the current tip; otherwise CI scans all core translation units without diff filtering.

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
