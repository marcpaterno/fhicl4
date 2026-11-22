# fhicl-cpp

This context defines FHiCL configuration data and the identifiers used to store and share it.

## Configuration model

**FHiCL document**:
Configuration text that defines a parameter set and may compose other
documents through includes.

**ParameterSet**:
A structured collection of named values used to configure a program.

**ParameterSetID**:
A deterministic, content-derived identifier associated with a `ParameterSet`,
used to refer to it in serialized data and registries.

**ParameterSet registry**:
A collection of parameter sets indexed by their `ParameterSetID`, used to store and retrieve configurations.

**FHiCL language specification**:
The canonical description of FHiCL syntax, evaluation rules, canonical forms,
and diagnostics, maintained with the implementation and its conformance tests.

**Lookup policy**:
A rule that defines whether and how a referenced document path is searched
when a FHiCL document is loaded.

**Typed configuration**:
The declarations and values that validate a `ParameterSet` against a C++
configuration shape and expose its values as typed program data.
