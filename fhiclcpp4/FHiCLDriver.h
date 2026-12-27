#ifndef fhiclcpp4_FHiCLDriver_h
#define fhiclcpp4_FHiCLDriver_h
// ======================================================================
// FHiCLDriver — glue between a Bison/Flex FHiCL parser and
//               fhicl4::intermediate_table.
// ======================================================================

#include "fhiclcpp4/Protection.h"
#include "fhiclcpp4/coding.h"
#include "fhiclcpp4/detail/binding_modifier.h"
#include "fhiclcpp4/detail/canonical_value.h"
#include "fhiclcpp4/detail/document_source.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/extended_value.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/unit_system.h"

#include <algorithm>
#include <any>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#ifndef YY_TYPEDEF_YY_SCANNER_T
#define YY_TYPEDEF_YY_SCANNER_T
typedef void* yyscan_t;
#endif

namespace fhicl4 {

  class FHiCLDriver {
  public:
    struct parse_abort {};

    struct source_pos {
      int line{};
      int column{};

      bool operator==(source_pos const&) const = default;
    };

    enum class unary_op { plus, minus };
    enum class mul_op { mul, div };
    enum class add_op { plus, minus };

    struct lex_error {
      source_pos pos{};
      std::string message{};
    };

    struct expr_val {
      scaled_number mag{};
      dimension_vec dim{};
      bool has_unit{false};
      std::string canonical_atom{};
      std::optional<extended_value> passthrough{};
    };

    static unit_system const&
    empty_units()
    {
      static unit_system const empty{};
      return empty;
    }

    intermediate_table tbl{};
    unit_system const* units{&empty_units()};
    bool in_prolog{false};
    std::string current_source{};
    detail::document_source const* source{};
    std::string error_message{};
    std::optional<lex_error> pending_lex_error{};
    bool parse_failed{false};
    int line{1};   // current scanner line, 1-based
    int column{1}; // current scanner column, 1-based

    // --- canonicalization ---------------------------------------------------

    static std::string
    canon_inf(std::string const& inf)
    {
      return inf[0] == 'i' ? ('+' + inf) : inf;
    }

    static std::string
    canon_num(std::string const& num)
    {
      std::string result;
      if (detail::canonical_number(num, result))
        return result;
      throw exception(error::parse_error)
        << "'" << num << "' is not representable as a canonical number.";
    }

    static std::string
    canon_str(std::string const& str)
    {
      std::string result;
      if (detail::canonical_string(str, result))
        return result;
      throw exception(error::parse_error)
        << str << " is not representable as a canonical string.\n"
        << "It is likely you have an unescaped (or incorrectly escaped) "
           "character.";
    }

    // --- protection ---------------------------------------------------------

    static void
    check_element_protections(std::string const& name,
                              Protection const p,
                              extended_value const& v)
    {
      if (v.protection != Protection::NONE && v.protection < p) {
        throw exception(error::protection_violation)
          << "Nested item " << name << " has protection "
          << to_string(v.protection)
          << (v.src_info.empty() ? "" :
                                   (std::string(" on ") + v.pretty_src_info()))
          << ", which is incompatible with an enclosing item's protection of "
          << to_string(p) << "\n";
      }

      auto const effective = std::max(p, v.protection);
      if (v.tag == SEQUENCE) {
        std::size_t count = 0;
        for (auto const& subv :
             std::any_cast<extended_value::sequence_t const&>(v.value)) {
          check_element_protections(
            name + '[' + std::to_string(count++) + ']', effective, subv);
        }
      } else if (v.tag == TABLE) {
        for (auto const& [key, val] :
             std::any_cast<extended_value::table_t const&>(v.value)) {
          std::string sname(name);
          if (!sname.empty())
            sname.append(".");
          sname.append(key);
          check_element_protections(sname, effective, val);
        }
      }
    }

    static void
    set_protection(std::string const& name,
                   detail::binding_modifier m,
                   extended_value& v)
    {
      if (m == detail::binding_modifier::NONE)
        return;
      v.protection = static_cast<Protection>(m);
      if (v.is_a(SEQUENCE) || v.is_a(TABLE))
        check_element_protections(name, v.protection, v);
    }

