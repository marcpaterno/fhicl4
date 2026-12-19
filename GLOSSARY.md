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

**Language binding**:
A programming-language interface (such as C++ `fhicl-cpp` or a Python
extension) that parses **FHiCL documents** into native parameter sets.
_Avoid_: binding

## Language elements

**Simple name**:
A single ASCII identifier (`[A-Za-z_][A-Za-z_0-9]*`, excluding reserved words)
naming one **binding** or **parameter**; informally *name*.

**Key**:
A dot-and-subscript path of **simple names** and zero-based sequence indices
addressing a **binding** or **parameter** (for example, `t.s[0].entry`).

**Fully qualified key**:
A **key** rooted at top-level document scope.

**Binding**:
A syntactic assignment of a value to a **key** in a **FHiCL document**
(`name: value`), optionally carrying a **binding modifier**; informally *pair*.
_Avoid_: association

**Binding operator**:
The colon (`:`) separating a **key** from its value in a **binding** or erase
**entry**.

**Binding modifier**:
A protection qualifier (`@protect_ignore` or `@protect_error`) placed before the
**binding operator** to control subsequent overrides of that **binding**.

**Entry**:
An item inside a **FHiCL document** body, **prolog**, or **table**: a
**binding**, an `@erase` operation, or a `@table::` **splice**.

**Table**:
A structured `{ ... }` collection of **entries** in a **FHiCL document**.

**Parameter**:
A resolved named value stored in a **ParameterSet**.

**Prolog**:
A `BEGIN_PROLOG ... END_PROLOG` section at the start of a **FHiCL document**
whose **bindings** are available for lookup during parsing but excluded from the
resulting **ParameterSet**.

**Value reference**:
A `@local::` directive that substitutes the current value of a previously bound
**fully qualified key**.

**Splice**:
A `@table::` or `@sequence::` directive that inserts the **entries** of a
**table** or elements of a sequence inline into an enclosing **table**,
document, or sequence.
_Avoid_: reference

**Table-ID reference**:
A `@id::<32 hex digits>` token representing a **table** by its
**ParameterSetID**.

**Include directive**:
A column-1 `#include "<path>"` line that inserts another **FHiCL document**
resolved through a **Lookup policy**.
