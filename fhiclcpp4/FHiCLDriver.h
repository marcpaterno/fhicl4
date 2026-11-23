#ifndef fhiclcpp4_FHiCLDriver_h
#define fhiclcpp4_FHiCLDriver_h
// ======================================================================
// FHiCLDriver — glue between a Bison/Flex FHiCL parser and
//               fhicl4::intermediate_table.
// ======================================================================

#include "fhiclcpp4/Protection.h"
#include "fhiclcpp4/detail/binding_modifier.h"
#include "fhiclcpp4/detail/canonical_value.h"
#include "fhiclcpp4/detail/document_source.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/extended_value.h"
#include "fhiclcpp4/intermediate_table.h"

#include <any>
#include <sstream>
#include <string>
#include <string_view>

#ifndef YY_TYPEDEF_YY_SCANNER_T
#define YY_TYPEDEF_YY_SCANNER_T
typedef void* yyscan_t;
#endif

namespace fhicl4 {

class FHiCLDriver {
public:
  intermediate_table tbl{};
  bool in_prolog{false};
  std::string current_source{};
  detail::document_source const* source{};
  std::string_view input_text{};
  std::string error_message{};
  bool parse_failed{false};
  int line{1}; // current scanner line, 1-based
  int column{1}; // current scanner column, 1-based

  // --- canonicalization ---------------------------------------------------

  static std::string
  canon_nil()
  {
    static std::string const cn(9, '\0');
    return cn;
  }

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
                            Protection p,
                            extended_value& v)
  {
    using std::max;
    if (v.protection == Protection::NONE) {
      v.protection = p;
    } else if (v.protection < p) {
      throw exception(error::protection_violation)
        << "Nested item " << name << " has protection "
        << to_string(v.protection)
        << (v.src_info.empty() ?
              "" :
              (std::string(" on ") + v.pretty_src_info()))
        << ", which is incompatible with an enclosing item's protection of "
        << to_string(p) << "\n";
    }

    if (v.tag == SEQUENCE) {
      std::size_t count = 0;
      for (auto& subv : extended_value::sequence_t(v)) {
        check_element_protections(
          name + '[' + std::to_string(count++) + ']',
          max(p, v.protection),
          subv);
      }
    } else if (v.tag == TABLE) {
      for (auto& [key, val] : extended_value::table_t(v)) {
        std::string sname(name);
        if (!sname.empty())
          sname.append(".");
        sname.append(key);
        check_element_protections(sname, max(p, v.protection), val);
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
            << "@table:: inserting " << n
            << " would increase protection\n";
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
    std::ostringstream oss;
    auto line_begin = std::size_t{};
    for (int current_line = 1; current_line < line; ++current_line) {
      auto const newline = input_text.find('\n', line_begin);
      if (newline == std::string::npos)
        break;
      line_begin = newline + 1;
    }
    auto line_end = input_text.find('\n', line_begin);
    if (line_end == std::string::npos)
      line_end = input_text.size();
    auto error_column = line_begin;
    while (error_column < line_end &&
           (input_text[error_column] == ' ' ||
            input_text[error_column] == '\t' ||
            input_text[error_column] == '\r')) {
      ++error_column;
    }
    column = error_column == line_end ?
               (column < 1 ? 1 : column) :
               static_cast<int>(error_column - line_begin + 1);
    auto const expanded_line = static_cast<std::size_t>(line);
    auto const reported_line = source ? source->source_line(expanded_line) :
                                        expanded_line;
    oss << make_src_info(line) << ": " << msg
        << " (detected at or near line " << reported_line << ", character "
        << column << ')'
        << (source ? source->include_trace(expanded_line) : std::string{})
        << "\n\n"
        << input_text.substr(line_begin, line_end - line_begin) << '\n'
        << std::string(static_cast<std::size_t>(column - 1), ' ') << '^';
    error_message += (error_message.empty() ? "" : "\n") + oss.str();
  }
}; // FHiCLDriver

} // namespace fhicl4
#endif /* fhiclcpp4_FHiCLDriver_h */
