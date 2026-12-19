# Quick Start Guide for FHiCL 4: The **F**ermilab **Hi**erarchical **C**onfiguration **L**anguage

- **Authors:** Walter E. Brown, Chris Green, Kyle Knoepfel, Jim Kowalkowski, Marc Paterno, Ryan Putz (Fermilab/SCD/SSA/SSI, <paterno@fnal.gov>)
- **Revision:** 5

## Introduction

This guide introduces the syntax and semantics of FHiCL 4, the Fermilab Hierarchical Configuration Language[^1], so that users can read and write FHiCL configuration documents comfortably.
It is a practical tutorial; for exhaustive lexical rules, edge cases, canonical forms, and formal syntax, see the [FHiCL language specification](language-specification.md) and the [EBNF grammar](fhicl_grammar.ebnf).
Domain terms used throughout this guide follow [GLOSSARY.md](../GLOSSARY.md).

FHiCL is designed to express, record, and retrieve hierarchical sets of software parameters used to *configure* a program's execution.
A *parameter set* is a structured collection of named values (each a *parameter*) accessible to a program at run time, and a *FHiCL document* is a textual representation of such a parameter set.
Two or more FHiCL documents are *equivalent* if they produce identical parameter sets.

Depending on the programming language used to write the user program, a software subsystem—known as a *language binding* (or *implementation*)—parses a FHiCL document into a native parameter set.
The reference implementation is the C++23 `fhicl-cpp` (`fhiclcpp4`) package, which represents a parameter set as `fhicl4::ParameterSet` and ships the `fhicl-dump`, `fhicl-expand`, and `fhicl-get` command-line tools (see [Command-line tools (`fhicl-cpp`)](#command-line-tools-fhicl-cpp)); other language bindings (such as Python) may expose the same configuration model through native types.

While each language binding defines its own programming interface, any binding allows callers to query a parameter set by key to retrieve its value, and to serialize a parameter set back into an equivalent FHiCL document.

## Documents

### Text

A FHiCL document is a sequence of characters (*i.e.* text), conventionally stored in a file with the `.fcl` suffix, such as `my_config.fcl`.
Any plain-text editor may be used to create or update a FHiCL file.[^2]
In `fhicl-cpp`, names and string contents are restricted to printable ASCII characters (plus literal newlines and tabs inside quoted strings); see the [language specification](language-specification.md#strings) for encoding and line-ending details.

### Bindings and entries

A FHiCL document consists principally of *bindings* (informally, *pairs*), each assigning a value to a key.[^3]
A document may contain as many or as few entries as desired; an empty document is valid and produces an empty parameter set.
In each binding, the *binding operator* (`:`) separates the key from its value.
Document bodies, prologs, and tables may also contain `@erase` entries and `@table::` splices (covered later in this guide).

Commas are **not** used between document-level or table entries: writing `a: 1, b: 2` or `t: { a: 1, b: 2 }` is a syntax error.

### Whitespace

Spaces, tabs, carriage returns, and newlines are *whitespace*.
Whitespace is required wherever two adjacent tokens would otherwise merge—for example, between an unquoted value and the following key:

```fhicl
n:1 pi:3.14159 label:"horizontal axis"
```

Closing delimiters (`"`, `'`, `}`, `]`, `)`) terminate tokens on their own, so whitespace after them is optional.
Additional whitespace may be added freely between tokens for indentation and alignment; the parser ignores it while producing the parameter set.

The following document is equivalent to the single-line document above, using extra whitespace to place each binding on its own line and align the values:

```fhicl
n    : 1
pi   : 3.14159
label: "horizontal axis"
```

## Comments

Document authors often annotate configurations with provenance, section overviews, or descriptions of individual bindings.
FHiCL provides two ways to introduce a single-line comment:

- With a single `#` character,[^4] or
- With two consecutive forward slashes (`//`).[^5]

Either or both styles may be used in any FHiCL document.
The remainder of the line is the comment body, which terminates at the end of the line (or end of input).
FHiCL does **not** have `/* ... */` block comments; multi-line annotations use consecutive line comments.

Neither `#` nor `//` starts a comment inside a quoted string.
Watch one boundary difference between the two markers after an unquoted value: `#` always starts a comment immediately (`word#note` yields `word`), whereas `//` does **not** split an unquoted token (`word//note` is parsed as one unquoted string).
Always put whitespace before `//` when placing a `//` comment after an unquoted value.
Also note that `#include` starting in column 1 is an include directive, not a comment (see [Includes](#includes)); an indented `#include` is a normal `#` comment.

The following document illustrates valid FHiCL comments:

```fhicl
# This is a comment
// This is also a comment
foo : "bar"   # this is a comment "in the margin" ...
foo2: "bar2" // ... and so is this
```

## Names

### Spelling

The spelling rules for FHiCL *simple names* (informally, *names*) match identifier rules in many programming languages:

- Each simple name begins with an ASCII letter (`A`–`Z`, `a`–`z`) or an underscore (`_`).
- It may continue with any number of ASCII letters, underscores, or digits (`0`–`9`), with no embedded punctuation or whitespace.
- Capitalization matters: `X` and `x` are distinct names, as are `Hello`, `HELLO`, and `hello`.
- Reserved words—`true`, `false`, `infinity`, `BEGIN_PROLOG`, and `END_PROLOG`—cannot be used as simple names.

### Name reuse

Consider the following document, noting the reuse of the name `a`:

```fhicl
a: 1
b: 2
a: 3
```

The resulting parameter set contains two parameters: `a` and `b`.
By default (unless a protection modifier applies; see [Binding modifiers and protection](#binding-modifiers-and-protection)), when a later binding reuses an earlier name, the later value *overrides* (supersedes) the earlier one.[^6]
In this example, looking up `a` yields `3`.
[References and splices](#references-and-splices) shows how to reuse previously bound values elsewhere in a document.

## Values

### Classifications

At a high level, every FHiCL value is either *atomic* or *structured*, falling into one of three categories:

- **atom**: A value with no underlying FHiCL structure (boolean, number, complex number, string, or `@nil`).
- **sequence**: An ordered collection of unnamed values enclosed in `[ ... ]`.
- **table**: A collection of entries enclosed in `{ ... }`.[^7]

(A special `@id::` token representing a table by its `ParameterSetID` is introduced in [Table-ID references (`@id::`)](#table-id-references-id).)

We discuss atomic values first, then sequences and tables.

### Atomic values

#### Boolean values

The lowercase, unquoted literals `true` and `false` represent Boolean truth values.[^8]
Different capitalizations or quoted forms—such as `True`, `TRUE`, `"true"`, and `'false'`—are strings, not Booleans.

```fhicl
debug: true
```

#### Numeric values

A decimal FHiCL number can have up to four parts:

- A *sign* part: `+` or `-`, immediately adjacent to the following digits or `infinity` (no intervening whitespace).
- A *whole* part: a non-empty sequence of decimal digits (`0`–`9`).
  Leading zeroes do **not** indicate octal—`010` is decimal `10`—and extraneous leading zeroes are ignored.
- A *fraction* part: a `.` followed by zero or more decimal digits; extraneous trailing zeroes are ignored.
- An *exponent* part: `e` or `E`, optionally followed by `+` or `-`, followed by a non-empty sequence of digits (for example, `E5` or `e-23`).

All parts are optional, provided at least one digit appears in either the whole or the fraction part.

FHiCL also supports non-negative integer literals in hexadecimal (`0x` or `0X` followed by hex digits) and binary (`0b` or `0B` followed by `0` and `1`).
Hexadecimal and binary literals do not accept a leading `+` or `-` sign.

Finally, FHiCL treats the lowercase, unquoted literal `infinity` (with an optional adjacent `+` or `-` sign) as a numeric value, canonicalized as `+infinity` or `-infinity`.
`nan` and `NaN` are not numeric literals; they parse as unquoted strings.

Supported examples include:

```fhicl
i   : 14
t   : .68
pi  : 3.1415926
x   : 1.23e2
y   : -0.45600E+3
z   : -infinity
mask: 0x1a2b
bits: 0b10110
```

A language binding interprets each numeric value according to the target type requested by the program (for example, retrieving `infinity` into a C++ integer type fails with a conversion error).
See the [language specification](language-specification.md#numbers-and-complex-values) for exact canonicalization rules.

#### Complex values

A FHiCL complex value is written as two numeric values—real part first, imaginary part second—separated by a comma and enclosed in parentheses:

```fhicl
c1: (1, 2)
c2: (1.23, -3.1415926)
```

Any numeric literal (including hexadecimal, binary, or `infinity`) is valid for either component, and whitespace or comments are permitted inside the parentheses.

#### String values

A FHiCL string can be double-quoted, single-quoted, or unquoted:

```fhicl
s1: a
s2: ab
s3: string
s4: "string"
s5: 'string'
s6: "hello world"
s7: 'a:b'
```

- In a **double-quoted** string, the escape sequences `\n` (newline), `\t` (tab), `\'` (apostrophe), `\"` (double quote), and `\\` (single backslash) are interpreted; any other escape sequence is an error.
- In a **single-quoted** string, all characters are taken verbatim; backslashes have no special meaning and cannot escape `'`.
- Both quoted forms allow empty strings (`""`, `''`) and literal newlines or tabs, and adjacent quoted strings are **not** concatenated (unlike C or C++).
- **Unquoted** strings are allowed for simple tokens that do not contain whitespace, delimiter punctuation (`,`, `[`, `]`, `{`, `}`, `(`, `)`, `"`, `'`, `#`, `:`), or match another token kind (such as numbers, `true`, `false`, `infinity`, `@nil`, or `@erase`).
  For clarity and safety, quote any string that contains spaces, punctuation, leading digits, or reserved spellings.
  See the [language specification](language-specification.md#strings) for the exact unquoted-token rules.

#### `@nil` value

The lowercase, unquoted literal `@nil` serves as a placeholder value distinct from all other FHiCL values (`nil`, `NIL`, and `"@nil"` are strings).
It is useful when a binding must exist without carrying a concrete value:

```fhicl
a: @nil
```

### Sequence values

A FHiCL sequence is enclosed in `[` and `]` and contains zero or more comma-separated FHiCL values.
Commas are mandatory between elements, and leading, trailing, or doubled commas (`[1,]`, `[,1]`, `[1,,2]`) are syntax errors.
Whitespace before and after each value is optional, so these three sequences are equivalent:

```fhicl
q1: [ 1, 2, 3, 4 ]
q2: [ 1, 2
    , 3, 4
    ]
q3: [
   1,
   2,
   3,
   4
]
```

FHiCL sequences may be *heterogeneous*; that is, elements may belong to different categories:

```fhicl
q4: [ 1, (2, 3.14), "a b", @nil, true ]  # 5 elements
q5: [ ]                                  # 0 elements (empty)
q6: [ [12, 34], 5 ]                      # 2 elements
```

A language binding supports heterogeneity to the extent its host language allows.[^9]

At document or prolog scope, a zero-based unsigned decimal *subscript* (or *index*) can override an individual element or extend a sequence:[^10]

```fhicl
fib   : [ @nil, 1, 1, "", 3, 5 ]  # 6 elements; heterogeneous
fib[0]: 0                         # @nil changed to 0
fib[3]: 2                         # now a homogeneous sequence
fib[6]: 8                         # now 7 elements
fib[8]: 21                        # now 9 elements (fib[7] is @nil)
```

### Table values

A FHiCL table is enclosed in `{` and `}` and contains zero or more entries (bindings, `@erase`, or `@table::` splices), with no commas between entries.
Unlike a document, a table cannot contain a prolog (see [Prologs](#prologs)).
An empty table `{}` is valid.

The following document binds `t` to a table containing three entries:

```fhicl
t: {
   a: 5
   b: 6
   c: { e: 2.718 }
}
```

At document or prolog scope, *member* notation (`.`) can override an entry inside a table, inject a new entry, or implicitly create missing intermediate tables:

```fhicl
t.b  : hi    # b's associated value is overridden with "hi"
t.d  : 3.14  # table now gains a fourth entry
x.y.z: 1     # creates intermediate tables x and x.y
```

Member and subscript notation are **not permitted inside inline `{ ... }` tables**—only simple names may be bound directly inside braces.
For example, this document is invalid:

```fhicl
t2: {
   c: { e: 2.718 }
   c.e : "energy"     # error: qualified keys are forbidden inside { ... }
}
```

Instead, write qualified overrides at document (or prolog) scope, starting from the outermost name:

```fhicl
t2: { c: { e: 2.718 } }
t2.c.e : "energy"     # OK
```

## Names vs. keys

It is helpful to distinguish a *simple name* (informally, *name*) from a *key*.
A simple name is a single identifier, whereas a key may combine simple names with member (`.`) and subscript (`[n]`) notation.
A *fully qualified key* is a key rooted at top-level document scope.
Consider the following document:

```fhicl
t: {
   s: [ {entry  : 1},
        {another: 2} ]
   a: true
}
```

The first table lists the simple names in this document, and the second lists all associated keys (every simple name is also a key, and every key starting with `t` is a fully qualified key):

**Simple names in the document above:**

| Simple name | Value category |
| --- | --- |
| `t` | table |
| `s` | sequence |
| `entry` | atom |
| `another` | atom |
| `a` | atom |

**Keys associated with the document above** (keys beginning with `t` are fully qualified keys):

| Key | Value category |
| --- | --- |
| `t` | table |
| `t.s` | sequence |
| `t.s[0]` | table |
| `t.s[0].entry` | atom |
| `t.s[1]` | table |
| `t.s[1].another` | atom |
| `t.a` | atom |
| `s` | sequence |
| `s[0]` | table |
| `s[0].entry` | atom |
| `s[1]` | table |
| `s[1].another` | atom |
| `entry` | atom |
| `another` | atom |
| `a` | atom |

## References and splices

Documents frequently need two or more bindings to share a value or build upon an earlier table or sequence.
Duplicating literal values creates maintenance hazards because later edits can easily update one copy and miss the other.
FHiCL solves this with *value references* (`@local::`) and *splices* (`@table::`, `@sequence::`).

In all `@local::`, `@table::`, `@sequence::`, and `@id::` directives, **no whitespace is permitted before or after `::`**: write `@local::m`, not `@local:: m` or `@local ::m`.

### Value references (`@local::`)

A *value reference* consists of `@local::` immediately followed by the fully qualified key of a previously bound value:[^11]

```fhicl
m: 1
n: @local::m
```

The following two documents are equivalent:

**Document 1**

```fhicl
a : false
s : [ a, b, c ]
t : { d: e }

a1: @local::a
a2: @local::s[1]
a3: @local::t.d
s1: @local::s
s2: [ @local::s, d ]
t1: @local::t
```

**Document 2**

```fhicl
a : false
s : [ a, b, c ]
t : { d: e }

a1: false
a2: b
a3: e
s1: [ a, b, c ]
s2: [ [a, b, c], d ]
t1: { d: e }
```

When a document is parsed, `@local::` looks up the key among the bindings processed so far and substitutes its value at that point in the parse.
If the referenced key is later overridden in the same document, subsequent references see the new value while earlier references keep the value they already received.

### Splices (`@table::` and `@sequence::`)

#### Table splice (`@table::`)

The `@table::` splice inserts all entries of a referenced table directly into the enclosing table, document body, or prolog.
If a spliced key already exists in the target scope, the spliced entry overrides it (subject to protection).
For example, this document:

```fhicl
t1: {
   a: 1
   b: [2, 3]
}
t2: {
   @table::t1
   c: 4
}
```

produces the same parameter set as:

```fhicl
t1: {
   a: 1
   b: [2, 3]
}
t2: {
   a: 1      # spliced from t1
   b: [2, 3] # spliced from t1
   c: 4
}
```

`@table::` may also appear directly at document level or inside a prolog to splice a table's entries into top-level scope.

#### Sequence splice (`@sequence::`)

Inside `[ ... ]`, `@sequence::` splices the elements of a referenced sequence into the enclosing sequence (splicing an empty sequence inserts zero elements).
This document:

```fhicl
s1: [1, 2, 3]
s2: [ @sequence::s1, 4, 5, 6 ]
```

is equivalent to:

```fhicl
s1: [1, 2, 3]
s2: [1, 2, 3, 4, 5, 6]
```

### Fully qualified keys and completion order

`@local::`, `@table::`, and `@sequence::` always require a *fully qualified key*.
Given:

```fhicl
t1: {
   t2: {
      test: 4
      list: [6, 5, 4]
   }
}

t2: {
   @table::t1.t2
   list: [ @sequence::t1.t2.list, 3, 2, 1 ]
}
a1: @local::t1.t2.list[0]
```

the resulting parameter set is equivalent to:

```fhicl
t1: {
   t2: {
      test: 4
      list: [6, 5, 4]
   }
}
t2: {
   test: 4
   list: [6, 5, 4, 3, 2, 1]
}
a1: 6
```

Notice that `t1` remains in the parameter set unless it is defined in a prolog (see [Prologs](#prologs)).

Crucially, **a fully qualified key cannot be referenced until the outermost binding's definition has finished**.
Therefore, this document is **invalid**:

```fhicl
t1: {
   m1: { setting: 1 }
   m2: { setting: @local::t1.m1.setting }  # error: t1 is not yet complete
}
```

because `@local::t1.m1.setting` is evaluated before the closing `}` of `t1` has been reached.
One workaround is to define a helper binding before `t1`:

```fhicl
global_setting: 1
t1: {
   m1: { setting: @local::global_setting }
   m2: { setting: @local::global_setting }
}
```

However, this leaves the helper parameter `global_setting` in the final parameter set.
To define reusable helpers without polluting the resulting parameter set, use a prolog.

### Table-ID references (`@id::`)

In addition to `@local::`, FHiCL supports a *table-ID reference* of the form `@id::<32 hex digits>`, which represents a table by its deterministic 32-character lowercase hexadecimal XXH3-128 `ParameterSetID` (see [ADR 0002](../adr/0002-xxh3-parameter-set-id.md)).
In `fhicl-cpp`, `@id::` tokens appear primarily in compact serialization and are resolved through the in-memory `ParameterSet` registry; see the [language specification](language-specification.md#references-and-splices) for details.

## Prologs

A FHiCL *prolog* provides bindings (and `@table::` / `@erase` entries) that can be referenced later in the document without appearing in the final parameter set.

A common use is offering named alternatives from which the document body selects one:

```fhicl
BEGIN_PROLOG
  opt1: [0, 1, 2]
  opt2: [10, 11, 12, 13]
END_PROLOG
param: @local::opt1
```

The resulting parameter set is indistinguishable from that produced by:

```fhicl
param: [0, 1, 2]
```

Placement rules for prologs:

- Each prolog starts with `BEGIN_PROLOG` and ends with `END_PROLOG`; empty prologs and prolog-only documents are valid.
- A document may contain multiple prologs sequentially, but prologs cannot be nested.
- Only whitespace, comments, earlier prologs, and `#include` directives that expand to prologs or comments may precede a prolog.
- Once **any** body entry (a binding, an `@erase`, or a top-level `@table::`) appears outside a prolog, no further `BEGIN_PROLOG` section is permitted.

When the document body binds a top-level name that was previously defined in a prolog, the **entire** prolog definition under that top-level name is discarded—even if the body uses a qualified key (such as `a.x: 12`) or if the prolog binding was protected.
Consider:

```fhicl
BEGIN_PROLOG
a: { b: { c: 37 } }
END_PROLOG
a: { x: 12 }
b: @local::a
```

Rebinding `a` outside the prolog replaces the prolog's `a` completely, so the resulting parameter set is equivalent to:

```fhicl
a: { x: 12 }
b: { x: 12 }
```

Similarly, writing `a.x: 12` in the body instead of `a: { x: 12 }` discards the prolog's `a.b` and produces `a: { x: 12 }`.
Conversely, `@erase` in the body targeting a prolog-origin key (`a: @erase` or `a.b: @erase`) is a no-op because prolog entries are already absent from the document body.

## Includes

Larger FHiCL configurations can be assembled from reusable fragments via the `#include` directive.

The directive syntax is strict so it cannot be confused with a `#` comment:

- `#include` must begin in **column 1** (an indented `#include` is treated as a comment).
- Exactly **one space** must separate `#include` from a non-empty double-quoted file path.
- Optional trailing spaces or tabs may follow the closing `"`, but **no trailing comment** is permitted on the same line.

```fhicl
#include "filename1.fcl"
#include "subdir/filename2.fcl"
```

The document loader replaces each `#include` line with the contents of the referenced file before parsing.[^12]
Included files may contain their own `#include` directives.
The same file may be included multiple times sequentially, provided no file includes itself directly or indirectly (cycles are detected using canonical file paths and reported as errors).

Although `#include` may appear at any line, remember that included text is subject to the grammar at the inclusion point—in particular, a file containing `BEGIN_PROLOG` can only be included before any body entry and outside any prolog, table, or sequence.
It is ***strongly*** recommended that included files contain only prologs so readers can see the structure of a top-level document at a glance.

### File lookup in `fhicl-cpp`

In `fhicl-cpp`, file resolution is controlled by a caller-supplied *lookup policy* (`fhicl4::lookup_policy`) rather than an implicit search relative to the including file:

- When a policy searches `FHICL_FILE_PATH` (a colon-separated list of directories, such as `FHICL_FILE_PATH=dir_a:dir_b`), `#include "foo.fcl"` checks `dir_a/foo.fcl` and then `dir_b/foo.fcl` directly—it does **not** search subdirectories recursively.
- The `fhicl-cpp` command-line tools (`fhicl-dump`, `fhicl-expand`, `fhicl-get`) default to the `permissive` policy using `FHICL_FILE_PATH`: the top-level document may be an absolute path, a path relative to the current directory, or found on `FHICL_FILE_PATH`, while all `#include`d files must be resolved via `FHICL_FILE_PATH`.
  Restricting absolute `#include` paths keeps shared configurations portable and reproducible across machines and installations.
- Other policies include `none` (the default for `fhicl4::parse_document(std::string)`, opening paths directly with no search), `nonabsolute` (allowing absolute `#include` paths directly while searching relative ones), `after1`, and `all`.
  Run `fhicl-dump --supported-policies` for the complete list.
- The special path `"-"` reads from standard input without consulting the lookup policy.

## Additional facilities

### `@erase`

Binding a key to `@erase` removes that binding from the enclosing table or top-level scope:

```fhicl
a: {
   b1: "some string"
}
a.b1: @erase
```

Here `b1` is removed and table `a` becomes `{}`.
Erasing a key that does not exist is a no-op (unless blocked by a protected or non-table ancestor).
Erasing an individual sequence element (`s[0]: @erase`) is not supported and reports an error, and `@erase` cannot be combined with a binding modifier.

### Binding modifiers and protection

In addition to the plain binding operator (`:`), a binding may include a *binding modifier*—`@protect_ignore` or `@protect_error`—before the `:`.
Whitespace is required between the key and the modifier (`a @protect_ignore: 1`), and optional before the `:` (`a @protect_ignore : 1` is also valid).

The three protection levels, ordered from lowest to highest, are:

- **None** (`:`): Later bindings to the same key override the value.
- **Ignore** (`@protect_ignore`): Subsequent attempts to override or erase the protected binding are silently ignored.
  This is useful when an outer configuration locks a preferred value so later overrides from a shared fragment have no effect.
- **Error** (`@protect_error`): Any subsequent attempt to override or erase the protected binding is a parse error.
  This is useful for safety-critical parameters (such as geometry or calibration identifiers) where an accidental override should fail loudly.

#### Binding-scoped protection

Protection applies to the **binding** of a name to a value, not to the value itself (see [ADR 0003](../adr/0003-binding-scoped-protection.md)).
When a table or sequence is bound with `@protect_ignore` or `@protect_error`, overriding nested entries *through that protected binding* honors the enclosing binding's protection:

```fhicl
a @protect_ignore: { b: 13 }
a.b: 99    # ignored because binding 'a' is @protect_ignore
```

However, `b`'s own stored protection remains **None** rather than being rewritten to **Ignore**.
Therefore, `a @protect_ignore: { b: 13 }` is **not** equivalent to `a @protect_ignore: { b @protect_ignore: 13 }` if `a` is later copied via `@local::a` or spliced via `@table::a`:

```fhicl
a1 @protect_ignore: { b: 13 }
a2 @protect_ignore: { b @protect_ignore: 13 }

c1: @local::a1
c1.b: 99   # OK: c1 is a new unprotected binding, and b had protection None

c2: @local::a2
c2.b: 99   # ignored: b itself was explicitly bound with @protect_ignore
```

It is an error to declare an explicitly weaker protection on a nested binding than on its enclosing binding:

```fhicl
a @protect_error: { b @protect_ignore: 13 }  # error
```

#### Protection when using `@erase`

Using `@erase` on an unprotected outer binding removes that binding even if it contains protected descendants, whereas erasing a protected binding honors its protection.
For example:

```fhicl
a1: { b: { x @protect_ignore: 7 } }
a2 @protect_ignore: { b: { x: 7 } }
a1: @erase
a2: @erase
```

is equivalent to:

```fhicl
a2 @protect_ignore: { b: { x: 7 } }
```

Here `a1` has been completely removed from the parameter set, while `a2` has been retained because `a2` itself is protected with `@protect_ignore`.

#### Override rules and restrictions

Increasing protection on an existing non-`@nil` binding is an error, and any reassignment to a `@protect_error` binding is an error.
Reassigning a `@protect_ignore` binding with no modifier or with `@protect_ignore` is silently ignored (not an error):

```fhicl
a: 2
a @protect_ignore: 3  # error: cannot increase protection on existing value

p @protect_ignore: 2
p @protect_ignore: 3  # ignored: p remains 2
p @protect_error : 3  # error: cannot increase protection from ignore to error
```

Overriding a protected key directly—either locally inside its table or via a fully qualified key—honors its protection, whereas replacing an unprotected enclosing table overrides the whole table (including its protected descendants):

```fhicl
a: { b: { c @protect_error: 37 } }
d: @local::a

a.b.c: 43               # error: protection on c is honored
a    : 12               # OK: unprotected enclosing binding a is replaced
d    : { b: { c: 43 } } # OK: unprotected enclosing binding d is replaced
```

Similarly, a local override inside the same table honors protection:

```fhicl
a: {
   b: {
      c @protect_error: 37
      d: 31
      c: 43  # error: local override of protected binding c
   }
}
```

See the [language specification](language-specification.md#bindings-and-protection) for additional edge cases involving `@nil` and prologs.

## Command-line tools (`fhicl-cpp`)

The `fhicl-cpp` package installs three command-line tools for inspecting and validating FHiCL documents:

- **`fhicl-dump`**: Parses a FHiCL document and prints the resolved parameter set (use `-a` / `--annotate` to show source locations, or `-q` to validate without printing):
  ```sh
  fhicl-dump my_config.fcl
  fhicl-dump -a -l permissive -p FHICL_FILE_PATH my_config.fcl
  ```
- **`fhicl-expand`**: Expands `#include` directives without evaluating references or overrides, useful for checking what text the loader feeds to the parser:
  ```sh
  fhicl-expand my_config.fcl
  ```
- **`fhicl-get`**: Parses a FHiCL document and retrieves a specific parameter value or the top-level names inside a table:
  ```sh
  fhicl-get --atom-as string t.b my_config.fcl
  fhicl-get --names-in t my_config.fcl
  ```

Pass `--help` or `--supported-policies` to any of these tools for full option details.

[^1]: The customary pronunciation is /fIkl/.

[^2]: A FHiCL document need not reside in a file on disk.
  In `fhicl-cpp`, `fhicl4::parse_document` accepts a file path, an input stream (`std::istream`), or an in-memory string (`std::string`).

[^3]: Earlier FHiCL documentation also referred to a binding as a *name-value pair* or *association*.
  This guide uses *binding* (and informally *pair* when unambiguous).

[^4]: This notation is adopted from scripting languages such as Bash, Perl, and Python.

[^5]: This notation is adopted from programming languages such as BCPL and C++.

[^6]: If more than two unprotected bindings share a key, each successive binding overrides the preceding one, so the last binding wins.

[^7]: In `fhicl-cpp`, each table evaluates to a nested `fhicl4::ParameterSet`.

[^8]: Each language binding converts `true` and `false` into its native Boolean representation.

[^9]: In practice, sequences in typed configurations tend to be *homogeneous*.

[^10]: FHiCL sequences are *dense*: a sequence of *n* elements always has subscripts `0`, `1`, ..., `n - 1`.
  Assigning beyond the current end implicitly inserts `@nil` elements to preserve density.

[^11]: The parser reports an error if the referenced key has not been bound earlier in the document (or its prologs).

[^12]: Conventionally, included FHiCL fragments also use the `.fcl` suffix.
