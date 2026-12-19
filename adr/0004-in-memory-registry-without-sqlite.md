# Keep ParameterSetRegistry in-memory without SQLite

`ParameterSetRegistry` is an in-memory, collision-checking store owned by `fhicl-cpp`, and SQLite support (including `importFrom`, `exportTo`, `stageIn`, `parse_file_and_fill_db`, and `fhicl-write-db`) is retired.
Runtime lookup only needs exact-key lookup, deduplication, collision verification, and bulk collection transfer—none of which require SQL—while long-term file persistence must target ROOT RNTuple and HDF5 directly as separate adapters in a later milestone.
Keeping runtime lookup separate from file persistence avoids maintaining a third persistence format alongside the mandatory ROOT and HDF5 outputs; see the [SQLite alternatives analysis](../doc/alternatives-to-the-use-of-sqlite-for-this-purpose.md) for the full evaluation.

## Considered Options

- **Retain SQLite:** Mature, serverless, and public domain, but used only as a hash-to-blob cache behind an SQL shell and adds a third persistence format alongside ROOT and HDF5.
- **Other embedded key-value stores (LMDB, LevelDB, RocksDB, Berkeley DB):** Avoid a separate server, but still add a third format without removing the need for ROOT and HDF5 adapters (and Berkeley DB adds AGPLv3/commercial licensing constraints).
- **Server databases (Redis, MongoDB):** Rejected outright because requiring a separate server process violates the library contract.
