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
 * complete symbols).  Populates a fhicl4::intermediate_table through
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
#include "fhiclcpp4/FHiCLDriver.h"
#include "fhiclcpp4/coding.h"
#include "fhiclcpp4/detail/binding_modifier.h"
#include "fhiclcpp4/extended_value.h"
#include "fhiclcpp4/Protection.h"
#include <optional>
#include <string>
#include <utility>

namespace fhicl4::bison {
  using atom_t = fhicl4::extended_value::atom_t;
  using complex_t = fhicl4::extended_value::complex_t;
  using sequence_t = fhicl4::extended_value::sequence_t;
  using table_t = fhicl4::extended_value::table_t;
  using binding_modifier = fhicl4::detail::binding_modifier;
  using expr_val = fhicl4::FHiCLDriver::expr_val;
  using source_pos = fhicl4::FHiCLDriver::source_pos;
  using unary_op = fhicl4::FHiCLDriver::unary_op;
  using mul_op = fhicl4::FHiCLDriver::mul_op;
  using add_op = fhicl4::FHiCLDriver::add_op;
}

namespace fhicl4::bison::detail {
  struct value_parse {
    extended_value result;
    int end_line{};
    int end_column{};
    bool mode_token_emitted{};
  };

  struct lookahead_filter;
}
}  /* end %code requires */

%code provides {
/* Defined in fhicl_scanner.ll. */
fhicl4::bison::Parser::symbol_type
fhicl_lex(yyscan_t scanner, fhicl4::FHiCLDriver& drv);

namespace fhicl4::bison::detail {
  struct lookahead_filter {
    std::optional<Parser::symbol_type> buffered{};
    bool has_prev_token{false};
    int prev_end_line{0};
    int brace_depth{0};
    Parser::symbol_kind_type prev_kind{Parser::symbol_kind::S_YYEMPTY};

    Parser::symbol_type
    next(yyscan_t scanner,
         fhicl4::FHiCLDriver& drv,
         bool allow_top_level_keys)
    {
      Parser::symbol_type cur =
        buffered ? std::move(*buffered) : fhicl_lex(scanner, drv);
      buffered.reset();

      if (cur.kind() == Parser::symbol_kind::S_LBRACE) {
        ++brace_depth;
      } else if (cur.kind() == Parser::symbol_kind::S_RBRACE &&
                 brace_depth > 0) {
        --brace_depth;
      }

      if (cur.kind() == Parser::symbol_kind::S_RAW_NAME) {
        Parser::symbol_type peek = fhicl_lex(scanner, drv);
        auto const pk = peek.kind();
        bool const starts_key =
          (allow_top_level_keys || brace_depth > 0) &&
          (pk == Parser::symbol_kind::S_COLON ||
           pk == Parser::symbol_kind::S_DOT ||
           pk == Parser::symbol_kind::S_LBRACKET ||
           pk == Parser::symbol_kind::S_PROTECT_IGNORE ||
           pk == Parser::symbol_kind::S_PROTECT_ERROR);
        auto name = cur.value.as<std::string>();
        auto const loc = cur.location;
        buffered.emplace(std::move(peek));

        bool const can_be_unit =
          (prev_kind == Parser::symbol_kind::S_STAR ||
           prev_kind == Parser::symbol_kind::S_SLASH ||
           (has_prev_token && loc.begin.line == prev_end_line));
        Parser::symbol_type out =
          starts_key ? Parser::make_KEY_NAME(std::move(name), loc) :
          can_be_unit ? Parser::make_UNIT_IDENT(std::move(name), loc) :
                        Parser::make_IDENT(std::move(name), loc);
        has_prev_token = true;
        prev_end_line = loc.end.line;
        prev_kind = out.kind();
        return out;
      }

      has_prev_token = true;
      prev_end_line = cur.location.end.line;
      prev_kind = cur.kind();
      return cur;
    }
  };
} // namespace fhicl4::bison::detail
}  /* end %code provides */

