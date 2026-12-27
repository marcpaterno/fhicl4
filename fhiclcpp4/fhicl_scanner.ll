/* -*- mode: c++ -*- */
/* ======================================================================
 *
 * fhicl_scanner.ll — Flex lexer for FHiCL
 *
 * Reentrant scanner that pairs with the Bison parser in fhicl_parser.yy.
 *
 * ====================================================================== */

%{
/* ---- C prologue ---------------------------------------------------- */
#include <cctype>
#include <cstdlib>
#include <string>
#include <utility>

#include "fhiclcpp4/detail/canonical_value.h"

/* Bison-generated header — must come before the YY_DECL below. */
#include "fhicl_parser.tab.h"

/* Suppress signed/unsigned comparison warning in Flex-generated buffer code. */
#pragma GCC diagnostic ignored "-Wsign-compare"

/* The scanner returns complete Bison symbols (token plus semantic value
 * plus location). */
#define YY_DECL                                                              \
  fhicl4::bison::Parser::symbol_type                                          \
  fhicl_lex(yyscan_t yyscanner, fhicl4::FHiCLDriver& drv)

/* Keep 'loc' and the driver position up to date. */
#define YY_USER_ACTION                                                       \
  loc.begin = loc.end;                                                       \
  for (int i_ = 0; i_ != yyleng; ++i_) {                                     \
    if (yytext[i_] == '\n')                                                  \
      loc.lines(1);                                                          \
    else                                                                     \
      loc.columns(1);                                                        \
  }                                                                          \
  drv.line = loc.end.line;                                                   \
  drv.column = loc.end.column;

/* A rejected match must not advance the source position. */
#define FHICL_RESET_LOCATION                                                 \
  do {                                                                       \
    loc.end = loc.begin;                                                     \
    drv.line = loc.end.line;                                                 \
    drv.column = loc.end.column;                                             \
  } while (false)

%}

/* ---- Flex options --------------------------------------------------- */
%option reentrant
%option noyywrap
%option nounput
%option noinput
%option never-interactive
%option prefix="fhicl_"

/* ---- Start conditions ---------------------------------------------- */
%x DQUOTE
%x SQUOTE
%x EXPECT_DBID

/* ---- Definitions --------------------------------------------------- */
DIGIT       [0-9]
HEXDIG      [0-9a-fA-F]
ALPHA       [a-zA-Z_]
ALNUM       [a-zA-Z_0-9]
UDEC        ({DIGIT}+("."{DIGIT}*)?|"."{DIGIT}+)

%%
%{
  /* Executed on every entry to the scanning function. */
  fhicl4::bison::location loc;
  loc.end.line = drv.line;
  loc.end.column = drv.column;
  /* Accumulates a quoted string that spans several rules. */
  std::string str;
  fhicl4::bison::location str_loc;
%}
 /* ================================================================== */
 /* Whitespace & comments — skipped                                     */
 /* ================================================================== */

[ \t\r]+                   { /* skip whitespace */ }
\n                         { /* skip newlines */ }
"#"[^\n]*                  { /* line comment */ }
"//"[^\n]*                 { /* C++ line comment */ }

 /* ================================================================== */
 /* Keywords / special literals                                         */
 /* ================================================================== */

"BEGIN_PROLOG"             { return fhicl4::bison::Parser::make_BEGIN_PROLOG(loc); }
"END_PROLOG"               { return fhicl4::bison::Parser::make_END_PROLOG(loc); }
"@nil"/[^ \t\r\n,\]}]     { /* @nil not followed by whitespace or ,]} —
                                not a keyword; fall through to catchall */
                             FHICL_RESET_LOCATION;
                             REJECT;
                           }
"@nil"                     {
                             return fhicl4::bison::Parser::make_NIL_TOKEN(loc);
                           }
"@erase""END_PROLOG"       {
                             yyless(sizeof("@erase") - 1);
                             return fhicl4::bison::Parser::make_ERASE(loc);
                           }
"@erase"                   { return fhicl4::bison::Parser::make_ERASE(loc); }

 /* ---- directives --------------------------------------------------- */
"@local::"/{ALPHA}         { return fhicl4::bison::Parser::make_AT_LOCAL(loc); }
"@db::"/{ALPHA}            { return fhicl4::bison::Parser::make_AT_DB(loc); }
"@id::"                    { BEGIN(EXPECT_DBID);
                             return fhicl4::bison::Parser::make_AT_ID(loc); }
"@table::"/{ALPHA}         { return fhicl4::bison::Parser::make_AT_TABLE(loc); }
"@sequence::"/{ALPHA}      { return fhicl4::bison::Parser::make_AT_SEQUENCE(loc); }

 /* ---- binding modifiers -------------------------------------------- */
