# fhicl-cpp Goals and Design

## Purpose

`fhicl-cpp` is the C++ implementation package for the FHiCL configuration
language. It provides the complete package surface needed to consume FHiCL:

- parsing and resolving hierarchical configuration documents;
- representing and manipulating parameter sets;
- typed configuration declaration, validation, and retrieval;
- generating deterministic parameter-set identifiers;
- storing and retrieving parameter sets in registries;
- shipping and supporting the `fhicl-dump`, `fhicl-expand`, and `fhicl-get`
  command-line tools.

The parser, data model, typed configuration facilities, registry, and tools
are one product. The package is not merely a parser library, and it is not a
build-time utility layer owned by another art-suite package.

## Package independence

`fhicl-cpp` is an independently buildable and independently usable package.
It must not depend, directly or transitively for its own operation, on
`cetlib`, `cetlib-except`, or `hep-concurrency`.

That absence is absolute across every phase:

- configuration and dependency discovery;
- compilation, including installed public headers;
- linking, including exported CMake target interfaces;
- installation and package metadata; and
- execution and dynamic library loading.

No optional mode, test-only path, compatibility shim, or fallback may
reintroduce those package edges. Diagnostics and installed interfaces must
not name them.

Types, algorithms, exception machinery, file lookup, include processing,
and test concurrency formerly supplied by those packages
must instead be owned by `fhicl-cpp`, supplied by the C++ standard library,
or supplied by an explicitly approved focused external dependency.

## Allowed dependencies

Dependencies are a public architectural decision, not incidental
implementation details. The intended external dependency classes are:

- C++23 and the C++ standard library;
- CMake for project configuration and export;
- `cetmodules` 4 or newer for the established CMake build and test
  conventions;
- Flex and Bison for generated scanner and parser sources;
- Boost components used outside Boost.Spirit, including
  Boost.Program_options;
- oneTBB for concurrent task execution;
- xxHash for deterministic `ParameterSetID` generation; and
- Catch2 3 for tests.

Ninja is a supported build generator and tool, not a required implementation
detail of the installed package.

Approved dependencies do not make their types part of the public
interface by default. Public interfaces should use `fhicl`-owned and
standard-library types. xxHash structures, oneTBB task types, Boost
implementation types, and generated Flex/Bison types remain
implementation details unless a documented integration deliberately makes
one public.

Adding a new dependency requires an explicit design decision that evaluates
its role, deployment impact, public-interface visibility, license, and
ability to remain behind a package seam. A security-oriented library is not
an intended dependency for `ParameterSetID`; the identifier is a
content-addressing mechanism, not an authentication mechanism.

## Language and parser authority

Flex and Bison are the sole parser implementation. The public parser
interface is `fhicl4::parse_document`; Boost.Spirit/Qi and a parallel
alternate parser interface do not belong in the package.

The Flex/Bison parser's current accepted behavior is the compatibility
baseline during the refactor. Replacing parser machinery must not change
accepted FHiCL documents, include behavior, evaluation behavior, or the
information carried by errors. Diagnostic formatting may change when the
information content remains available.

The canonical [FHiCL language specification](language-specification.md) lives
with `fhicl-cpp`, beside the parser and its conformance tests. Historical and
external FHiCL-language documents are evidence to reconcile, not a second
independent authority. The following differences are resolved deliberately
rather than left to drift:

- prolog spelling and placement;
- nil spelling and canonical representation;
- table separators and override forms;
- allowed string and name forms;
- supported comment forms;
- number and complex-number categories;
- erase, table, ID, sequence, include, and reference directives; and
- binding modifiers and protection semantics.

For each disagreement, the project preserves current behavior first,
records the intended language rule, updates the canonical specification,
and adds or adjusts a conformance test. An intentional language change is a
separate, reviewable decision. Parser/document inconsistencies are never
resolved implicitly through an unreviewed grammar edit.

## Core modules and their interfaces

### ParameterSet

`ParameterSet` is the primary in-memory representation of one resolved
FHiCL configuration. Its interface supports typed lookup, key presence and
shape queries, mutation, identifier access, and normal and compact
serialization.

The implementation owns its evaluation and serialization rules. Replacements
for former dependency-provided helpers must not become public prerequisites
for using this interface.

### File lookup and document inclusion