%code {
static fhicl4::bison::source_pos
pos_of(fhicl4::bison::location const& loc)
{
  return {loc.begin.line, loc.begin.column};
}

static fhicl4::bison::Parser::symbol_type
yylex(yyscan_t scanner,
      fhicl4::FHiCLDriver& drv,
      fhicl4::bison::detail::value_parse* single_value,
      fhicl4::bison::detail::lookahead_filter& filter)
{
  if (single_value && !std::exchange(single_value->mode_token_emitted, true)) {
    return fhicl4::bison::Parser::make_VALUE_INPUT(fhicl4::bison::location{});
  }
  return filter.next(scanner, drv, single_value == nullptr);
}
}

/* ---------- Bison declarations ---------- */
%define api.namespace {fhicl4::bison}
%define api.parser.class {Parser}
%define api.value.type variant
%define api.token.constructor
%define api.location.file none
%define parse.assert
%locations
%expect 0

%param { yyscan_t scanner }
%param { fhicl4::FHiCLDriver& drv }
%param { fhicl4::bison::detail::value_parse* single_value }
%param { fhicl4::bison::detail::lookahead_filter& filter }

/* ---------- terminal symbols ---------- */
%token VALUE_INPUT
%token <std::string> RAW_NAME
%token <std::string> KEY_NAME
%token <std::string> IDENT
%token <std::string> UNIT_IDENT
%token <std::string> BOOL_TOKEN
%token <std::string> INFINITY_TOKEN
%token <std::string> REAL_TOKEN
%token <std::string> UINT_TOKEN
%token <std::string> HEX_TOKEN
%token <std::string> BIN_TOKEN
%token <std::string> SQUOTED_TOKEN
%token <std::string> DQUOTED_TOKEN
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
%token PLUS MINUS STAR SLASH CARET

/* ---------- non-terminal types ---------- */
%type <std::string>      plain_ident
%type <std::string>      qualname_member
%type <std::string>      qualname
%type <std::string>      noskip_qualname
%type <extended_value>   value
%type <expr_val>         add_expr
%type <expr_val>         mul_expr
%type <expr_val>         unary_expr
%type <expr_val>         primary_qty
%type <expr_val>         pow_val
%type <expr_val>         atom_val
%type <expr_val>         rhs_factor
%type <expr_val>         unit_power
%type <int>              signed_int
%type <extended_value>   string_value
%type <complex_t>        complex
%type <sequence_t>       sequence_list
%type <sequence_t>       sequence_list_nonempty
%type <extended_value>   seq_element
%type <table_t>          table_body
%type <binding_modifier> binding_modifier
%type <binding_modifier> binding

%%
input
  : document
  | VALUE_INPUT value {
      single_value->result = std::move($2);
      single_value->end_line = @2.end.line;
      single_value->end_column = @2.end.column;
      YYACCEPT;
    }
  ;

/* ================================================================== */
/* document                                                           */
/* ================================================================== */

document
  : prologs body
  ;

prologs
  : %empty
  | prologs prolog
  ;

prolog
  : BEGIN_PROLOG { drv.in_prolog = true; }
    prolog_entries
    END_PROLOG   { drv.in_prolog = false; }
  ;

prolog_entries
  : %empty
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
  : %empty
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

plain_ident
  : IDENT                             { $$ = std::move($1); }
  | UNIT_IDENT                        { $$ = std::move($1); }
  ;

qualname_member
  : KEY_NAME                          { $$ = std::move($1); }
  | plain_ident                       { $$ = std::move($1); }
  | DOTTED_NAME                       { $$ = std::move($1); }
  ;

qualname
  : KEY_NAME                          { $$ = std::move($1); }
  | DOTTED_NAME                       { $$ = std::move($1); }
  | qualname DOT qualname_member      { $$ = std::move($1);
                                        $$.append(".").append($3); }
  | qualname LBRACKET UINT_TOKEN RBRACKET
                                      { $$ = std::move($1);
                                        $$.append("[").append($3).append("]"); }
  ;