"@protect_ignore"          { return fhicl4::bison::Parser::make_PROTECT_IGNORE(loc); }
"@protect_error"           { return fhicl4::bison::Parser::make_PROTECT_ERROR(loc); }

 /* ---- boolean values ----------------------------------------------- */
 /* Maximal munch: if an alpha/digit follows, this is NOT a boolean.    */
"true"/{ALNUM}             { FHICL_RESET_LOCATION; REJECT; }
"false"/{ALNUM}            { FHICL_RESET_LOCATION; REJECT; }
"true"                     { return fhicl4::bison::Parser::make_BOOL_TOKEN("true", loc); }
"false"                    { return fhicl4::bison::Parser::make_BOOL_TOKEN("false", loc); }

 /* ---- infinity ----------------------------------------------------- */
"infinity"/{ALNUM}         { FHICL_RESET_LOCATION; REJECT; }
"infinity"                 {
                             return fhicl4::bison::Parser::make_INFINITY_TOKEN("+infinity", loc);
                           }

 /* ================================================================== */
 /* Numeric literals                                                    */
 /* ================================================================== */

 /* Hex: 0x... or 0X... (reject missing digits or adjacent alphanumeric suffix) */
0[xX]{HEXDIG}+             {
                             std::string raw(yytext);
                             std::string result;
                             if (!fhicl4::detail::canonical_number(raw, result)) {
                               FHICL_RESET_LOCATION;
                               REJECT;
                             }
                             return fhicl4::bison::Parser::make_HEX_TOKEN(std::move(result), loc);
                           }
0[xX]{ALNUM}*              {
                             std::string tok(yytext, yyleng);
                             drv.pending_lex_error = fhicl4::FHiCLDriver::lex_error{
                               {loc.begin.line, loc.begin.column},
                               "invalid hexadecimal literal '" + tok +
                                 "' (separate unit with whitespace or quote string)"};
                             return fhicl4::bison::Parser::make_YYUNDEF(loc);
                           }

 /* Binary: 0b... or 0B... (reject non-binary digits or adjacent alphanumeric suffix) */
0[bB][01]+                 {
                             std::string raw(yytext);
                             std::string result;
                             if (!fhicl4::detail::canonical_number(raw, result)) {
                               FHICL_RESET_LOCATION;
                               REJECT;
                             }
                             return fhicl4::bison::Parser::make_BIN_TOKEN(std::move(result), loc);
                           }
0[bB]{ALNUM}*              {
                             std::string tok(yytext, yyleng);
                             drv.pending_lex_error = fhicl4::FHiCLDriver::lex_error{
                               {loc.begin.line, loc.begin.column},
                               "invalid binary literal '" + tok +
                                 "' (separate unit with whitespace or quote string)"};
                             return fhicl4::bison::Parser::make_YYUNDEF(loc);
                           }

 /* Reject contiguous numeric subtraction runs such as '2026-12-25'. */
{UDEC}("-"{UDEC})+         {
                             std::string tok(yytext, yyleng);
                             drv.pending_lex_error = fhicl4::FHiCLDriver::lex_error{
                               {loc.begin.line, loc.begin.column},
                               "ambiguous unquoted numeric subtraction run '" +
                                 tok + "' (quote string or add spaces around '-')"};
                             return fhicl4::bison::Parser::make_YYUNDEF(loc);
                           }

 /* Decimal integer (unsigned) — requires maximal-munch guard. Leading
  * signs are matched as part of REAL tokens by the patterns below. */

 /* Unsigned real numbers — leading '+' and '-' are tokenized as unary
  * PLUS and MINUS operators so binary '+' and '-' and negative unit
  * exponents ('fb^-1') tokenize unambiguously. */
{DIGIT}+"."{DIGIT}*([eE][+-]?{DIGIT}+)?  |
{DIGIT}*"."{DIGIT}+([eE][+-]?{DIGIT}+)?  |
{DIGIT}+[eE][+-]?{DIGIT}+                {
                             std::string raw(yytext);
                             std::string result;
                             if (!fhicl4::detail::canonical_number(raw, result)) {
                               FHICL_RESET_LOCATION;
                               REJECT;
                             }
                             return fhicl4::bison::Parser::make_REAL_TOKEN(std::move(result), loc);
                           }

 /* Unsigned integer */
{DIGIT}+                   {
                             /* Strip leading zeros. */
                             std::string raw(yytext);
                             auto pos = raw.find_first_not_of('0');
                             if (pos == std::string::npos)
                               raw = "0";
                             else
                               raw = raw.substr(pos);
                             return fhicl4::bison::Parser::make_UINT_TOKEN(std::move(raw), loc);
                           }

 /* ================================================================== */
 /* Strings                                                             */
 /* ================================================================== */

 /* Double-quoted string — accumulate into 'str'. */
