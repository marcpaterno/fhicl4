# FHiCL language specification

This reference describes the lexical behavior accepted by the Flex/Bison
document parser. The [EBNF](fhicl_grammar.ebnf) summarizes the syntax; the
[document conformance cases](../fhiclcpp4/test/parse_document_test.cc) exercise
the rules below. Historical FHiCL manuals do not define current behavior.

## Names

A simple name matches `[A-Za-z_][A-Za-z_0-9]*`. Names are case sensitive:
`Part2` and `part2` are distinct. A name is not quoted, and a digit or
punctuation other than an initial underscore cannot begin one. A contiguous
dotted name such as `_Part2.Member_3` consists of simple-name-shaped
components separated by periods. In a value position the same spelling is a
string; a digit-start string such as `3abc_2` is not a name.

Exact spellings that the scanner reserves as other tokens, such as `true`,
`false`, `infinity`, `BEGIN_PROLOG`, and `END_PROLOG`, are not simple name
tokens. A longer contiguous token is not necessarily reserved: `true_2` is a
name token, and `a.true` scans as one dotted name token. With spaces in
`a . true`, `true` is a boolean token and the qualified name is rejected.

## Whitespace and comments

Outside quoted strings, spaces, tabs, carriage returns, and newlines are
skipped between tokens. `#` and `//` start line comments at a token boundary;
the comment ends at the next newline or at end of input. For example,
`word#note` gives the value `word`, but `word//note` is one unquoted string
because the scanner can match it as a longer token. Use `word // note` for
an inline `//` comment. Neither marker starts a comment inside a quoted token.
There are no `/* ... */` block comments: `/*text*/` can be a string value.
Other ASCII control bytes that match no token, such as a vertical tab between
tokens, are currently ignored outside quoted strings. Use the ordinary
whitespace characters above rather than relying on this fallback.
The document loader handles `#include` lines before scanning; include syntax
and evaluation are separate from these comment rules.

## Strings

- Unquoted strings can be simple or dotted names, digit-start words with at
  least one letter or underscore, or other nonempty runs of printable
  characters not recognized as another token. These runs cannot contain
  spaces, commas, brackets, braces, parentheses, quotes, `#`, or `:`. The
  scanner prefers the longest match and uses rule priority on ties. For
  example, `part-name` is a string, `0b101` is a number, and `0b102` is a string.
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

- Decimal literals have an optional adjacent `+` or `-` and at least one
  digit. A decimal point may have digits on either or both sides. An
  optional exponent starts with `e` or `E`, followed by an optional sign
  and one or more digits. Leading zeros do not imply octal.
- Hexadecimal (`0x` or `0X`) and binary (`0b` or `0B`) literals require at
  least one digit valid for their base and do not accept a sign as part of
  the numeric token. A spelling such as `-0x10` can still be a string value.
- Lowercase `infinity` accepts an optional adjacent sign. Its canonical
  form is `+infinity` or `-infinity`. Other cases and longer words such as
  `Infinity` and `infinity2` are strings.

Finite numbers canonicalize in decimal, including hex and binary inputs.
Zero is `0`, regardless of sign. Nonzero integers with absolute value below
one million use ordinary decimal notation. Other finite values are normalized
to one digit before the decimal point; trailing fractional zeros, a redundant
decimal point, and a zero exponent are omitted. Nonzero exponents use
lowercase `e` with no plus sign. Examples: `+007` becomes `7`, `1000000`
becomes `1e6`, `.5` becomes `5e-1`, `1.2500` becomes `1.25`, and `0x10` becomes
`16`.

Use exponents representable by a C++ `int`. The current canonicalizer
converts the exponent through `strtol` and then to `int`; larger exponents
can be accepted without preserving their mathematical value. For example,
with 32-bit `int` and 64-bit `long`, `1e4294967296` becomes `1`.

A complex literal consists of exactly two numeric literals, real part first,
separated by a comma inside parentheses. Any numeric form above can occur in
either position, including infinity, but strings, booleans, and nil cannot.
Whitespace and line comments may appear between the tokens. The canonical
form is `(real,imaginary)` with both components canonicalized and no spaces.

## Booleans and nil

Unquoted lowercase `true` and `false` are booleans and retain those spellings.
Quoted spellings, other cases such as `True`, and longer words such as
`true_2` and `falsehood` are strings.

The only nil literal is unquoted lowercase `@nil`. It is recognized at end
of input or before a token boundary such as whitespace, `,`, `]`, `}`, or
`#`. Both `@nil#note` and `@nil #note` give nil followed by a comment.
`nil`, `Nil`, `NIL`, `@Nil`, `@nilx`, and `"@nil"` are strings. In the parsed
value, nil has a distinct tag and a canonical atom payload of nine NUL
bytes. `ParameterSet` serialization spells that value `@nil` rather than
emitting raw NUL bytes.