/* noskip_qualname — used after @local:: etc. where the scanner has
   already consumed the prefix and the name follows without whitespace. */
noskip_qualname
  : qualname_member                   { $$ = std::move($1); }
  | noskip_qualname DOT qualname_member
                                      { $$ = std::move($1);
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
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::NIL,
        fhicl4::detail::encode(nullptr),
        drv.make_src_info(@1.begin.line));
    }
  | BOOL_TOKEN {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::BOOL, atom_t(std::move($1)),
        drv.make_src_info(@1.begin.line));
    }
  | add_expr {
      $$ = drv.expr_to_value(pos_of(@1), std::move($1));
    }
  | complex {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::COMPLEX, std::move($1),
        drv.make_src_info(@1.begin.line));
    }
  | string_value { $$ = std::move($1); }
  | AT_DB noskip_qualname {
      $$ = drv.db_lookup($2, drv.make_src_info(@1.begin.line));
    }
  | AT_ID DBID_TOKEN {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::TABLEID, atom_t(std::move($2)),
        drv.make_src_info(@1.begin.line));
    }
  | LBRACKET sequence_list RBRACKET {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::SEQUENCE, std::move($2),
        drv.make_src_info(@1.begin.line));
    }
  | LBRACE table_body RBRACE {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::TABLE, std::move($2),
        drv.make_src_info(@1.begin.line));
    }
  ;

/* ================================================================== */
/* numbers, quantities, and arithmetic expressions                    */
/* ================================================================== */

add_expr
  : mul_expr { $$ = std::move($1); }
  | add_expr PLUS mul_expr {
      $$ = drv.eval_add(pos_of(@2), add_op::plus, std::move($1), std::move($3));
    }
  | add_expr MINUS mul_expr {
      $$ = drv.eval_add(
        pos_of(@2), add_op::minus, std::move($1), std::move($3));
    }
  ;

mul_expr
  : unary_expr { $$ = std::move($1); }
  | mul_expr STAR rhs_factor {
      $$ = drv.eval_mul(pos_of(@2), mul_op::mul, std::move($1), std::move($3));
    }
  | mul_expr SLASH rhs_factor {
      $$ = drv.eval_mul(pos_of(@2), mul_op::div, std::move($1), std::move($3));
    }
  ;

unary_expr
  : primary_qty { $$ = std::move($1); }
  | PLUS unary_expr {
      $$ = drv.eval_unary(pos_of(@1), unary_op::plus, std::move($2));
    }
  | MINUS unary_expr {
      $$ = drv.eval_unary(pos_of(@1), unary_op::minus, std::move($2));
    }
  ;

primary_qty
  : pow_val { $$ = std::move($1); }
  | pow_val unit_power {
      $$ = drv.eval_mul(pos_of(@2), mul_op::mul, std::move($1), std::move($2));
    }
  ;

pow_val
  : atom_val { $$ = std::move($1); }
  | atom_val CARET signed_int {
      $$ = drv.eval_pow(pos_of(@2), std::move($1), $3);
    }
  ;

atom_val
  : UINT_TOKEN {
      $$ = fhicl4::FHiCLDriver::scalar_literal_expr(
        fhicl4::FHiCLDriver::canon_num($1));
    }
  | REAL_TOKEN {
      $$ = fhicl4::FHiCLDriver::scalar_literal_expr(std::move($1));
    }
  | HEX_TOKEN {
      $$ = fhicl4::FHiCLDriver::scalar_literal_expr(std::move($1));
    }
  | BIN_TOKEN {
      $$ = fhicl4::FHiCLDriver::scalar_literal_expr(std::move($1));
    }
  | INFINITY_TOKEN {
      $$ = fhicl4::FHiCLDriver::scalar_literal_expr(std::move($1));
    }
  | LPAREN add_expr RPAREN {
      drv.resolve_passthrough(pos_of(@2), $2);
      $$ = std::move($2);
    }
  | AT_LOCAL noskip_qualname {
      expr_val ev{};
      ev.passthrough = drv.local_lookup($2, drv.make_src_info(@1.begin.line));
      $$ = std::move(ev);
    }
  ;

