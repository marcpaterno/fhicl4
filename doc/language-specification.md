# FHiCL language specification

This reference describes the behavior accepted by the Flex/Bison
document parser. The [EBNF](fhicl_grammar.ebnf) summarizes the syntax; the
[document conformance cases](../fhiclcpp4/test/parse_document_test.cc) exercise
the rules below. Historical FHiCL manuals do not define current behavior.

## Names

A simple name matches `[A-Za-z_][A-Za-z_0-9]*`. Names are case sensitive:
`Part2` and `part2` are distinct. A name is not quoted, and a digit or
punctuation other than an initial underscore cannot begin one. A contiguous
dotted name such as `_Part2.Member_3` consists of simple-name-shaped
components separated by periods.

A one-token lookahead classifies each simple name according to the token that
follows it (after skipping whitespace and comments): when followed by `:`,
`.`, `[`, `@protect_ignore`, or `@protect_error`, the token is a key name
(`KEY_NAME`); otherwise it is an identifier (`UNIT_IDENT` on the same line or
after `*` or `/`, and `IDENT` elsewhere). Consequently, comma-free tables
(`{ a: 5 s: 2 }`), qualified keys (`t.s[0].entry`), and binding modifiers
(`s @protect_ignore: 5 mm`) never collide with unit symbols such as `s`, `m`,
or `in`. In a standalone value position an unquoted simple or dotted name is a
string; unquoted digit-start tokens such as `5mm` or `3D` are scanned as a
number followed by a unit identifier rather than a string.

Exact spellings that the scanner reserves as other tokens, such as `true`,
`false`, `infinity`, `BEGIN_PROLOG`, and `END_PROLOG`, are not simple name
tokens. A longer contiguous token is not necessarily reserved: `true_2` is a
name token, and `a.true` scans as one dotted name token. With spaces in
`a . true`, `true` is a boolean token and the qualified name is rejected.

## Whitespace and comments