    // --- inline-table helpers -----------------------------------------------

    static void
    map_insert(std::string const& name,
               detail::binding_modifier m,
               extended_value& value,
               extended_value::table_t& t)
    {
      set_protection(name, m, value);
      auto const i = t.find(name);
      if (i != t.end()) {
        if (value.protection > i->second.protection) {
          throw exception(error::protection_violation)
            << "Inserting name " << name << " would increase protection from "
            << to_string(i->second.protection) << " to "
            << to_string(value.protection) << "\n(previous definition on "
            << i->second.pretty_src_info() << ")\n";
        }
        switch (i->second.protection) {
        case Protection::NONE:
          break;
        case Protection::PROTECT_IGNORE:
          return;
        case Protection::PROTECT_ERROR:
          throw exception(error::protection_violation)
            << '"' << name << "\" is protected on "
            << i->second.pretty_src_info() << '\n';
        }
      }
      t[name] = value;
    }

    static void
    map_erase(std::string const& name, extended_value::table_t& t)
    {
      auto const i = t.find(name);
      if (i == t.end())
        return;
      switch (i->second.protection) {
      case Protection::NONE:
        t.erase(name);
        return;
      case Protection::PROTECT_IGNORE:
        return;
      case Protection::PROTECT_ERROR:
        throw exception(error::protection_violation)
          << "Unable to erase " << name << " due to protection.\n";
      }
    }

    static void
    map_insert_loc(std::string const& name,
                   detail::binding_modifier m,
                   extended_value& value,
                   extended_value::table_t& t,
                   std::string const& src)
    try {
      map_insert(name, m, value, t);
    }
    catch (exception& e) {
      throw exception(error::parse_error, "Error in assignment:", e)
        << " at " << src << '\n';
    }

    static void
    map_erase_loc(std::string const& name,
                  extended_value::table_t& t,
                  std::string const& src)
    try {
      map_erase(name, t);
    }
    catch (exception& e) {
      throw exception(error::parse_error, "Error in erase attempt:", e)
        << " at " << src << '\n';
    }

    static void
    seq_insert_value(extended_value xval, extended_value::sequence_t& v)
    {
      xval.protection = Protection::NONE;
      v.emplace_back(std::move(xval));
    }

    // --- document-level insertion -------------------------------------------

    void
    tbl_insert(std::string const& name,
               detail::binding_modifier m,
               extended_value& value,
               std::string const& src)
    try {
      set_protection(name, m, value);
      tbl.insert(name, value);
    }
    catch (exception& e) {
      throw exception(error::parse_error, "Error in assignment:", e)
        << " at " << src << '\n';
    }

    void
    tbl_erase(std::string const& name, std::string const& src)
    try {
      tbl.erase(name, in_prolog);
    }
    catch (exception& e) {
      throw exception(error::parse_error, "Error in erase attempt:", e)
        << " at " << src << '\n';
    }

    // --- @local:: -----------------------------------------------------------

    extended_value
    local_lookup(std::string const& name, std::string const& src)
    {
      extended_value result = tbl.find(name);
      result.set_prolog(in_prolog);
      result.set_src_info(src);
      result.reset_protection();
      return result;
    }

    // --- @db:: --------------------------------------------------------------

    [[noreturn]] extended_value
    db_lookup(std::string const& /*name*/, std::string const& /*src*/)
    {
      throw exception(error::unimplemented, "Database lookup error")
        << "\nFHiCL-cpp database lookup not yet available.\n";
    }

    // --- @table:: (document level) ------------------------------------------

    void
    insert_table(std::string const& name, std::string const& src)
    {
      extended_value const xval = local_lookup(name, src);
      if (!xval.is_a(TABLE)) {
        throw exception(error::type_mismatch, "@table::")
          << "key \"" << name << "\" does not refer to a table\n";
      }
      for (auto const& [n, v] :
           std::any_cast<extended_value::table_t const&>(xval.value)) {
        auto element = v;
        element.set_prolog(in_prolog);
        element.set_src_info(src);
        tbl.insert(n, std::move(element));
      }
    }

    // --- @table:: (inline table level) --------------------------------------