\"                         {
                             str = "\"";
                             str_loc = loc;
                             BEGIN(DQUOTE);
                           }
<DQUOTE>\\\"               { str.append("\\\""); }
<DQUOTE>\\\\               { str.append("\\\\"); }
<DQUOTE>\\[^"\\]           { str.append(yytext, yyleng); }
<DQUOTE>[^"\\]+            { str.append(yytext, yyleng); }
<DQUOTE>\"                 {
                             str.append("\"");
                             BEGIN(INITIAL);
                             str_loc.end = loc.end;
                             return fhicl4::bison::Parser::make_DQUOTED_TOKEN(std::move(str), str_loc);
                           }

 /* Single-quoted string */
\'                         {
                             str = "'";
                             str_loc = loc;
                             BEGIN(SQUOTE);
                           }
<SQUOTE>[^']+              { str.append(yytext, yyleng); }
<SQUOTE>\'                 {
                             str.append("'");
                             BEGIN(INITIAL);
                             str_loc.end = loc.end;
                             return fhicl4::bison::Parser::make_SQUOTED_TOKEN(std::move(str), str_loc);
                           }

 /* Parameter-set ID (32 ASCII hex digits).
  * Only matched in EXPECT_DBID state (after @id::). */
<EXPECT_DBID>{HEXDIG}{32}{ALNUM} {
                             BEGIN(INITIAL);
                             return fhicl4::bison::Parser::make_YYUNDEF(loc);
                           }
<EXPECT_DBID>{HEXDIG}{32} {
                             BEGIN(INITIAL);
                             return fhicl4::bison::Parser::make_DBID_TOKEN(std::string(yytext, yyleng), loc);
                           }
<EXPECT_DBID>.|\n          {
                             /* Unexpected character after @id:: */
                             BEGIN(INITIAL);
                             return fhicl4::bison::Parser::make_YYUNDEF(loc);
                           }

 /* Dotted identifiers are used as document-level qualified names, but
  * remain valid string values as well. */
{ALPHA}{ALNUM}*("."{ALPHA}{ALNUM}*)+ {
                             return fhicl4::bison::Parser::make_DOTTED_NAME(std::string(yytext, yyleng), loc);
                           }

 /* RAW_NAME — alpha-start identifier; lookahead filter classifies as
  * KEY_NAME, UNIT_IDENT, or IDENT. */
{ALPHA}{ALNUM}*            {
                             return fhicl4::bison::Parser::make_RAW_NAME(std::string(yytext, yyleng), loc);
                           }

 /* ================================================================== */
 /* Single-character tokens                                             */
 /* ================================================================== */

":"                        { return fhicl4::bison::Parser::make_COLON(loc); }
"{"                        { return fhicl4::bison::Parser::make_LBRACE(loc); }
"}"                        { return fhicl4::bison::Parser::make_RBRACE(loc); }
"["                        { return fhicl4::bison::Parser::make_LBRACKET(loc); }
"]"                        { return fhicl4::bison::Parser::make_RBRACKET(loc); }
"("                        { return fhicl4::bison::Parser::make_LPAREN(loc); }
")"                        { return fhicl4::bison::Parser::make_RPAREN(loc); }
","                        { return fhicl4::bison::Parser::make_COMMA(loc); }
"."                        { return fhicl4::bison::Parser::make_DOT(loc); }
"+"                        { return fhicl4::bison::Parser::make_PLUS(loc); }
"-"                        { return fhicl4::bison::Parser::make_MINUS(loc); }
"*"                        { return fhicl4::bison::Parser::make_STAR(loc); }
"/"                        { return fhicl4::bison::Parser::make_SLASH(loc); }
"^"                        { return fhicl4::bison::Parser::make_CARET(loc); }

 /* ================================================================== */
 /* Catch-all — graphic character sequence not starting with a digit    */
 /* or dot and excluding arithmetic operators.                          */
 /* ================================================================== */

[^\x00-\x20,\[\]{}()"'#:+\-*/^.0-9][^\x00-\x20,\[\]{}()"'#:+\-*/^]* {
                             return fhicl4::bison::Parser::make_CATCHALL_TOKEN(std::string(yytext, yyleng), loc);
                           }

 /* Anything else (should not normally be reached). */
.                          { /* ignore */ }

 /* End of input, including in the middle of a quoted string (which the
  * parser then reports as a syntax error). */
<<EOF>>                    { return fhicl4::bison::Parser::make_YYEOF(loc); }

%%