Outside quoted strings, spaces, tabs, carriage returns, and newlines are
skipped between tokens. `#` and `//` start line comments at a token boundary;
the comment ends at the next newline or at end of input. Because `#` and `/`
cannot appear inside unquoted strings or names, both `word#note` and
`word//note` terminate `word` and start a comment. Neither marker starts a
comment inside a quoted token. There are no `/* ... */` block comments:
unquoted `/*text*/` is rejected because `/` and `*` are arithmetic operators
(quote `"/*text*/"` for a literal string).
Other ASCII control bytes that match no token, such as a vertical tab between
tokens, are currently ignored outside quoted strings. Use the ordinary
whitespace characters above rather than relying on this fallback.
The document loader handles [includes](#includes) before scanning, separately
from these comment rules.

## Includes

The loader replaces each `#include "path"` line with the referenced source
before parsing. The directive must start in column 1 with exactly one space
between `#include` and the opening double quote. After trimming trailing spaces
and tabs, the line must end in a double quote. Everything between the opening
and final quotes is the literal path, which must not be empty. There is no
trailing-comment syntax for directives. A line beginning with `#include` that
does not have the required form is a malformed directive. An indented
`#include` is not expanded; outside a quoted string it is a line comment.

Includes use the caller's lookup policy, not an implicit search relative to
the including file. String documents use the default no-search policy, so a
relative path is opened from the working directory. The special path `-`
reads standard input without consulting the lookup policy. Includes can nest,
and a file can be included again after its earlier inclusion has finished.
Reentering an active canonical path is a cycle, even if spelled differently
(for example, with `./`). The loader does not reset the lookup policy between
files or calls.

## Source locations and diagnostics

The loader treats LF, CRLF, and CR as line endings. Blank lines count toward
the original line number, and a final line need not have a line ending.
Successful source annotations use `file:line` for the original source, not
the expanded document. A string or stream root is named `-`.

For a Flex/Bison syntax error on a mapped line, `parse_error` identifies the
original source and one-based line. The diagnostic includes the active include
trace from the immediate includer outward, then the original line and a caret.
On a nonblank line the caret points to the first nonblank byte, not necessarily
the offending token. Each leading tab counts as one byte. On a blank line the
parser's column is used; an incomplete construct at EOF can be reported on a
final blank line, with an empty excerpt and a caret at column 1. Parsing back in
the parent uses the parent's location and ancestry, not the previous child's.

Loader failures have their own diagnostics. Missing or unreadable input
reports `cant_find`. A malformed directive or recursive inclusion reports
`parse_error`. Include failures carry the relevant source and ancestry; they
do not use the parser's excerpt-and-caret format.

## Strings

- Unquoted strings can be simple or dotted names, or other nonempty runs of
  printable characters that do not begin with a digit (`0`–`9`) or `.` and are
  not recognized as another token. These runs cannot contain spaces, commas,
  brackets, braces, parentheses, quotes, `#`, `:`, or the arithmetic operators
  `+`, `-`, `*`, `/`, `^`. Legacy digit-start spellings (such as `"3D"` or
  `"3abc_2"`), hyphenated words or dates (such as `"part-name"` or
  `"2026-12-25"`), and operator-containing text must be quoted; unquoted forms
  fail at parse time rather than being silently accepted as strings or numbers.
- Single quotes enclose literal content up to the next single quote.
  Backslash is literal and cannot escape the closing quote.
- Double quotes recognize `\"`, `\'`, `\\`, `\n`, and `\t`. Other escapes,
  including `\/`, are rejected. Both quoted forms allow empty content and
  literal newlines and tabs; other nonprintable characters are rejected.
  Unterminated quotes are invalid, and adjacent quoted literals do not
  concatenate.

The canonical form is double quoted, with both kinds of quote, backslash,
newline, and tab escaped. For example, `'a\nb'` contains a literal backslash
and is canonicalized as `"a\\nb"`; `"a\nb"` contains a newline and retains
the canonical spelling `"a\nb"`.

## Numbers and complex values

- Unsigned decimal literals have at least one digit. A decimal point may have
  digits on either or both sides. An optional exponent starts with `e` or `E`,
  followed by an optional `+` or `-` sign and one or more digits. Leading
  zeros do not imply octal. Contiguous numeric subtraction runs without
  spaces around `-` (such as `2026-12-25` or `10-20`) are rejected at scan
  time; quote strings (`"2026-12-25"`) or separate binary `-` with whitespace
  (`2026 - 12 - 25`).
- Hexadecimal (`0x` or `0X`) and binary (`0b` or `0B`) literals require at
  least one digit valid for their base and reject any immediately adjacent
  ASCII alphanumeric or underscore character (`0x10eV`, `0b101mm`, `0xG`, and
  `0b102` are parse errors). Unary `+` and `-` may precede hexadecimal and
  binary literals as part of an arithmetic expression (for example, `-0x10`
  evaluates to `-16`).
- Lowercase `infinity` is a numeric literal; with unary `+` or `-` its
  canonical form is `+infinity` or `-infinity`. Other cases and longer words
  such as `Infinity` and `infinity2` are strings.

Finite unitless numbers canonicalize in decimal, including hex, binary, and
scalar arithmetic inputs. Zero is `0`, regardless of sign (`0`, `0.0`, `-0`,
and `0e0` all canonicalize to `0` and remain eligible as bare zero when
decoded into typed quantities, whereas non-zero bare numbers such as `7` or
`3 + 4` are rejected by typed quantities). Nonzero integers with absolute
value below one million use ordinary decimal notation. Other finite unitless
values are normalized to one digit before the decimal point; trailing
fractional zeros, a redundant decimal point, and a zero exponent are omitted.
Nonzero exponents use lowercase `e` with no plus sign. Examples: `+007`
becomes `7`, `1000000` becomes `1e6`, `.5` becomes `5e-1`, `1.2500` becomes
`1.25`, and `0x10` becomes `16`.

Use exponents representable by a C++ `int`. On platforms with 32-bit `int`
and 64-bit `long`, standalone decimal literals convert the exponent through
`strtol` and then to `int` (`1e4294967296` becomes `1`).

Scalar and physical-quantity expressions are evaluated at parse time against
the caller-supplied `fhicl4::unit_system` (the unitless `parse_document`,
`parse_value_string`, and `ParameterSet::make` overloads default to an empty
`unit_system`, under which unitless FHiCL behaves unchanged and any unit
identifier fails as an unknown unit):

- Precedence from lowest to highest is:
  1. addition and subtraction (`+`, `-`), requiring identical physical
     dimensions (or both operands unitless);
  2. multiplication and division (`*`, `/`) over scalar/quantity expressions
     and unit powers (`5 * mm + 3 *in`, `5 mm/s`, `9.81 m/s^2`);
  3. unary `+` and `-` (`-5 mm`, `+infinity`, `-infinity`);
  4. same-line unit juxtaposition (`pow_val unit_power`), which binds tighter
     than `*` and `/` so `10 km / 2 h` evaluates as `(10 km) / (2 h)` and both
     space-separated (`5 mm`, `5.4 mm`) and contiguous (`5mm`, `5.4mm`) forms
     have identical meaning;
  5. signed integer exponentiation (`^`) on atomic values and unit identifiers
     (`(5 mm)^2`, `100 fb^-1`, `2.1e22 cm^-3`); and
  6. atomic values: numeric literals, parenthesized `( add_expr )` grouping,
     and `@local::` value references.
- `@local::` value references inside expressions require a resolved `NUMBER`
  or `QUANTITY` value and never propagate the source binding's protection.
- When unit dimensions cancel (such as `6.5 nb * 100 fb^-1`), the result is a
  unitless `NUMBER`. Non-empty dimensions produce a `QUANTITY` value formatted
  deterministically through `unit_system`'s two-tier canonicalization rules so
  physically equivalent expressions (`5 * mm + 3 *in`, `3 in + 5mm`, and
  `8.12 cm`) produce identical `ParameterSet` serializations and
  `ParameterSetID` digests.
- Unknown unit symbols (`7 qs`), incompatible `+` or `-` dimensions
  (`5 mm + 7 ns`), division by zero, and zero raised to a negative power
  (`0^-1`) fail eagerly at parse time with source line diagnostics, including
  inside unused `BEGIN_PROLOG ... END_PROLOG` bindings.

A complex literal `(real, imag)` consists of two unitless scalar arithmetic
expressions separated by a comma inside parentheses. Numeric literals,
`infinity`, scalar arithmetic, and numeric `@local::` references may occur in
either position, while unit-bearing quantities, strings, booleans, and nil are
rejected at parse time. Whitespace and line comments may appear between the
tokens. The canonical form is `(real,imaginary)` with both components
canonicalized and no spaces.

## Booleans and nil

Unquoted lowercase `true` and `false` are booleans and retain those spellings.
Quoted spellings, other cases such as `True`, and longer words such as
`true_2` and `falsehood` are strings.

The only nil literal is unquoted lowercase `@nil`. It is recognized at end
of input or before a token boundary such as whitespace, `,`, `]`, `}`, or
`#`. Both `@nil#note` and `@nil #note` give nil followed by a comment.
`nil`, `Nil`, `NIL`, `@Nil`, `@nilx`, and `"@nil"` are strings. In the parsed
value, nil has a distinct tag and an out-of-band representation disjoint from
all string payloads. Both parsed-value formatting and `ParameterSet`
serialization spell nil as `@nil`.

## Documents and prologs

A document has zero or more prologs followed by zero or more body entries.
The empty document is valid; the document itself is not enclosed in braces.
A prolog begins with `BEGIN_PROLOG` and ends with `END_PROLOG`. Prologs may
be empty or consecutive, but cannot be nested or appear after a body entry.
Whitespace and comments may occur between them. A prolog-only document is
valid. Bindings in a prolog are available to later references in the parsed
intermediate table, but are omitted from the resulting `ParameterSet` unless
used in a body binding.

Body and prolog entries include bindings such as `a: 1` and `x.y: 2`, and
table splices. Document-level names may be qualified with table members and
sequence indexes, with or without whitespace around `.` after an index (both
`t.s[0].entry` and `s[0] . x` are valid). An inline table is a value enclosed
in `{` and `}`; its ordinary binding entries use simple names, not qualified
names. An empty
table is `{}`. Entries at document level and within tables are not separated
by commas: `a: 1 b: 2` and `t: { a: 1 b: 2 }` are valid, while commas between
those entries are rejected. Whitespace, newlines, and comments can separate
entries.

A sequence is a value enclosed in `[` and `]`. It may be empty. Otherwise,
its values or sequence splices require commas between them, with no leading,
trailing, or doubled comma. Whitespace and comments may surround the commas.
For example, `[1, 2]` is valid; `[1 2]` and `[1,]` are not.

## References and splices

`@local::name` is a value substitution. The qualified name is looked up in
the document's intermediate table as it exists when the reference is parsed,
including previously completed prolog bindings. Member and sequence-index
access are supported, as in `@local::settings.values[1]`. This is a copy of
the value at that point, not a live link: later changes to the source do not
change an earlier substitution. A reference inside a table is still resolved
from the document root, not relative to the table being constructed. A
new binding inside an unfinished inline table is not available through that
table until the enclosing binding has completed. Missing names, including
forward references and out-of-range indexes, report `cant_find`.

`@table::name` is an entry at document level, in a prolog, or inside an inline
table. It copies the entries of the referenced table into the enclosing
table. `@sequence::name` is an element inside a sequence and copies the
referenced sequence's elements into that sequence in order. Splicing an empty
sequence contributes no elements. In contrast, `[@local::name]` inserts one
value, even when that value is itself a sequence. Both splices resolve their
qualified names through the same document table as `@local::`; a missing
name reports `cant_find`, and an existing value of the wrong kind reports
`type_mismatch`.

The directive and the first character of the qualified name must be adjacent,
as in `@local::settings`, not `@local:: settings`. The same applies to
`@table::`, `@sequence::`, and `@db::`. Spaces or comments may appear around
subsequent qualified-name delimiters when the scanner recognizes them as
separate tokens, as in `@local::settings . values [ 1 ]`.

`@id::` followed immediately by exactly 32 ASCII hexadecimal digits is a
table-ID value. The parser's intermediate value retains the input digit case
and its spelling includes the `@id::` prefix. A `ParameterSetID` accepts
either case and serializes in lowercase, including in compact `ParameterSet`
references. An immediately following ASCII letter, digit, or underscore is
not part of a separate value and makes the ID invalid. Short IDs,
non-hexadecimal characters, and whitespace immediately after the prefix are
rejected. This replaces the earlier 40-digit SHA-1 spelling; those references
are not compatible with the new 128-bit IDs. `@db::name` is syntactically a
value reference, but database lookup is not implemented and reports
`unimplemented`; it does not load persistent data.

The ID representation has also changed in the C++ interface. Existing
consumers must recompile and relink against matching headers and libraries.

## Bindings and protection

Entries are evaluated in order. An ordinary unprotected binding replaces a
previous unprotected binding with the same name. Assigning a whole table
replaces it, including protected descendants; it does not merge the old table.
Qualified assignments such as `t.x: 2` traverse existing parents and can
create missing ones. The right-hand value is evaluated before the binding is
applied, even if a protected binding will ignore the result.

The modifiers `@protect_ignore` and `@protect_error` protect a binding. An
attempted replacement or erase of an ignore-protected binding is normally
ignored; an error-protected binding produces `protection_violation`.
Replacing an existing non-nil binding with a more strongly protected value is
also a violation: the order is no protection, ignore, then error. Traversal of a
qualified destination checks protected ancestors as well as the destination.
An ignored qualified assignment can nevertheless create a missing child as
`@nil` while traversing an ignore-protected parent. The stored protection of
an unmodified child remains `NONE` even under a protected container.
An explicitly weaker protected child inside a stronger protected container is
rejected. This differs from historical descriptions of inherited child
protection; it describes current observable behavior, not a change to it.

There is a distinction between an absent destination and explicit `@nil`.
Both an inline assignment and a qualified assignment can create a protected
binding when the name is absent. With existing unprotected `@nil`, an inline
assignment that increases protection is rejected, while a qualified
assignment permits it. For ignore-protected nil, increasing protection is
rejected inline but the qualified assignment is ignored and the original nil
survives. The same distinctions apply to `@table::` expansion: an inline
destination treats the nil binding as existing, while document-level expansion
exempts nil from the increased-protection check and still respects ignore
protection.

The root of an `@local::` copy loses its source binding's protection; nested
bindings retain their own protection. The copied root is attributed to the
reference location, while nested values retain their original source. A
`@table::` expansion retains its copied members' protection, and attributes
each copied member root to the expansion location. An existing ignore-protected
destination can prevent such an expansion from replacing the member; an
error-protected destination or increased protection can reject it. Ordinary
assignment protection failures have outer category `parse_error` and a
`protection_violation` cause; expansion protection failures report
`protection_violation` directly.

## Erase and prolog replacement

`name: @erase` removes a binding. Erasing a missing name is a no-op if traversal
does not first encounter a protected or wrongly shaped ancestor; erasing
an unprotected enclosing table removes it even if it contains protected
children. Inline erase checks the named binding; qualified erase also checks
the named table ancestors along its path, but does not check the protection
of a sequence element selected by an index. A wrong-shaped intermediate
component reports `parse_error` with a `cant_find` cause. Erasing a sequence element itself is
not implemented and reports `parse_error` with an `unimplemented` cause.

After the prologs, assigning to a root name previously defined in a prolog
discards the entire prolog root before inserting the body value, even if the
old root was protected. A qualified body assignment such as `t.x: 2` thus
discards other prolog members of `t`. Its right-hand reference is resolved
before that replacement. By contrast, body erase of a prolog-origin root or
its descendant is a no-op. Document-level `@table::` expansion can similarly
replace a prolog-origin destination. These are distinct rules, not a general
claim that prolog bindings are immutable.
