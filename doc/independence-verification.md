# Package independence verification

The standalone CMake build and Spack package are the supported build paths;
MPD uses the same dependencies for local development. The legacy `for_UPS`
preset and `ups/` files are not part of this contract or shipped by these paths.
Their old cetmodules and TBB declarations are not evidence for either Spack
variant. Reviving or removing that legacy path is not part of this audit.

## Public changes

- Recompile and relink for the `fhicl4` namespace, the `fhiclcpp4/` include
  prefix, and the `fhiclcpp4` CMake package and targets. See
  [migration to version 4](goals-and-design.md#migration-to-version-4).
- Use `fhicl4::exception` and `fhicl4::lookup_policy` instead of the former
  external types. A policy used across documents retains first-file state until
  explicitly reset. Typed table construction now restores enclosing state
  after failure.
- Use `fhiclcpp4/parse.h` rather than `parse_bison.h`. Flex/Bison is the sole
  parser; snippet mode is gone, `table_t` uses `std::map`, and
  `parse_value_string` returns the exact unconsumed suffix. Require it to be
  empty when parsing a whole value is necessary.
- IDs are 32-character lowercase XXH3-128 hex, not legacy 40-character IDs.
  The in-memory registry rejects unequal canonical content under a shared ID.
  SQLite loading, staging and export are gone; `decompose_parameterset` and
  `decompose_fhicl` still return records and IDs without storing them.
- `fhicl-get`, `fhicl-dump`, and `fhicl-expand` still ship with their command
  names and completions. `fhicl-dump` reports the selected lookup policy by
  name. `fhicl-expand` expands includes; it is not a syntax validator.
  `fhicl-write-db` was removed with SQLite persistence. The standalone schema
  printing API remains; the framework plugin entry point does not.

## Replay

From the migration workspace root, run the clean build, install, consumer and
CTest checks. `--linux` uses the workspace's configured Linux build host:

```sh
JOBS=12 bash .scratch/fhicl4-independence/verify.sh full
JOBS=12 bash .scratch/fhicl4-independence/verify.sh full --linux
JOBS=12 bash .scratch/fhicl4-independence/verify.sh mpd --clean
```

Use the evidence paths printed by the verifier. For each standalone evidence
directory, audit both `off`/`install-off` and `on`/`install-on`. Use absolute
paths for work outside the workspace; the audit creates a new output directory
and refuses to overwrite an existing one. For example, from the workspace root
with `RUN` set to the printed local standalone directory:

```sh
bash srcs/fhicl4/cmake/audit-independence.sh "$RUN/on" "$RUN/audit-on" "$RUN/install-on"
bash srcs/fhicl4/cmake/audit-independence.sh "$RUN/off" "$RUN/audit-off" "$RUN/install-off"
```

Run the same script with `bash` on the Linux host against its evidence paths.
For MPD, use `build` as the build directory. Stage the install with
`DESTDIR=/absolute/new/stage cmake --install build`: MPD can assign absolute
package destinations that `--prefix` does not override. Pass the staged FHiCL
prefix printed by that install to the audit. With no prefix argument the
script audits generated metadata only. It requires Ninja, CTest, `file`,
`nm`, and either `otool` and a C++ compiler (macOS) or `ldd` (Linux). Do not
substitute an install from another build. It records the CTest inventory but
does not replace a full test run. Inspect `generated-audit.log`, linker output,
and the unfiltered `*.trace` files. On macOS an incidental system image must
also occur in the control and be absent from non-system link tables.

The workspace's ticket 18 evidence records the reusable Spack recipe audit,
both concrete graphs, the development install and the checksummed archive
install. Compare the package nodes separately from clean CMake configuration:
`+tests` adds Catch2 and oneTBB; `~tests` has neither. The concrete cetmodules
version was `4.02.01`; the recipe and MPD require 4 or later, not that patch.

## Dependency report

Ticket 19 validated product revision `7b251a937d3eead96b0b5d44162b84140f3977c0`.
The audit and this document do not alter the product build. The workspace spec
records the saved output paths and Spack recipe and MPD revisions.

| Phase | Verified result |
| --- | --- |
| Source and configuration | One reentrant Flex scanner and one Bison parser serve the public document and value APIs. No active Spirit/Qi or retired framework/persistence edge. Historical and migration references are listed separately in `document-references.log`. |
| Compile and build | C++23 with AppleClang 21.0.0.21000401 and GCC 14.3.0, optimized with `-O3`. Installed cetmodules, Flex, Bison, Boost and xxHash cover the product build. Catch2 and oneTBB enter only tests-enabled trees. |
| Export and install | Installed consumers for both standalone variants load all three documented targets with Catch2 and TBB discovery disabled. The static target carries a link-only xxHash dependency. Installed includes, including detail headers, expose no generated parser, xxHash or oneTBB types. The parser driver in the source bundle is not a public header. |
| Link and load | All installed native binaries and static archives were inspected. The three installed CLIs load without loader path overrides. The concurrency tests link oneTBB; the product does not. Linux has no SQLite loader entry. macOS lists system SQLite/PoirotSQLite images in both the product traces and a trivial C++ control; none is required by the product or the non-system images it loads. |

Standalone macOS and Linux, clean macOS MPD and the macOS Spack development
build each passed all 208 tests at `ctest -j 12`. The standalone tests-off
inventories were empty as expected; the Spack archive fixture was built and
installed with testing disabled. No tests were disabled or skipped in the
tests-enabled runs.

## Test inventory

The [language specification](language-specification.md) is the canonical
language reference. `parse_document_test`, `parse_value_string_test`, and the
44 pass/fail document fixtures cover tokenization, canonical forms, document
structure, references, splices, includes and diagnostics. `binding_conformance_test`
covers assignment, erase and protection semantics. The indexed-dot fixture
uses `g[0]. h`, reflecting the documented Flex/Bison spacing rule.

| Coverage | Registered test |
| --- | --- |
| Failed construction, enclosing state recovery, and oneTBB isolation | `tables_in_parallel_t` |
| Constructed and parsed queries, missing and out-of-range keys, conversions and multiple indices | `parameter_set_key_query_test` |
| First-file policy reuse and reset, nested include locations, excerpts and caret | `parse_document_test`, `fhicl-cli-test` |
| Binding and parent protection, nil versus absence, erase and prolog replacement | `binding_conformance_test`, `parse_document_test` |
| Canonical records and IDs for flat, nested, and sequence-of-table inputs | `DatabaseSupport_t` |
| XXH3-128 known answers and forced collision rejection in insertion paths | `ParameterSet_t`, `ParameterSetRegistryCollision_t` |
| In-memory and cold-start registry | `ParameterSetRegistry_t`, `ParameterSetRegistryColdStart_t` |

The named baseline had 207 registrations. Six retirements and seven additions
give 208, including 97 compile-only checks. The removed registrations are:

| Retired | Disposition |
| --- | --- |
| `failer` | `failer_test` asserts a parse error on neutral malformed FHiCL. |
| `parse_shimmeddocument_test` | Snippet semantics retired. Normal parsing remains in `intermediate_table_t`, `parse_document_test`, and `dotted_names`. |
| `table_t_snippet_iterator_t` | Snippet-only registration retired. `table_t_iterator_t` retains normal coverage. |
| `bad_map_shim` | Custom map constraint retired. `table_t_iterator_t` covers ordering and duplicate insertion. |
| `WriteSQLiteDB_t`, `fhicl-write-db-test` | SQLite write and SQL checks retired. Decomposition remains covered by `DatabaseSupport_t`. |

The other additions are `exception_t`, `fhicl-cli-test`,
`parameter_set_key_query_test`, `binding_conformance_test`,
`ParameterSetRegistryColdStart_t`, and `ParameterSetRegistryCollision_t`.
SQL import and export cases within `ParameterSetRegistry_t` were replaced by
in-memory insertion, lookup, and nested serialization cases. The old
`boost_test_print_pset.h` was a helper, not a removed test. The retained shell
regressions are `fhicl-expand_test.sh`, `fhicl-expand_test_path.sh`, and
`issue_0923_t.sh`.
