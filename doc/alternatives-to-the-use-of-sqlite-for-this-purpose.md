# Alternatives to SQLite for ParameterSet Storage

## Executive Summary

For the long-term requirements, the recommended architecture is **a fully in-memory
fhicl-owned registry with two persistence adapters: one for ROOT RNTuple and
one for HDF5**. ROOT and HDF5 are mandatory output formats, so introducing
another database engine would create a third representation without replacing
either required serializer. A storage-neutral, content-addressed node format
allows the same canonical bytes and identifiers to be verified and reproduced
by both adapters. [1](#source-1) The independence milestone delivers the
in-memory registry first. Both file adapters are deferred; SQLite may be
used in intermediate implementation steps only if it simplifies the transition.

The strongest reason not to normalize ParameterSets directly into a
third-party database is that the actual hot operations are exact-key lookup,
deduplication, collision verification, nested lookup, and bulk collection
import/export. They do not require joins, a query planner, SQL, or a server.
SQLite was usable for this role, but the evidence suggests it was not a
particularly natural fit: it is being used as a hash-to-blob table and
backing cache rather than as a relational database. [3](#source-3)
[4](#source-4)

Server-dependent options are immediately excluded. Redis and MongoDB both
require separate server processes. Redis Community Edition 7.4.x-7.8.x has no
OSI-approved license option, but Redis 8 and later offer AGPLv3. MongoDB's server
is licensed under SSPL. [5](#source-5) Of the serverless alternatives, LMDB is
the best technical fallback if an on-disk map later becomes necessary, SQLite
is the safest embedded single-file fallback, and LevelDB/RocksDB add storage machinery and
background-compaction formats without solving ROOT/HDF5 portability.
Berkeley DB is not recommended: an embedded build covered by its AGPLv3
option could not ship under Apache-2.0 alone, and Oracle's commercial option
falls outside the no-paid-license requirement. It also adds administration.
[6](#source-6) [8](#source-8)

The recommended design should treat mutation as **creation of a new
content-addressed version**, using path copying and structural sharing. At a
common depth of 5-10, this is efficient: only the changed path is rebuilt,
while unchanged nested subtrees are shared. Reads of an immutable snapshot
then need no global registry lock. Persistence is snapshot-oriented: export
the reachable DAG, topologically ordered, to both ROOT and HDF5.

## Assumptions and Scope

This report assumes:

1. ROOT RNTuple and HDF5 are both long-term requirements; neither can
   substitute for the other. Neither adapter is required for the independence
   milestone.
2. A separate server process is unacceptable.
3. The implementation must remain C++ and must not require a Python, Java,
   JavaScript, Go, or other runtime dependency.
4. ParameterSets are frequently read and nested, occasionally modified, and
   usually treated as stable configuration values once created.
5. The collection size is expected to fit comfortably in memory. If future
   measurements show that it does not, the same canonical record model still
   permits an embedded on-disk index.
6. Persisted parameter-set identifiers are content derived and collision
   checked.

This is a design investigation, not a benchmark. Performance observations
about asymptotic cost are architectural inferences and should be confirmed on
representative FHiCL data before implementation.

The architecture recommendation is this report's synthesis of the stated
requirements and candidate trade-offs, not a benchmark result.

## Current Workload and Why SQLite Is Questionable

The current registry is conceptually a content-addressed object graph, not a
relational model:

- a `ParameterSet` is a mutable C++ value;
- nested tables are represented by `ParameterSetID` rather than embedded
  directly in the parent;
- nested table bodies live in a process-global registry;
- reads descend through nested IDs and fetch child records from the registry;
- the registry uses a single `ParameterSets(ID, PSetBlob)` table in a private
  in-memory SQLite database and imports from and exports to caller-supplied
  databases;
- the registry performs point lookup, iteration, idempotent merge, and bulk
  transfer, not relational queries; and
- current duplicate-ID behavior uses ignore-on-conflict semantics rather than
  checking that equal IDs really contain equal bytes. [3](#source-3)

This matters because an in-memory map already provides the fundamental
operation. SQLite is not currently enabling SQL semantics; it is duplicating
an unordered map behind an SQL shell. The largest expected costs are also
outside SQLite:

- hashing a fully expanded serialization at each level;
- descending through a path while repeatedly copying child `ParameterSet`
  values;
- copying `std::any` and sequence values;
- registry-global locking; and
- parsing compact text back into C++ values. [3](#source-3)

Replacing SQLite alone would therefore not remove the dominant costs and
could preserve an awkward architecture. The higher-value redesign is to make
the in-memory registry the runtime system and make ROOT/HDF5 persistence a
separate concern.

## Decision Criteria

| Criterion | Weight | Reason |
|---|---:|---|
| No separate server | Mandatory | A server cannot be deployed as part of the library contract. |
| C++ integration only | Mandatory | No additional language runtime is permitted. |
| Apache-2.0 distribution of fhicl-cpp | Mandatory | Dependencies must permit the intended distribution without a paid license or copyleft terms that would apply to fhicl-cpp itself. Third-party components retain their own licenses. |
| ROOT RNTuple support | Mandatory | ROOT data must contain its parameter sets. |
| HDF5 support | Mandatory | HDF5 data must contain its parameter sets. |
| Deep nesting, usually 5-10 levels | High | Must not force excessive recursion, copying, or flatten/rebuild cost. |
| Occasional mutation | High | Creating a modified configuration must remain inexpensive. |
| Content-addressed identity | High | Same content must deduplicate and unequal collisions must be detected. |
| Efficient collection read/write | High | Registries are transferred as collections, not one row at a time. |
| Schema evolution | High | Long-lived scientific-data files require explicit versioning. |
| Ad-hoc SQL/querying | Low | No present production requirement has demonstrated need for it. |

No evaluated database can itself satisfy both native ROOT and native HDF5
persistence. A database chosen as the registry would still require two
adapters. That makes a third persistence engine valuable only if it supplies
an independent capability such as multi-process access, crash-safe
incremental updates, datasets exceeding memory, or important query support.
Those capabilities are not in the stated requirements.

## Hard-Constraint Comparison

ROOT RNTuple and HDF5 are requirements for the complete architecture, not for
the registry engine. Any fallback engine would sit behind the registry and
would still require both persistence adapters.

| Candidate | Serverless | C/C++ API | License and distribution fit | ROOT/HDF5 benefit | Overall |
|---|---:|---:|---:|---|---|
| In-memory + ROOT/HDF5 adapters | Yes | Yes | HDF5: BSD-style; ROOT: LGPL-2.1-or-later, packaging conditions apply | Direct; two peer adapters | **Recommended** |
| SQLite | Yes | C API | Public domain | No; adds a third format | **Fallback** |
| LMDB | Yes | C API | OpenLDAP Public License | No; adds a third format | **Best fallback on-disk map** |
| LevelDB | Yes | C++ | BSD-3-Clause | No; adds a third format | Viable but little advantage |
| RocksDB | Yes | C++/C | Apache-2.0 option | No; adds a third format | Technically possible, excessive |
| Berkeley DB 6.x/18.x | Yes | C/C++ | AGPLv3 for a covered combined work, or separate commercial terms | No; adds a third format | **Not recommended** |
| Redis | No | Network client only | Redis 8+ server offers AGPLv3; hiredis client is BSD-3-Clause | Requires service and export layer | **Eliminated** |
| MongoDB | No | Driver; server is separate | Community server: SSPL; C and C++ drivers: Apache-2.0 | Requires service and export layer | **Eliminated** |

SQLite, LMDB, LevelDB, and RocksDB under its Apache-2.0 option remain viable on
licensing grounds, subject to any applicable third-party license and notice
requirements. The HDF5 library has a BSD-style license. ROOT's LGPL permits
linking under other terms subject to its conditions; verify the selected ROOT
components and how they are linked and bundled, including any required
notices, source availability, and ability to replace or relink the library.
[4](#source-4) [7](#source-7)

## Candidate Reviews

### Fully in-memory registry plus ROOT and HDF5

This is the only option that avoids creating an unnecessary third persistence
format.

Recommended characteristics:

- one storage-neutral value and identity specification;
- a content-addressed DAG rather than recursively duplicating nested tables;
- immutable internal nodes;
- a hash map or sharded hash map from `ParameterSetID` to a shared node;
- occasional updates implemented by path copying;
- structural sharing for unchanged subtrees;
- atomic publication of a complete root collection to readers;
- snapshot export to either persistence backend; and
- full content comparison on an ID collision.

The complexity of an update is approximately proportional to the depth and
the modified nodes, rather than the size of every unchanged descendant.
Changing a leaf rebuilds that leaf and each ancestor up to the root, while
sharing unchanged branches. In contrast, a conventional mutable tree may be
cheap to edit in place but has complicated thread safety, stale cached IDs,
and persistence-consistency problems.

The main costs are:

- the fhicl-cpp project must define its own canonical encoding and versioning;
- memory must hold the reachable collection during normal operation; and
- old versions or unused path copies need a deliberate retention policy or
  compaction.

These costs are acceptable when the collection fits in memory and most values
are long-lived.

### SQLite

**Status:** credible fallback, not the preferred core design.

SQLite is a mature embedded C library, public-domain software, single-file
when WAL/journal sidecars are not active, and transactional. A
`WITHOUT ROWID` table containing a binary digest as primary key and serialized
bytes as the value is a reasonable implementation of a key/value store.
[4](#source-4)

Advantages:

- no server;
- public-domain licensing;
- transactions, with durability and crash recovery for file-backed databases;
- mature multi-process access to file-backed databases;
- useful CLI and diagnostic tools;
- bounded exact-key lookup and iteration; and
- simple, stable deployment.

Disadvantages:

- it adds a third persistence path alongside ROOT and HDF5;
- the current use does not benefit from SQL, joins, or normalization;
- a recursive object model would become awkward if normalized into many
  tables;
- direct nested-content queries require a second representation such as
  JSON;
- update, backup, and consistency logic must coordinate with both mandatory
  output formats; and
- a SQLite database cannot be queried while embedded only as an opaque blob
  in ROOT or HDF5.

Verdict: retain SQLite only if later requirements add durable incremental
writes, cross-process access, datasets larger than memory, or useful
relational indexing.

### LMDB

**Status:** best serverless third-party database fallback if an on-disk
content-addressed map becomes necessary.

LMDB is an embedded C library with a permissive OpenLDAP license, ordered
key/value B-tree storage, memory mapping, transactions, and copy-on-write
crash recovery. It is technically attractive because most parameter sets are
immutable and reads by hash are dominant. Zero-copy access is also attractive
for a persistent read cache. [7](#source-7) [10](#source-10)

Limitations:

- it still adds a third file representation;
- LMDB stores an environment/directory rather than a single portable object;
- mutation of a large value can copy or rewrite pages;
- the mapping API and lifecycle must remain an explicit C/C++ integration
  layer; and
- ROOT/HDF5 serializers remain mandatory.

Verdict: use LMDB as a future optional cache or for collections that cannot
fit in memory, not as the format of record.

### LevelDB

**Status:** technically valid, but weakly differentiated.

LevelDB is embedded, C++, BSD-3-Clause licensed, and suitable for
write-once/read-many key/value data. It also has limited maintenance and uses
an LSM-tree with a collection of sorted-table and log files rather than one
portable document. [7](#source-7) [11](#source-11)

Its benefits are primarily batch throughput and sequential writes. The
ParameterSet workload is small-record, content-addressed, mostly random
point-lookup with bulk snapshot operations. LMDB, SQLite, or an in-memory map
are all easier fits. LevelDB does not help with ROOT/HDF5 mapping.

### RocksDB

**Status:** capable and excessive.

RocksDB is actively maintained and permits its Apache-2.0 licensing option.
It provides embedded LSM-tree storage, column families, WALs, transactions, and
compaction. It requires substantially more operational and tuning surface than
needed for an in-process map of compact configuration records. [7](#source-7)
[12](#source-12)

The extra machinery has value when workloads need huge volumes, sustained
concurrent writes, large batch ingestion, or many separate key namespaces.
Nothing in the ParameterSet requirements justifies that complexity.

### Berkeley DB

**Status:** not recommended.

Berkeley DB technically has embedded C and C++ key/value APIs, B-tree and
hash access, cursors, transactions, and no server. However:

- Oracle offers AGPLv3 and separate commercial terms. AGPLv3 permits
  redistribution, but requires a covered combined work to be distributed under
  AGPLv3, not Apache-2.0 alone. This is why Berkeley DB is not a fit for the
  proposed embedded distribution, not because redistribution is prohibited;
- older permissive-era claims require careful version and license verification;
- a transactional environment commonly has database, log, lock, and region
  files rather than one clean portable file; and
- current maintenance and release activity are weak relative to SQLite and
  RocksDB. [6](#source-6) [8](#source-8)

It provides no important capability for this workload that LMDB or SQLite
does not provide more safely.

### Redis

**Status:** rejected because it requires a separate server.

Redis is a standalone network server; a client library does not make it
embedded. Redis 8.0 and later are offered under RSALv2, SSPLv1, or AGPLv3;
Redis 7.4-7.8 are RSALv2 or SSPLv1, while 7.2 and earlier remain BSD. AGPLv3
is OSI-approved and governs the server if selected, not an independent client
merely because it communicates with the server. For example, the hiredis C
client is BSD-3-Clause. [5](#source-5)

Requiring a Redis service for configuration objects would add:

- process lifecycle and availability;
- host networking or sockets;
- operational authentication and recovery;
- persistence configuration; and
- a third canonical data format.

None is necessary for a per-process registry.

### MongoDB

**Status:** rejected because it requires a separate server.

The MongoDB Community Server is licensed under SSPL. The separate MongoDB C
and C++ drivers are Apache-2.0; the server license is not the client license.
MongoDB can store nested documents naturally,
but that feature is irrelevant if FHiCL objects must be serialized into ROOT
and HDF5 anyway. The service, distribution, driver, and runtime dependencies
make it a worse fit than either an in-memory map or an embedded store.
[5](#source-5)

## Is SQL Needed?

SQL is not needed for the core semantics:

| Operation | SQL required? | Better primitive |
|---|---:|---|
| `put(id, bytes)` | No | Hash map or B-tree insertion |
| `get(id)` | No | Exact-key lookup |
| Verify equal/different collision | No | Byte comparison on equal ID |
| Iterate/export a collection | No | Ordered or unordered iteration |
| Resolve a nested path | No | Hash/path lookup over child references |
| Reachability and export | No | DAG walk |
| Deduplicate records | No | Content-addressed IDs |
| Find all reverse references to an ID | Maybe | In-memory reverse index or edge table |
| Search values by arbitrary key/content | Maybe | Derived index or scan |
| Ad-hoc joins and provenance reports | Yes, if required | SQL or another query engine |

SQLite's useful extension point is a **derived query index**, not the source
of truth. For example, if users later require:

- "which saved events used this ParameterSet ID?"
- "find parameter sets where path X has value Y";
- reverse references from a child to all parents; or
- provenance/schema-version reports across millions of records,

then SQL can be useful. The query layer should be populated from canonical
records and be rebuildable. It should not redefine the content identity or
compete with ROOT/HDF5 for authoritative storage. [4](#source-4)

SQL would also become useful if a crash-safe incremental datastore or a
multi-process writer were required. Neither condition is currently stated.

## Recommended In-Memory Model

### Canonical DAG

Represent every scalar, sequence, and table node using a canonical encoding.
Children are named by `ParameterSetID`, creating an acyclic content-addressed
graph.

```text
                       Root ID
                          |
                     Table node
                     /  |  \
                    /   |   \
                 ID A  ID B  ID C
                  |     |     |
                scalar  seq  table
                         |    /  \
                       ID D  ID E
```

Every persisted node is:

```text
digest | format-version | kind | canonical payload
```

The canonical payload encodes:

- child IDs and sorted key/child pairs for tables;
- element order and child IDs for sequences;
- normalized scalar kinds and byte representations; and
- exact little-endian lengths rather than native memory layout.

IDs are computed from these bytes. A child-first topological order permits a
reader to verify and intern every dependency before its parent.

### Mutation

Treat mutations as creating a new DAG version:

1. Locate the path to the modified node.
2. Replace the changed leaf or table entry.
3. Compute a new canonical node at the leaf.
4. Intern it after collision comparison.
5. Rebuild and intern each ancestor on the path.
6. Atomically publish the new root ID.

The previous root remains usable and internally consistent. A root collection
can hold both old and new versions until explicit garbage collection or
compaction. This is convenient for snapshots, reproducibility, and concurrent
readers.

### Concurrency

Immutable nodes permit lock-free reads once loaded. Writers can:

- shard the ID map for interning;
- hold a shard lock only while checking/inserting one node; and
- publish root collections with an atomic shared-pointer snapshot.

This avoids a single recursive mutex around every nested read.

### Alternative in-memory shapes

| Shape | Advantages | Disadvantages |
|---|---|---|
| Tree of directly owned values | Simple initial API | Duplicate content; whole-subtree copies; IDs easily stale |
| Merkle DAG with shared nodes | Structural sharing, cheap path copy, natural IDs | Requires ID indirection and retention policy |
| Flat arena with integer handles | Compact, cache friendly | Needs generations, index, GC; identity still must be a content ID |
| K/V blob map | Simplest persistence parity | Deserialize/reconstruct on hot access unless cached |

The recommended runtime is a **Merkle DAG stored in an arena or shared-node
registry**. The persisted representation is **K/V canonical blob rows**. This
is not a contradiction: the blob is the stable interchange representation;
the registry may decode and cache richer native nodes.

## ROOT RNTuple Mapping

RNTuple is a good peer adapter for storing one canonical record per entry. It
is a poor replacement for a mutable registry because data is append/fill
oriented rather than update-by-key oriented and lookup is by entry index, not
digest. [1](#source-1) [13](#source-13)

A practical RNTuple schema is:

```text
fhicl_records
  id      : std::array<uint8_t, 16>
  kind    : uint8
  payload : std::vector<uint8_t>

fhicl_meta
  format_version
  digest_algorithm
  canonical_encoding_version
  record_count
```

Both RNTuples can be stored in the same ROOT file.

At runtime:

1. sequentially read all record entries;
2. rebuild an in-memory `id -> entry-index` lookup map;
3. verify each digest against the payload;
4. intern children before parents; and
5. reject unknown required format features.

RNTuple natively supports records, vectors, maps, variants, optionals, strings,
and byte-like column types through its field model. `std::any` is not an
appropriate persisted type because it is type-erased and has no stable
dictionary-backed representation. [1](#source-1)

Recursive ParameterSet-native structures are also unnecessarily risky because
the ROOT schema then exposes application C++ recursion and dictionary
details. The canonical blob remains robust across schema evolution, and ROOT
still stores it efficiently as columns and compressed pages.

RNTuple persistence should be treated as immutable segments:

- fill and commit clusters;
- do not try to update an existing record;
- append a newer segment or rewrite the RNTuple for a compacted snapshot;
- use an explicit root/index record for the active root collection; and
- optionally add a typed query projection without changing the canonical blob
  source of identity. [1](#source-1) [13](#source-13)

## HDF5 Mapping

HDF5 should store the same canonical record bytes, not recursively recreate a
new object schema through groups. A flat, chunked layout avoids HDF5
variable-length-data concerns and makes validation straightforward.

Recommended group:

```text
/ParameterSets/
    attributes: format_version, digest_algorithm, canonical_version
    index: compound, chunked, extendible
        digest[16] LE bytes
        kind       uint8 LE
        offset     uint64 LE
        length     uint64 LE
    bytes: chunked, extendible uint8 array
```

Each record occupies `bytes[offset:length]`, and the index row points to it.
The schema supports:

- sequential bulk reads/writes;
- one index load to build `id -> (offset,length)`;
- compression per chunks;
- append by growing `bytes` and `index`;
- explicit little-endian storage; and
- no recursive-group traversal just to load deep data. [14](#source-14)

As with RNTuple, updates are implemented as new records/roots, not in-place
mutation. A collection snapshot can be atomically produced by writing a
temporary HDF5 file and renaming it into place.

The fhicl-cpp record version is independent of the HDF5 container format.
Set explicit writer bounds with `H5Pset_libver_bounds` for the HDF5 format
the adapter targets rather than relying on the installed library defaults.
[14](#source-14)

The C API is the most portable basis for this adapter because the C++ wrapper
does not add required functionality. HDF5 calls should be serialized at the
adapter's file boundary unless the installed build's thread-safety guarantees
are explicitly verified. [14](#source-14)

## One Canonical Format, Two Peer Adapters

The decisive point is format parity:

```text
                    canonical record model
                   (ID, kind, version, bytes)
                       /             \
                      /               \
          ROOT RNTuple adapter    HDF5 adapter
             one entry/node       index + byte store
                       \             /
                        \           /
                 in-memory ID -> Node registry
```

Both adapters must pass the same conformance suite:

1. Write identical records to ROOT and HDF5.
2. Compare ID and canonical byte sets.
3. Recompute every digest.
4. Verify every referenced child exists.
5. Load through either adapter into the same registry.
6. Round-trip ROOT -> canonical collection -> HDF5 and reverse.
7. Test duplicate equal content as idempotent success.
8. Test duplicate ID/different bytes as hard collision failure.
9. Test malformed lengths, missing children, truncation, version mismatch,
   and unknown required feature flags.
10. Test shared subgraphs, wide tables, deep depth 5-10, mutations, Unicode,
    infinities, NaN canonicalization, signed zero, embedded NUL, and large
    strings.

Neither adapter should silently re-encode a loaded canonical record. The
stored bytes are the identity input.

## ROOT and HDF5 Are Not an Either/Or

The in-memory design does not select ROOT instead of HDF5. It places both
behind the same small storage interface, conceptually:

```cpp
class RegistryStore {
public:
  virtual bool contains(ParameterSetID const&) const = 0;
  virtual RecordView get(ParameterSetID const&) const = 0;
  virtual void put(ParameterSetID const&, RecordBytes) = 0;
  virtual void flush() = 0;
};
```

Concrete adapters are:

- an in-memory C++ registry adapter;
- an RNTuple import/export adapter; and
- an HDF5 import/export adapter.

Only the in-memory adapter is necessary for ordinary runtime lookup. ROOT and
HDF5 perform collection-level load/save. A file opened from one format can be
converted to the other because both exchange the same canonical records.

## ParameterSetID and Collision Requirements

The content-addressed model places a strict requirement on ID generation:

- hash exact canonical bytes, not a C-string prefix;
- include embedded NUL and final-byte information in the length;
- use fixed-width 128-bit binary storage internally;
- expose a fixed 32-character lowercase hexadecimal spelling;
- identify the digest algorithm and canonical-encoding version; and
- on an ID hit, compare full canonical bytes before accepting the record.
  [15](#source-15)

A XXH3-128 digest is not a proof of content equality. It is a compact lookup
key. The registry and file readers provide the proof by comparing bytes on
equal-digest insertion or lookup.

## Recommended Decision

### Adopt

1. A fhicl-owned in-memory content-addressed DAG registry.
2. Immutable internal nodes and path-copy mutation.
3. One versioned canonical record encoding.
4. XXH3-128 or another explicitly versioned digest plus exact byte collision
   checking.
5. A ROOT RNTuple persistence adapter.
6. An HDF5 persistence adapter.
7. Portable, backend-neutral conformance and corruption tests.

### Do not adopt

1. Redis or MongoDB: both require a separate server.
2. RocksDB or LevelDB as the primary store: third-format complexity without
   an outstanding requirement.
3. Berkeley DB: licensing, administration, and maintenance concern.
4. A normalized SQL representation for nested ParameterSets: high reassembly
   cost and duplicated schema.
5. Native recursive ROOT/HDF5 domain objects as the identity format: tighter
   coupling to library schemas and less parity between backends.

### Reconsider only if requirements change

1. SQLite if durable incremental updates or multi-process access later become
   hard requirements.
2. LMDB if a collection no longer fits in memory and read-optimized embedded
   K/V persistence is required.

Neither fallback is a deliverable. If one is needed in the future, it is a
cache or transient index populated from canonical records, not the ROOT/HDF5
format.

## Migration Strategy

### Independence milestone

1. **Establish collision-aware in-memory registry behavior.** Verify exact
   content comparison, nested lookups, deduplication, and overlapping access.
2. **Remove SQLite from the package.** Keep it in intermediate steps only if
   doing so simplifies the transition. Retire the SQLite-specific interfaces
   and tool once the in-memory behavior is covered. Removal does not wait
   for either file adapter.

### Deferred persistence milestone

1. **Specify the canonical record encoding and create golden vectors.**
   Cover version and digest semantics, canonical scalar bytes, table and
   sequence ordering, deep nesting, shared subgraphs, and malformed content.
2. **Build the ROOT and HDF5 adapters.** Use the same canonical bytes and
   metadata in both formats.
3. **Run two-backend parity tests.** Compare identifiers and exact record bytes
   in round trips through both formats.

## Confidence Assessment

### High confidence

- A server process is unsuitable for Redis/MongoDB under the user's hard
  constraints.
- SQLite is currently functioning as a simple key/value backing store, not
  as an effective relational query database.
- ROOT RNTuple and HDF5 must have separate adapters if both are mandatory.
- A common canonical byte representation is the simplest route to parity.
- Content IDs alone do not detect collisions; byte comparison is required.
- Path-copy mutation and immutable nodes are a good match for deep,
  usually-read-only configuration graphs.

### Medium confidence

- RNTuple's exact byte/array C++ field shape across every installed ROOT
  version. This must be checked with a compile-time prototype against the
  project's selected ROOT version.
- The relative performance of canonical blob storage versus a typed columnar
  RNTuple/HDF5 projection. Benchmarking is required.
- Berkeley DB's precise license file and AGPL version in the release selected
  by a downstream distribution. Oracle's public licensing model is clear, but
  the exact release license text should be inspected before any legal
  conclusion.

### Low confidence / not yet measured

- Actual number of ParameterSets, bytes per set, and reachable node count in
  production workloads.
- End-to-end memory pressure at millions of records.
- Whether a flat arena materially improves performance over shared nodes.
- Whether persistence import is sufficiently fast without parallel chunk
  loading.

## Key Sources

<a id="source-1"></a>1. ROOT Project, `root-project/root:tree/ntuple/doc/BinaryFormatSpecification.md`,
especially the field/type mapping, collection, class, version, feature flag,
and column sections. The format version researched was 1.1.0.2.

<a id="source-3"></a>3. Local fhicl-cpp analysis:
`srcs/fhicl-cpp/fhiclcpp/ParameterSetRegistry.h`,
`fhiclcpp/ParameterSetRegistry.cc`,
`fhiclcpp/ParameterSet.h`,
`fhiclcpp/ParameterSet.cc`,
`fhiclcpp/ParameterSetID.h`,
`fhiclcpp/ParameterSetID.cc`,
`fhiclcpp/coding.cc`,
and `fhiclcpp/test/ParameterSetRegistry_t.cc`.

<a id="source-4"></a>4. SQLite,
[Application File Format](https://www.sqlite.org/appfileformat.html),
[WITHOUT ROWID](https://www.sqlite.org/withoutrowid.html),
[When To Use SQLite](https://www.sqlite.org/whentouse.html),
[Limits](https://www.sqlite.org/limits.html), and
[Copyright](https://www.sqlite.org/copyright.html).

<a id="source-5"></a>5. Redis,
[server and client licensing](https://redis.io/legal/licenses/);
MongoDB,
[LICENSE-Community.txt](https://github.com/mongodb/mongo/blob/master/LICENSE-Community.txt)
[Server Side Public License](https://www.mongodb.com/legal/licensing/server-side-public-license),
[C driver license](https://github.com/mongodb/mongo-c-driver/blob/master/COPYING),
and [C++ driver license](https://github.com/mongodb/mongo-cxx-driver/blob/master/LICENSE).

<a id="source-6"></a>6. Oracle,
[Berkeley DB downloads](https://www.oracle.com/database/technologies/related/berkeleydb-downloads.html),
[Berkeley DB licensing](https://www.oracle.com/database/technologies/related/berkeleydb/berkeleydb-licensing.html),
[Berkeley DB open-source license text](https://www.oracle.com/downloads/licenses/berkeleydb-oslicense.html),
and Oracle Berkeley DB 18.1 programmer reference at
`docs.oracle.com/database/bdb181/html/programmer_reference/`.

<a id="source-7"></a>7. License and status verification summary from current project/vendor
sources: Redis `LICENSE.txt`, MongoDB `LICENSE-Community.txt`, Google LevelDB
`LICENSE`, Facebook/Meta RocksDB `LICENSE.Apache` and `README.md`, OpenLDAP LMDB
`libraries/liblmdb/LICENSE`, Oracle Berkeley DB downloads/licensing pages,
SQLite copyright page, [ROOT license](https://root.cern/about/license/), and
[HDF5 library license summary](https://www.hdfgroup.org/solutions/hdf5/).

<a id="source-8"></a>8. Oracle Berkeley DB 18.1 Programmer Reference:
[Selecting an access method](https://docs.oracle.com/database/bdb181/html/programmer_reference/am_conf_select.html),
[Berkeley DB environments](https://docs.oracle.com/database/bdb181/html/programmer_reference/env_region.html),
and
[transactional log management](https://docs.oracle.com/database/bdb181/html/programmer_reference/transapp_logfile.html).

<a id="source-10"></a>10. OpenLDAP Foundation,
[LMDB documentation](http://www.lmdb.tech/doc/) and
[OpenLDAP Public License](https://www.openldap.org/software/release/license.html).

<a id="source-11"></a>11. Google,
[LevelDB repository](https://github.com/google/leveldb),
`LICENSE`, and `doc/impl.md`.

<a id="source-12"></a>12. Meta,
[RocksDB repository](https://github.com/facebook/rocksdb),
`LICENSE.Apache`, `COPYING`, and the
[RocksDB Wiki](https://github.com/facebook/rocksdb/wiki).

<a id="source-13"></a>13. ROOT Project,
[RNTupleWriter API](https://root.cern/doc/v636/classROOT_1_1RNTupleWriter.html)
and `root-project/root:tree/ntuple/inc/ROOT/RNTupleReader.hxx`.

<a id="source-14"></a>14. HDF5 Group,
[Chunking in HDF5](https://support.hdfgroup.org/documentation/hdf5-docs/advanced_topics/chunking_in_hdf5.html);
[`H5Pset_libver_bounds` reference](https://support.hdfgroup.org/documentation/hdf5/latest/group___f_a_p_l.html#gacbe1724e7f70cd17ed687417a1d2a910);
[HDF5 2.0 changelog](https://github.com/HDFGroup/hdf5/blob/2.0.0/release_docs/CHANGELOG.md#fileformat);
local API evidence from HDF5 2.2 headers `H5Dpublic.h`, especially
`H5Dset_extent`, `H5Dwrite_chunk`, and chunked-dataset APIs.

<a id="source-15"></a>15. Local project design source:
[ParameterSetID alternatives](parameter-set-id-alternatives.md) and
[XXH3 ADR](../adr/0002-xxh3-parameter-set-id.md).