rhs_factor
  : unary_expr { $$ = std::move($1); }
  | unit_power { $$ = std::move($1); }
  ;

unit_power
  : UNIT_IDENT {
      $$ = drv.lookup_unit(pos_of(@1), $1);
    }
  | UNIT_IDENT CARET signed_int {
      auto u = drv.lookup_unit(pos_of(@1), $1);
      $$ = drv.eval_pow(pos_of(@2), std::move(u), $3);
    }
  ;

signed_int
  : UINT_TOKEN {
      $$ = drv.parse_signed_int(pos_of(@1), $1, false);
    }
  | PLUS UINT_TOKEN {
      $$ = drv.parse_signed_int(pos_of(@2), $2, false);
    }
  | MINUS UINT_TOKEN {
      $$ = drv.parse_signed_int(pos_of(@2), $2, true);
    }
  ;

/* ================================================================== */
/* complex number                                                     */
/* ================================================================== */

complex
  : LPAREN add_expr COMMA add_expr RPAREN {
      drv.resolve_passthrough(pos_of(@2), $2);
      drv.resolve_passthrough(pos_of(@4), $4);
      if ($2.has_unit || $4.has_unit) {
        drv.fail(pos_of(@1),
                 "complex literal components must be unitless numbers");
      }
      $$ = complex_t(drv.format_scalar_expr(pos_of(@2), $2),
                     drv.format_scalar_expr(pos_of(@4), $4));
    }
  ;

/* ================================================================== */
/* string                                                             */
/* ================================================================== */

string_value
  : plain_ident {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::STRING,
        fhicl4::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | DOTTED_NAME {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::STRING,
        fhicl4::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | SQUOTED_TOKEN {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::STRING,
        fhicl4::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | DQUOTED_TOKEN {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::STRING,
        fhicl4::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  | CATCHALL_TOKEN {
      $$ = fhicl4::extended_value(
        drv.in_prolog, fhicl4::STRING,
        fhicl4::FHiCLDriver::canon_str($1),
        drv.make_src_info(@1.begin.line));
    }
  ;

/* ================================================================== */
/* sequence                                                           */
/* ================================================================== */

sequence_list
  : %empty { }
  | sequence_list_nonempty { $$ = std::move($1); }
  ;

sequence_list_nonempty
  : seq_element {
      fhicl4::FHiCLDriver::seq_insert_value(std::move($1), $$);
    }
  | AT_SEQUENCE noskip_qualname {
      drv.seq_insert_sequence($2, $$, drv.make_src_info(@1.begin.line));
    }
  | sequence_list_nonempty COMMA seq_element {
      $$ = std::move($1);
      fhicl4::FHiCLDriver::seq_insert_value(std::move($3), $$);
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
  : %empty { }
  | table_body KEY_NAME binding value {
      $$ = std::move($1);
      fhicl4::FHiCLDriver::map_insert_loc(
        $2, $3, $4, $$, drv.make_src_info(@2.begin.line));
    }
  | table_body KEY_NAME COLON ERASE {
      $$ = std::move($1);
      fhicl4::FHiCLDriver::map_erase_loc(
        $2, $$, drv.make_src_info(@2.begin.line));
    }
  | table_body AT_TABLE noskip_qualname {
      $$ = std::move($1);
      drv.insert_table_in_table($3, $$, drv.make_src_info(@2.begin.line));
    }
  ;

%%

void
fhicl4::bison::Parser::error(location_type const& loc, std::string const& msg)
{
  if (drv.pending_lex_error && drv.pending_lex_error->pos == pos_of(loc)) {
    std::string const custom = std::move(drv.pending_lex_error->message);
    drv.pending_lex_error.reset();
    drv.report_error(loc.begin.line, loc.begin.column, custom);
    return;
  }
  drv.report_error(loc.begin.line, loc.begin.column, msg);
}
