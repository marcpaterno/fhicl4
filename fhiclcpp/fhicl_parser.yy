/* -*- mode: c++ -*- */
/* ======================================================================
 *
 * fhicl_parser.yy — Bison grammar for FHiCL
 *
 * C++ (lalr1.cc) parser with variant semantic values: every value on the
 * parser stack is an ordinary C++ object owned by the stack, so nothing
 * is allocated or freed by hand, including on error and on exceptions.
 *
 * Pairs with fhicl_scanner.ll (reentrant Flex scanner, which returns
 * complete symbols).  Populates a fhicl::intermediate_table through
 * FHiCLDriver.
 *
 * ====================================================================== */
%require "3.8"
%language "c++"
%skeleton "lalr1.cc"

%code top {
/* Bison's generated parse() keeps an error counter that we never read. */
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
}

%code requires {
#include "fhiclcpp/FHiCLDriver.h"
#include "fhiclcpp/detail/binding_modifier.h"
#include "fhiclcpp/extended_value.h"
#include "fhiclcpp/Protection.h"
#include <string>
#include <utility>

namespace fhicl::bison {
  using atom_t = fhicl::extended_value::atom_t;
  using complex_t = fhicl::extended_value::complex_t;
  using sequence_t = fhicl::extended_value::sequence_t;
  using table_t = fhicl::extended_value::table_t;
  using binding_modifier = fhicl::detail::binding_modifier;
}
}  /* end %code requires */

%code provides {
/* Defined in fhicl_scanner.ll. */
fhicl::bison::Parser::symbol_type fhicl_lex(yyscan_t scanner,
                                            fhicl::FHiCLDriver& drv);
}  /* end %code provides */

%code {
static fhicl::bison::Parser::symbol_type
yylex(yyscan_t scanner, fhicl::FHiCLDriver& drv)
{
  return fhicl_lex(scanner, drv);
}
}

/* ---------- Bison declarations ---------- */
%define api.namespace {fhicl::bison}
%define api.parser.class {Parser}
%define api.value.type variant
%define api.token.constructor
%define api.location.file none
%define parse.assert
%locations

%param { yyscan_t scanner }
%param { fhicl::FHiCLDriver& drv }

/* ---------- terminal symbols ---------- */
%token <std::string> NAME
%token <std::string> BOOL_TOKEN
%token <std::string> INFINITY_TOKEN
%token <std::string> REAL_TOKEN
%token <std::string> UINT_TOKEN
%token <std::string> HEX_TOKEN
%token <std::string> BIN_TOKEN
%token <std::string> SQUOTED_TOKEN
%token <std::string> DQUOTED_TOKEN
%token <std::string> DSS_TOKEN
%token <std::string> DBID_TOKEN
%token <std::string> DOTTED_NAME
%token <std::string> CATCHALL_TOKEN
%token NIL_TOKEN
%token ERASE
%token AT_LOCAL AT_DB AT_ID AT_TABLE AT_SEQUENCE
%token PROTECT_IGNORE PROTECT_ERROR
%token BEGIN_PROLOG END_PROLOG
%token COLON LBRACE RBRACE LBRACKET RBRACKET LPAREN RPAREN
%token COMMA DOT

/* ---------- non-terminal types ---------- */
%type <std::string>      qualname
%type <std::string>      noskip_qualname
%type <extended_value>   value
%type <extended_value>   number
%type <extended_value>   string_value
%type <complex_t>        complex
%type <sequence_t>       sequence_list
%type <sequence_t>       sequence_list_nonempty
%type <extended_value>   seq_element
%type <table_t>          table_body
%type <binding_modifier> binding_modifier
%type <binding_modifier> binding

%%
/* ================================================================== */
/* document                                                           */
/* ================================================================== */

document
  : prologs body
  ;

prologs
  : /* empty */
  | prologs prolog
  ;

prolog
  : BEGIN_PROLOG { drv.in_prolog = true; }
    prolog_entries
    END_PROLOG   { drv.in_prolog = false; }
  ;

prolog_entries
  : /* empty */
  | prolog_entries prolog_entry
  ;

prolog_entry
  : qualname binding value {
      drv.tbl_insert($1, $2, $3, drv.make_src_info(@1.begin.line));
    }
  | qualname COLON ERASE {
      drv.tbl_erase($1, drv.make_src_info(@1.begin.line));
    }
  | AT_TABLE noskip_qualname {
      drv.insert_table($2, drv.make_src_info(@1.begin.line));
    }
  ;

body
  : /* empty */
  | body body_entry
  ;

body_entry
  : qualname binding value {
      drv.tbl_insert($1, $2, $3, drv.make_src_info(@1.begin.line));
    }
  | qualname COLON ERASE {
      drv.tbl_erase($1, drv.make_src_info(@1.begin.line));
    }
  | AT_TABLE noskip_qualname {
      drv.insert_table($2, drv.make_src_info(@1.begin.line));
    }
  ;

/* ================================================================== */
/* qualified name                                                     */
/* ================================================================== */

qualname
  : NAME                              { $$ = std::move($1); }
  | DOTTED_NAME                       { $$ = std::move($1); }
  | qualname DOT NAME                 { $$ = std::move($1);
                                        $$.append(".").append($3); }
  | qualname LBRACKET UINT_TOKEN RBRACKET
                                      { $$ = std::move($1);
                                        $$.append("[").append($3).append("]"); }
  ;

/* noskip_qualname — used after @local:: etc. where the scanner has
   already consumed the prefix and the name follows without whitespace.
   Structurally identical to qualname. */