    void
    insert_table_in_table(std::string const& name,
                          extended_value::table_t& t,
                          std::string const& src)
    {
      extended_value const xval = local_lookup(name, src);
      if (!xval.is_a(TABLE)) {
        throw exception(error::type_mismatch, "@table::")
          << "key \"" << name << "\" does not refer to a table\n";
      }
      for (auto const& [n, v] :
           std::any_cast<extended_value::table_t const&>(xval.value)) {
        auto& element = t[n];
        if (!element.is_a(UNKNOWN)) {
          if (v.protection > element.protection)
            throw exception(error::protection_violation)
              << "@table:: inserting " << n << " would increase protection\n";
          switch (element.protection) {
          case Protection::NONE:
            break;
          case Protection::PROTECT_IGNORE:
            continue;
          case Protection::PROTECT_ERROR:
            throw exception(error::protection_violation)
              << "@table:: " << n << " would violate protection\n";
          }
        }
        element = v;
        element.set_prolog(in_prolog);
        element.set_src_info(src);
      }
    }

    // --- @sequence:: --------------------------------------------------------

    void
    seq_insert_sequence(std::string const& name,
                        extended_value::sequence_t& v,
                        std::string const& src)
    {
      extended_value const xval = local_lookup(name, src);
      if (!xval.is_a(SEQUENCE)) {
        throw exception(error::type_mismatch, "@sequence::")
          << "key \"" << name << "\" does not refer to a sequence\n";
      }
      auto const& incoming =
        std::any_cast<extended_value::sequence_t const&>(xval.value);
      auto it = v.insert(v.end(), incoming.cbegin(), incoming.cend());
      for (auto const e = v.end(); it != e; ++it) {
        it->protection = Protection::NONE;
        it->set_prolog(in_prolog);
        it->set_src_info(src);
      }
    }

    // --- source info --------------------------------------------------------

    std::string
    make_src_info(int line) const
    {
      if (source && line > 0)
        return source->source_info(static_cast<std::size_t>(line));
      return current_source + ":" + std::to_string(line);
    }

    // --- error reporting ----------------------------------------------------

    void
    report_error(int line, int column, std::string const& msg)
    {
      parse_failed = true;
      if (!error_message.empty())
        error_message += '\n';
      error_message += make_src_info(line) + ": " + msg;
      auto const safe_column =
        static_cast<std::size_t>(column < 1 ? 1 : column);
      if (source) {
        error_message += source->diagnostic_context(
          static_cast<std::size_t>(line), safe_column);
      } else {
        error_message += " (detected at or near line " + std::to_string(line) +
                         ", character " + std::to_string(safe_column) +
                         ")\n\n\n" + std::string(safe_column - 1, ' ') + '^';
      }
    }

    [[noreturn]] void
    fail(source_pos pos, std::string const& msg)
    {
      report_error(pos.line, pos.column, msg);
      throw parse_abort{};
    }

    // --- numeric & quantity helpers -----------------------------------------

