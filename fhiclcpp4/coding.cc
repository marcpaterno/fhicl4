// ======================================================================
//
// coding
//
// ======================================================================

#include "fhiclcpp4/coding.h"

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/ParameterSetRegistry.h"
#include "fhiclcpp4/detail/canonical_value.h"

#include <cstddef>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string_view>

using namespace fhicl4;
using namespace fhicl4::detail;

using boost::lexical_cast;
using boost::numeric_cast;
using std::any;
using std::any_cast;

// ======================================================================

namespace fhicl4::detail {
  // Defined only in this translation unit so std::any{nil_t{}} /
  // std::any{stored_quantity{...}} and their type checks always share
  // libfhiclcpp4's type_info (see ADR 0005).
  struct nil_t {};

  struct stored_quantity {
    quantity_value value;
  };
}

static inline ps_atom_t
literal_true()
{
  static std::string literal_true("true");
  return literal_true;
}

static inline ps_atom_t
literal_false()
{
  static std::string literal_false("false");
  return literal_false;
}

static inline ps_atom_t
literal_infinity()
{
  static std::string literal_infinity("infinity");
  return literal_infinity;
}

static void
atom_rep(any const& a, std::string& result)
{
  if (is_table(a))
    throw fhicl4::exception(type_mismatch, "can't obtain atom from table");
  if (is_sequence(a))
    throw fhicl4::exception(type_mismatch, "can't obtain atom from sequence");
  if (is_nil(a))
    throw fhicl4::exception(type_mismatch, "can't obtain atom from nil");
  if (fhicl4::is_quantity(a))
    throw fhicl4::exception(type_mismatch,
                            "can't obtain untyped atom from quantity");

  result = any_cast<std::string>(a);
}

// ----------------------------------------------------------------------

bool
fhicl4::detail::is_nil(std::any const& val)
{
  return val.type() == typeid(nil_t);
}

bool
fhicl4::is_quantity(std::any const& val)
{
  return val.type() == typeid(stored_quantity);
}

fhicl4::quantity_value const*
fhicl4::as_quantity(std::any const& val)
{
  if (auto const* stored = std::any_cast<stored_quantity const>(&val)) {
    return &stored->value;
  }
  return nullptr;
}

bool
fhicl4::is_bare_zero(std::any const& val)
{
  if (val.type() != typeid(std::string)) {
    return false;
  }
  return std::any_cast<std::string const&>(val) == "0";
}

std::optional<double>
fhicl4::as_bare_number(std::any const& val)
{
  if (val.type() != typeid(std::string)) {
    return std::nullopt;
  }
  auto const& raw = std::any_cast<std::string const&>(val);
  if (raw.empty() || raw.front() == '"' || raw.front() == '\'') {
    return std::nullopt;
  }
  extended_value xval;
  std::string unparsed;
  if (!parse_complete_value(raw, xval, unparsed) || !xval.is_a(NUMBER)) {
    return std::nullopt;
  }
  auto const& atom = extended_value::atom_t(xval);
  if (atom == '+' + literal_infinity()) {
    return +std::numeric_limits<double>::infinity();
  }
  if (atom == '-' + literal_infinity()) {
    return -std::numeric_limits<double>::infinity();
  }
  return lexical_cast<double>(atom);
}

std::string
fhicl4::describe_value(std::any const& val)
{
  if (is_nil(val)) {
    return "@nil";
  }
  if (is_table(val)) {
    return "table";
  }
  if (is_sequence(val)) {
    return "sequence";
  }
  if (auto const* q = as_quantity(val)) {
    return "quantity (" + q->canonical_text + ")";
  }
  if (val.type() == typeid(std::string)) {
    auto const& raw = std::any_cast<std::string const&>(val);
    if (!raw.empty() && raw.front() == '"') {
      return "string (" + raw + ")";
    }
    if (raw == literal_true() || raw == literal_false()) {
      return "bool (" + raw + ")";
    }
    if (!raw.empty() && raw.front() == '(') {
      return "complex " + raw;
    }
    if (as_bare_number(val).has_value()) {
      return "bare number (" + raw + ")";
    }
    return "atom (" + raw + ")";
  }
  return "unknown value";
}