noskip_qualname
  : NAME                              { $$ = std::move($1); }
  | DOTTED_NAME                       { $$ = std::move($1); }
  | noskip_qualname DOT NAME          { $$ = std::move($1);
                                        $$.append(".").append($3); }
  | noskip_qualname LBRACKET UINT_TOKEN RBRACKET
                                      { $$ = std::move($1);
                                        $$.append("[").append($3).append("]"); }
  ;

/* ================================================================== */
/* binding (includes optional modifier)                               */
/* ================================================================== */

binding_modifier
  : PROTECT_IGNORE  { $$ = binding_modifier::PROTECT_IGNORE; }
  | PROTECT_ERROR   { $$ = binding_modifier::PROTECT_ERROR; }
  ;

binding
  : COLON                             { $$ = binding_modifier::NONE; }
  | binding_modifier COLON            { $$ = $1; }
  ;

/* ================================================================== */
/* value                                                              */
/* ================================================================== */

value
  : NIL_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::NIL,
        fhicl::FHiCLDriver::canon_nil(),
        drv.make_src_info(@1.begin.line));
    }
  | BOOL_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::BOOL, atom_t(std::move($1)),
        drv.make_src_info(@1.begin.line));
    }
  | number { $$ = std::move($1); }
  | complex {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::COMPLEX, std::move($1),
        drv.make_src_info(@1.begin.line));
    }
  | string_value { $$ = std::move($1); }
  | AT_LOCAL noskip_qualname {
      $$ = drv.local_lookup($2, drv.make_src_info(@1.begin.line));
    }
  | AT_DB noskip_qualname {
      $$ = drv.db_lookup($2, drv.make_src_info(@1.begin.line));
    }
  | AT_ID DBID_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::TABLEID, atom_t(std::move($2)),
        drv.make_src_info(@1.begin.line));
    }
  | LBRACKET sequence_list RBRACKET {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::SEQUENCE, std::move($2),
        drv.make_src_info(@1.begin.line));
    }
  | LBRACE table_body RBRACE {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::TABLE, std::move($2),
        drv.make_src_info(@1.begin.line));
    }
  ;

/* ================================================================== */
/* numbers                                                            */
/* ================================================================== */

number
  : UINT_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::NUMBER,
        fhicl::FHiCLDriver::canon_num($1),
        drv.make_src_info(@1.begin.line));
    }
  | REAL_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::NUMBER, atom_t(std::move($1)),
        drv.make_src_info(@1.begin.line));
    }
  | HEX_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::NUMBER, atom_t(std::move($1)),
        drv.make_src_info(@1.begin.line));
    }
  | BIN_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::NUMBER, atom_t(std::move($1)),
        drv.make_src_info(@1.begin.line));
    }
  | INFINITY_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::NUMBER, atom_t(std::move($1)),
        drv.make_src_info(@1.begin.line));
    }
  ;

/* ================================================================== */
/* complex number                                                     */
/* ================================================================== */

complex
  : LPAREN number COMMA number RPAREN {
      /* Extract atom values from the extended_value wrappers */
      $$ = complex_t(std::any_cast<atom_t>($2.value),
                     std::any_cast<atom_t>($4.value));
    }
  ;

/* ================================================================== */
/* string                                                             */
/* ================================================================== */

string_value
  : NAME {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::STRING,
        fhicl::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | DOTTED_NAME {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::STRING,
        fhicl::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | DSS_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::STRING,
        fhicl::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | SQUOTED_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::STRING,
        fhicl::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | DQUOTED_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::STRING,
        fhicl::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | CATCHALL_TOKEN {
      $$ = fhicl::extended_value(
        drv.in_prolog, fhicl::STRING,
        fhicl::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  ;

/* ================================================================== */
/* sequence                                                           */
/* ================================================================== */

sequence_list
  : /* empty */ { }
  | sequence_list_nonempty { $$ = std::move($1); }
  ;

sequence_list_nonempty
  : seq_element {
      fhicl::FHiCLDriver::seq_insert_value(std::move($1), $$);
    }
  | AT_SEQUENCE noskip_qualname {
      drv.seq_insert_sequence($2, $$, drv.make_src_info(@1.begin.line));
    }
  | sequence_list_nonempty COMMA seq_element {
      $$ = std::move($1);
      fhicl::FHiCLDriver::seq_insert_value(std::move($3), $$);
    }
  | sequence_list_nonempty COMMA AT_SEQUENCE noskip_qualname {
      $$ = std::move($1);
      drv.seq_insert_sequence($4, $$, drv.make_src_info(@3.begin.line));
    }
  ;

seq_element
  : value { $$ = std::move($1); }
  ;

/* ================================================================== */
/* table body (inline)                                                */
/* ================================================================== */

table_body
  : /* empty */ { }
  | table_body NAME binding value {
      $$ = std::move($1);
      fhicl::FHiCLDriver::map_insert_loc(
        $2, $3, $4, $$, drv.make_src_info(@2.begin.line));
    }
  | table_body NAME COLON ERASE {
      $$ = std::move($1);
      fhicl::FHiCLDriver::map_erase_loc(
        $2, $$, drv.make_src_info(@2.begin.line));
    }
  | table_body AT_TABLE noskip_qualname {
      $$ = std::move($1);
      drv.insert_table_in_table($3, $$, drv.make_src_info(@2.begin.line));
    }
  ;

%%

void
fhicl::bison::Parser::error(location_type const& loc, std::string const& msg)
{
  drv.report_error(loc.begin.line, loc.begin.column, msg);
}