    // Converts an already-canonicalized FHiCL number string into scaled_number
    // while preserving exact base-10 scaling for <= 15 significant digits.
    static scaled_number
    canonical_to_scaled_number(std::string_view canon)
    {
      if (canon.empty() || canon == "0") {
        return {0.0, 0};
      }
      if (canon == "+infinity") {
        return {std::numeric_limits<double>::infinity(), 0};
      }
      if (canon == "-infinity") {
        return {-std::numeric_limits<double>::infinity(), 0};
      }

      bool const neg = canon.front() == '-';
      if (neg) {
        canon.remove_prefix(1);
      }

      long long exp10 = 0;
      if (auto const epos = canon.find('e'); epos != canon.npos) {
        std::string const exp_str{canon.substr(epos + 1)};
        exp10 = std::strtoll(exp_str.c_str(), nullptr, 10);
        canon = canon.substr(0, epos);
      }

      std::string digits;
      if (auto const dpos = canon.find('.'); dpos != canon.npos) {
        auto const frac = canon.substr(dpos + 1);
        exp10 -= static_cast<long long>(frac.size());
        digits.assign(canon.substr(0, dpos));
        digits.append(frac);
      } else {
        digits.assign(canon);
      }

      auto const last = digits.find_last_not_of('0');
      if (last == digits.npos) {
        return {0.0, 0};
      }
      exp10 += static_cast<long long>(digits.size() - 1 - last);
      digits.resize(last + 1);

      if (digits.size() <= 15 && exp10 >= 0 &&
          digits.size() + static_cast<std::size_t>(exp10) <= 15) {
        digits.append(static_cast<std::size_t>(exp10), '0');
        exp10 = 0;
      }

      if (digits.size() <= 15 && exp10 >= -1000000 && exp10 <= 1000000) {
        std::uint64_t u{};
        std::from_chars(digits.data(), digits.data() + digits.size(), u);
        double const f = neg ? -static_cast<double>(u) : static_cast<double>(u);
        return {f, static_cast<int>(exp10)};
      }

      std::string mant;
      if (neg) {
        mant.push_back('-');
      }
      mant.push_back(digits.front());
      if (digits.size() > 1) {
        mant.push_back('.');
        mant.append(digits.substr(1));
      }
      double const f = std::strtod(mant.c_str(), nullptr);
      long long const total_exp =
        exp10 + static_cast<long long>(digits.size()) - 1;
      if (total_exp > 1000000) {
        return {neg ? -std::numeric_limits<double>::infinity() :
                      std::numeric_limits<double>::infinity(),
                0};
      }
      if (total_exp < -1000000) {
        return {0.0, 0};
      }
      return {f, static_cast<int>(total_exp)};
    }

    static expr_val
    scalar_literal_expr(std::string canon_str)
    {
      scaled_number const mag = canonical_to_scaled_number(canon_str);
      return expr_val{mag, {}, false, std::move(canon_str), std::nullopt};
    }

    expr_val
    lookup_unit(source_pos pos, std::string const& sym)
    {
      auto const def = units->lookup(sym);
      if (!def) {
        fail(pos, "unknown unit '" + sym + "'");
      }
      bool const has_u = !def->dim.empty();
      return expr_val{def->scale, def->dim, has_u, {}, std::nullopt};
    }

    void
    resolve_passthrough(source_pos pos, expr_val& e)
    {
      if (!e.passthrough) {
        return;
      }
      extended_value const xv = std::move(*e.passthrough);
      e.passthrough.reset();
      if (xv.is_a(QUANTITY)) {
        auto const* q = as_quantity(xv.value);
        if (!q) {
          fail(pos, "invalid quantity value in @local:: expression");
        }
        e.mag = q->mag;
        e.dim = q->dim;
        e.has_unit = !q->dim.empty();
        e.canonical_atom.clear();
        return;
      }
      if (xv.is_a(NUMBER)) {
        auto const& atom =
          std::any_cast<extended_value::atom_t const&>(xv.value);
        e.mag = canonical_to_scaled_number(atom);
        e.dim = {};
        e.has_unit = false;
        e.canonical_atom = atom;
        return;
      }
      fail(pos,
           "@local:: value in arithmetic or unit expression is neither a "
           "number nor a quantity");
    }

    int
    parse_signed_int(source_pos pos, std::string_view digits, bool neg)
    {
      long long v = 0;
      auto const [ptr, ec] =
        std::from_chars(digits.data(), digits.data() + digits.size(), v);
      if (ec != std::errc{} || ptr != digits.data() + digits.size() ||
          v > static_cast<long long>(std::numeric_limits<int>::max())) {
        fail(pos,
             "integer exponent out of range: '" + std::string{digits} + "'");
      }
      int const iv = static_cast<int>(v);
      return neg ? -iv : iv;
    }

    expr_val
    eval_unary(source_pos pos, unary_op op, expr_val e)
    {
      resolve_passthrough(pos, e);
      if (op == unary_op::plus) {
        return e;
      }
      e.mag = e.mag.negate();
      if (!e.has_unit && !e.canonical_atom.empty()) {
        if (e.canonical_atom == "0") {
          // -0 remains canonical "0"
        } else if (e.canonical_atom == "+infinity") {
          e.canonical_atom = "-infinity";
        } else if (e.canonical_atom == "-infinity") {
          e.canonical_atom = "+infinity";
        } else if (e.canonical_atom.front() == '-') {
          e.canonical_atom.erase(0, 1);
        } else {
          e.canonical_atom.insert(0, 1, '-');
        }
      }
      return e;
    }