bool
fhicl4::detail::parse_complete_value(std::string const& input,
                                     extended_value& value,
                                     std::string& unparsed)
{
  if (!parse_value_string(input, value, unparsed)) {
    return false;
  }

  // Preserve the conversion contract: comments in the suffix need an EOL.
  std::string_view rest{unparsed};
  while (true) {
    auto const start = rest.find_first_not_of(" \t\r\n\f\v");
    if (start == rest.npos) {
      return true;
    }
    rest.remove_prefix(start);
    if (!rest.starts_with('#') && !rest.starts_with("//")) {
      return false;
    }
    auto const newline = rest.find_first_of("\r\n");
    if (newline == rest.npos) {
      return false;
    }
    rest.remove_prefix(newline + 1);
  }
}

ps_atom_t // string (with quotes)
fhicl4::detail::encode(std::string const& value)
{
  bool is_quoted = value.size() >= 2 && value[0] == value.end()[-1] &&
                   (value[0] == '\"' || value[0] == '\'');

  std::string const& str = is_quoted ? value : '\'' + value + '\'';

  extended_value xval;
  std::string unparsed;
  if (!parse_complete_value(str, xval, unparsed) || !xval.is_a(STRING))
    throw fhicl4::exception(type_mismatch, "error in input string:\n")
      << str << "\nat or before:\n"
      << unparsed;

  return extended_value::atom_t(xval);
}

ps_atom_t // string (with quotes)
fhicl4::detail::encode(char const* value)
{
  return encode(std::string(value));
}

std::any // nil
fhicl4::detail::encode(std::nullptr_t)
{
  return std::any{nil_t{}};
}

std::any // quantity
fhicl4::detail::encode(quantity_value const& value)
{
  quantity_value normalized = value;
  if (normalized.canonical_text.empty()) {
    unit_system const fallback;
    normalized.canonical_text =
      fallback.format_quantity(normalized.mag, normalized.dim);
  }
  return std::any{stored_quantity{std::move(normalized)}};
}

ps_atom_t // bool
fhicl4::detail::encode(bool value)
{
  return value ? literal_true() : literal_false();
}

ParameterSetID // table
fhicl4::detail::encode(ParameterSet const& value)
{
  return ParameterSetRegistry::put(value);
}

ps_atom_t // unsigned
fhicl4::detail::encode(std::uintmax_t value)
{
  std::string result = lexical_cast<std::string>(value);
  if (result.size() > 6) {
    std::size_t sz = result.size() - 1;
    result.insert(1, ".");
    result += "e+" + lexical_cast<std::string>(sz);
  }
  return result;
}

ps_atom_t // signed
fhicl4::detail::encode(std::intmax_t value)
{
  std::string result = encode(std::uintmax_t(std::abs(value)));
  if (value < 0)
    result.insert(0, "-");
  return result;
}

ps_atom_t // floating-point
fhicl4::detail::encode(ldbl value)
{
  if (value == std::numeric_limits<ldbl>::infinity())
    return '+' + literal_infinity();
  if (value == -std::numeric_limits<ldbl>::infinity())
    return '-' + literal_infinity();

  std::intmax_t chopped = static_cast<std::intmax_t>(value);
  if (static_cast<ldbl>(chopped) == value)
    return encode(chopped);

  std::string result;
  canonical_number(lexical_cast<std::string>(value), result);
  return result;
}

// ----------------------------------------------------------------------

void // string without delimiting quotes
fhicl4::detail::decode(any const& a, std::string& result)
{
  atom_rep(a, result);

  if (result.size() >= 2 && result[0] == '\"' && result.end()[-1] == '\"')
    result = unescape(std::string_view{result}.substr(1, result.size() - 2));
}