FHiCL document loading is a deep module: its small caller interface accepts
a document source and lookup policy, while its implementation handles
search paths, nested includes, recursive expansion, cycle detection, source
locations, and file/open/read errors.

The current lookup policies remain supported. File and include behavior
belongs to `fhicl-cpp`; callers do not need a sibling package's filepath or
includer types.

### Typed configuration

The typed configuration interface includes atoms, sequences, tables, tuples,
optional forms, delegated parameters, table fragments, validation, and
allowed-configuration reporting.

These interfaces define configuration semantics independently of parser
implementation and registry storage. They remain a supported reason to use
the package, rather than merely a convenience layered on the parser.

### Exceptions and diagnostics

`fhicl4::exception` is owned by `fhicl-cpp`. FHiCL error categories and
relevant error information remain stable enough for callers to distinguish
configuration, parse, lookup, type, protection, database, and SQL failures.

Exception interfaces may undergo a targeted break to remove dependency types,
but behavior and useful error information must remain. Error text should
describe the FHiCL problem, not reveal the implementation's former package
dependencies.

### ParameterSetID

`ParameterSetID` is a deterministic, content-derived identifier for a
serialized `ParameterSet`. It is not a secret, signature, or security token.

The identifier uses XXH3-128 over the exact canonical serialized byte range.
The digest has a fixed 32-character lowercase hexadecimal representation.

The registry must compare content when a generated ID already exists. If the
same ID maps to different serialized data, the package reports a collision
instead of silently accepting the first or last value.

### ParameterSet registry

The registry is a package-owned, in-memory module that stores and retrieves
parameter sets by `ParameterSetID`. It preserves exact content and nested
references, accepts repeated insertion of equal content, and rejects an ID
associated with different content.

FHiCL no longer uses SQLite or ships a persistence adapter.
`ParameterSetRegistry::importFrom`, `exportTo`, and `stageIn`, and the free
function `parse_file_and_fill_db` have been removed. The file and in-memory
decomposition functions remain in `fhiclcpp4/DatabaseSupport.h` and produce
compact records and their IDs independently of persistence. Recompile and
relink clients against the matching headers and libraries. Native ROOT RNTuple
and HDF5 adapters are deferred to a separate milestone. The
[persistence analysis](alternatives-to-the-use-of-sqlite-for-this-purpose.md)
explains why runtime lookup and file persistence should be separate.

## Command-line tools

`fhicl-dump`, `fhicl-expand`, and `fhicl-get` are supported package
deliverables. `fhicl-write-db` is tied to SQLite and is retired with it.
The supported tools' functional behavior is part of the package contract
and is exercised by tests. Diagnostic and presentation formatting
need not be byte-for-byte stable unless a documented output contract or
golden test explicitly establishes it.

The tools use the same owned parser, model, registry, and include-resolution
modules as library callers. They must not establish a separate path to
removed or hidden dependencies.

## Public interface and compatibility

Installed non-`detail` headers and documented CMake targets are the public
interface. The package preserves existing behavior and unaffected public
interfaces.

Targeted public source interface breaks are permitted to adopt the
versioned C++ and package identities, or where they are necessary to remove a
dependency-exposed type, adopt the specified
`ParameterSetID` format, or retire SQLite-backed interfaces and framework
plugin integration. The approved parser storage change below is also an
exception.
Such breaks must be explicit and tested at affected use sites.

Migration checkpoints do not guarantee binary compatibility. Consumers may
need to recompile and relink against matching headers and libraries. Document
when a checkpoint requires that rebuild.

Flex/Bison now implements the existing `fhiclcpp4/parse.h` entry points.
Callers of the retired `fhiclcpp4/parse_bison.h` must include `parse.h` and use
`fhicl4::parse_document` or `fhicl4::parse_value_string` instead of the
`fhicl4::bison` variants, then recompile and relink. `parse_value_string`
parses one value and returns the exact unparsed suffix; callers requiring
complete input must check that suffix.

`extended_value::table_t` now uses `std::map<std::string, extended_value>`.
Use the `table_t` alias and standard iterators instead of `shims::map` and
its custom iterator members. Prefix `++` returns the advanced iterator, not
the previous element. The snippet-mode switch and storage headers are gone.
Normal FHiCL tables still traverse unique keys in sorted order. Recompile
and relink against matching headers and libraries, since the table type
stored in `std::any` has changed.