    expr_val
    eval_pow(source_pos pos, expr_val base, int exp)
    {
      resolve_passthrough(pos, base);
      try {
        scaled_number const m = base.mag.pow(exp);
        if (std::isnan(m.factor)) {
          fail(pos, "exponentiation expression produced NaN");
        }
        dimension_vec const d = base.dim.pow(exp);
        bool const has_u = base.has_unit && !d.empty();
        return expr_val{m, d, has_u, {}, std::nullopt};
      }
      catch (exception const& ex) {
        fail(pos, ex.what());
      }
    }

    expr_val
    eval_mul(source_pos pos, mul_op op, expr_val a, expr_val b)
    {
      resolve_passthrough(pos, a);
      resolve_passthrough(pos, b);
      try {
        scaled_number const m =
          (op == mul_op::mul) ? (a.mag * b.mag) : (a.mag / b.mag);
        if (std::isnan(m.factor)) {
          fail(pos, "arithmetic expression produced NaN");
        }
        dimension_vec const d =
          (op == mul_op::mul) ? (a.dim * b.dim) : (a.dim / b.dim);
        bool const has_u = (a.has_unit || b.has_unit) && !d.empty();
        return expr_val{m, d, has_u, {}, std::nullopt};
      }
      catch (exception const& ex) {
        fail(pos, ex.what());
      }
    }

    expr_val
    eval_add(source_pos pos, add_op op, expr_val a, expr_val b)
    {
      resolve_passthrough(pos, a);
      resolve_passthrough(pos, b);
      if (a.has_unit != b.has_unit || a.dim != b.dim) {
        std::string const lhs_desc =
          a.has_unit ? ("'" + units->format_dimension(a.dim) + "'") :
                       "dimensionless number";
        std::string const rhs_desc =
          b.has_unit ? ("'" + units->format_dimension(b.dim) + "'") :
                       "dimensionless number";
        char const sym = (op == add_op::plus) ? '+' : '-';
        fail(pos,
             std::string("incompatible dimensions in '") + sym +
               "': " + lhs_desc + " vs " + rhs_desc);
      }
      scaled_number const m =
        (op == add_op::plus) ? (a.mag + b.mag) : (a.mag - b.mag);
      if (std::isnan(m.factor)) {
        fail(pos, "arithmetic expression produced NaN");
      }
      return expr_val{m, std::move(a.dim), a.has_unit, {}, std::nullopt};
    }

    std::string
    format_scalar_expr(source_pos pos, expr_val const& e)
    {
      if (!e.canonical_atom.empty()) {
        return e.canonical_atom;
      }
      double const val = e.mag.to_double();
      if (std::isnan(val)) {
        fail(pos, "scalar arithmetic expression produced NaN");
      }
      if (std::isinf(val)) {
        return val > 0 ? "+infinity" : "-infinity";
      }
      std::string const raw = format_canonical_number(val);
      std::string canon;
      if (!detail::canonical_number(raw, canon)) {
        fail(pos, "unable to canonicalize scalar expression result");
      }
      return canon;
    }

    extended_value
    expr_to_value(source_pos pos, expr_val e)
    {
      if (e.passthrough) {
        return std::move(*e.passthrough);
      }
      std::string src = make_src_info(pos.line);
      if (e.has_unit) {
        double const factor_check = e.mag.factor;
        if (std::isnan(factor_check)) {
          fail(pos, "quantity expression produced NaN");
        }
        quantity_value const qv = units->make_quantity(e.mag, std::move(e.dim));
        return extended_value{
          in_prolog, QUANTITY, detail::encode(qv), std::move(src)};
      }
      std::string atom = format_scalar_expr(pos, e);
      return extended_value{in_prolog, NUMBER, std::move(atom), std::move(src)};
    }
  }; // FHiCLDriver

} // namespace fhicl4
#endif /* fhiclcpp4_FHiCLDriver_h */