void // nil
fhicl4::detail::decode(any const& a, std::nullptr_t& result)
{
  if (!is_nil(a)) {
    std::string str;
    atom_rep(a, str);
    throw fhicl4::exception(type_mismatch, "error in nil string:\n") << str;
  }

  result = nullptr;
}

void // quantity
fhicl4::detail::decode(any const& a, quantity_value& result)
{
  auto const* q = as_quantity(a);
  if (!q) {
    throw fhicl4::exception(type_mismatch, "expected quantity value, got ")
      << describe_value(a);
  }
  result = *q;
}

void // bool
fhicl4::detail::decode(any const& a, bool& result)
{
  std::string str;
  decode(a, str);

  extended_value xval;
  std::string unparsed;
  if (!parse_complete_value(str, xval, unparsed) || !xval.is_a(BOOL))
    throw fhicl4::exception(type_mismatch, "error in bool string:\n")
      << str << "\nat or before:\n"
      << unparsed;

  auto const& atom = extended_value::atom_t(xval);
  result = atom == literal_true();
}

void // table
fhicl4::detail::decode(any const& a, ParameterSet& result)
{
  auto const id = any_cast<ParameterSetID>(a);
  result = ParameterSetRegistry::get(id);
}

void // unsigned
fhicl4::detail::decode(any const& a, std::uintmax_t& result)
{
  std::string str;
  decode(a, str);

  extended_value xval;
  std::string unparsed;
  if (!parse_complete_value(str, xval, unparsed) || !xval.is_a(NUMBER))
    throw fhicl4::exception(type_mismatch, "error in unsigned string:\n")
      << str << "\nat or before:\n"
      << unparsed;

  auto const& atom = extended_value::atom_t(xval);
  ldbl via = lexical_cast<ldbl>(atom);
  result = numeric_cast<std::uintmax_t>(via);
  if (via != ldbl(result))
    throw std::range_error("narrowing conversion");
}

void // signed
fhicl4::detail::decode(any const& a, std::intmax_t& result)
{
  std::string str;
  decode(a, str);

  extended_value xval;
  std::string unparsed;
  if (!parse_complete_value(str, xval, unparsed) || !xval.is_a(NUMBER))
    throw fhicl4::exception(type_mismatch, "error in signed string:\n")
      << str << "\nat or before:\n"
      << unparsed;

  auto const& atom = extended_value::atom_t(xval);
  ldbl via = lexical_cast<ldbl>(atom);
  result = numeric_cast<std::intmax_t>(via);
  if (via != ldbl(result))
    throw std::range_error("narrowing conversion");
}

void // floating-point
fhicl4::detail::decode(any const& a, ldbl& result)
{
  std::string str;
  decode(a, str);

  extended_value xval;
  std::string unparsed;
  if (!parse_complete_value(str, xval, unparsed) || !xval.is_a(NUMBER))
    throw fhicl4::exception(type_mismatch, "error in float string:\n")
      << str << "\nat or before:\n"
      << unparsed;

  auto const& atom = extended_value::atom_t(xval);
  if (atom.substr(1) == literal_infinity()) {
    switch (atom[0]) {
    case '+':
      result = +std::numeric_limits<ldbl>::infinity();
      return;
    case '-':
      result = -std::numeric_limits<ldbl>::infinity();
      return;
    }
  } else
    result = lexical_cast<ldbl>(atom);
}

void // complex
fhicl4::detail::decode(any const& a, std::complex<ldbl>& result)
{
  std::string str;
  decode(a, str);

  extended_value xval;
  std::string unparsed;
  if (!parse_complete_value(str, xval, unparsed) || !xval.is_a(COMPLEX))
    throw fhicl4::exception(type_mismatch, "error in complex string:\n")
      << str << "\nat or before:\n"
      << unparsed;

  auto const& cmplx = extended_value::complex_t(xval);
  ldbl real, imag;
  decode(cmplx.first, real);
  decode(cmplx.second, imag);
  result = {real, imag};
}

// ======================================================================