`@nil` values now use a private out-of-band tag rather than a nine-NUL-byte
`std::string` (see [ADR 0005](../adr/0005-out-of-band-nil-representation.md)).
`extended_value::to_string()` formats `NIL` as `@nil`, and
`extended_value::operator atom_t()` throws `std::bad_any_cast` on `NIL`
values. Recompile and relink against matching headers and libraries, since
the nil type stored in `std::any` and the return type of
`fhicl4::detail::encode(std::nullptr_t)` have changed.

Typed configuration construction restores enclosing names and pending
members when a constructor throws. Public declarations and FHiCL syntax are
unchanged. Recompile and relink clients built against the previous typed
headers: their inline constructors can reference the removed name registry.

The pre-C++17 out-parameter accessors (`bool ParameterSet::get_if_present(...,
T&)`, `bool OptionalDelegatedParameter::get_if_present(T&)`, and
`bool Optional*::operator()(T&)`) and the deprecated `make_ParameterSet` free
functions (`fhiclcpp4/make_ParameterSet.h`) have been removed. Use the
`std::optional<T>` accessors and `ParameterSet::make` instead, and recompile
and relink consumers against matching headers and libraries.

### Migration to version 4

The version 4 interface intentionally breaks source and binary compatibility:
replace the C++ namespace `fhicl` with `fhicl4`, the `fhiclcpp/` include
prefix with `fhiclcpp4/`, and `find_package(fhiclcpp CONFIG REQUIRED)` with
`find_package(fhiclcpp4 CONFIG REQUIRED)`. Replace `fhiclcpp::fhiclcpp`,
`fhiclcpp::types`, and `fhiclcpp::tools` with
`fhiclcpp4::fhiclcpp4`, `fhiclcpp4::types`, and `fhiclcpp4::tools` as
needed. No compatibility namespace, old include prefix, or old CMake targets
are provided. See the [language specification](language-specification.md) for
the accepted syntax and [independence verification](independence-verification.md)
for the migration and verification details.

Framework plugin registration has no replacement in FHiCL. Remove includes of
`types/AllowedConfigurationMacro.h`, uses of
`FHICL_PROVIDE_ALLOWED_CONFIGURATION`, and links to
`art_plugin_support::plugin_config_macros` or `art_plugin_support::support_macros`
that were only needed for FHiCL. The `allowed_configuration` plugin entry point
and the `PluginSupport` export are no longer provided. Standalone typed
configuration, schema printing and key search remain available through
`fhiclcpp4::types`. The unrelated `Testing` export is unchanged.

Installed `detail` headers are not a stable compatibility promise. The parser
driver and generated Flex/Bison headers are not installed as include headers.
The source bundle is not part of the public include interface.

## Build, test, and packaging contract

A standalone CMake build is the primary project contract. The top-level
project configures and builds `fhicl-cpp` directly without requiring sibling
source checkouts.

Spack is the authoritative package and dependency workflow. The
`fhicl-cpp` Spack recipe is reusable for releases and local development,
declares all direct dependencies and variants, and supports optional tests.
It requires `cetmodules` 4 or newer from Spack; it does not fetch
`cetmodules` with `FetchContent` and does not require one exact version.

MPD is an optional development workspace convenience. `fhicl-cpp` must not
require MPD-specific source layout, scripts, or generated files to build.

The project requires C++23. The suite includes Catch2, compile-only checks and
shell regressions. Concurrency tests use
oneTBB tasks to exercise overlapping operations; they do not manually
schedule threads and do not require an exact all-tasks-start-simultaneously
barrier.

The test suite verifies:

- the full accepted FHiCL language and evaluation behavior;
- file lookup, includes, recursion, cycle detection, and source errors;
- parser diagnostics and remaining error information;
- typed configuration validation and access;
- serialization, identifiers, and collision detection;
- in-memory registry behavior and command-line tool behavior; and
- the absence of forbidden package references in source, exported CMake
  interfaces, linked artifacts, and runtime loading.

## Non-goals

The project does not aim to:

- preserve Boost.Spirit or a dual-parser compatibility layer;
- preserve public exposure of sibling-package or implementation-library
  types;
- make MPD a runtime or build prerequisite;
- guarantee byte-stable diagnostic formatting where information content is
  preserved; or
- hide accidental parser/document disagreement behind one mutable
  implementation without updating the specification and tests.
