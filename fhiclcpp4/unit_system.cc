// ======================================================================
//
// unit_system
//
// ======================================================================

#include "fhiclcpp4/unit_system.h"

#include "fhiclcpp4/exception.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <utility>

namespace {

  bool
  scales_equivalent(fhicl4::scaled_number a, fhicl4::scaled_number b)
  {
    if (a.factor == 0.0 || b.factor == 0.0) {
      return a.factor == b.factor;
    }
    double const ratio = (a / b).to_double();
    return std::isfinite(ratio) && std::abs(ratio - 1.0) <= 1e-14;
  }

  void
  validate_scale(fhicl4::scaled_number scale, std::string_view what)
  {
    if (!std::isfinite(scale.factor) || scale.factor <= 0.0) {
      throw fhicl4::exception(fhicl4::other, "invalid scale factor for ")
        << what << ": factor must be finite and positive";
    }
  }

  std::string
  maybe_parenthesize(std::string const& symbol)
  {
    if (symbol.find_first_of("/*") != std::string::npos) {
      return "(" + symbol + ")";
    }
    return symbol;
  }

  std::string
  format_declarative_factor(double const factor)
  {
    char buf[64];
    auto const [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), factor);
    if (ec != std::errc{}) {
      throw fhicl4::exception(fhicl4::other, "failed to format scale factor");
    }
    return std::string{buf, ptr};
  }

  std::string
  format_dimension_expr(fhicl4::dimension_vec const& d)
  {
    if (d.empty()) {
      return "1";
    }
    std::string out;
    auto const& terms = d.terms();
    for (std::size_t i = 0; i < terms.size(); ++i) {
      if (i > 0) {
        out += '*';
      }
      out += terms[i].base_id;
      if (terms[i].exp != 1) {
        out += '^';
        out += std::to_string(terms[i].exp);
      }
    }
    return out;
  }

  bool
  scales_exact_match(fhicl4::scaled_number const a,
                     fhicl4::scaled_number const b)
  {
    if (a == b) {
      return true;
    }
    if (a.factor == 0.0 || b.factor == 0.0) {
      return a.factor == b.factor;
    }
    return (a / b).to_double() == 1.0;
  }

  void
  ensure_declarative_token(std::string_view const token,
                           std::string_view const what,
                           std::string_view const forbidden = " \t\r\n\f\v#")
  {
    if (token.empty() ||
        token.find_first_of(forbidden) != std::string_view::npos) {
      throw fhicl4::exception(fhicl4::other, "cannot serialize ")
        << what << " '" << token << "' in declarative units format";
    }
  }

  std::vector<std::string_view>
  split_whitespace(std::string_view line)
  {
    std::vector<std::string_view> tokens;
    std::size_t i = 0;
    while (i < line.size()) {
      while (i < line.size() &&
             (line[i] == ' ' || line[i] == '\t' || line[i] == '\r' ||
              line[i] == '\f' || line[i] == '\v')) {
        ++i;
      }
      if (i >= line.size()) {
        break;
      }
      std::size_t const start = i;
      while (i < line.size() && line[i] != ' ' && line[i] != '\t' &&
             line[i] != '\r' && line[i] != '\f' && line[i] != '\v') {
        ++i;
      }
      tokens.push_back(line.substr(start, i - start));
    }
    return tokens;
  }

  int
  parse_signed_int(std::string_view text,
                   std::size_t const line_no,
                   std::string_view const field)
  {
    if (text.empty()) {
      throw fhicl4::exception(fhicl4::other, "declarative units line ")
        << line_no << ": empty " << field;
    }
    std::string_view view = text;
    if (view.front() == '+') {
      view.remove_prefix(1);
      if (view.empty() || view.front() == '-' || view.front() == '+') {
        throw fhicl4::exception(fhicl4::other, "declarative units line ")
          << line_no << ": invalid " << field << " '" << text << "'";
      }
    }
    int value{};
    auto const [ptr, ec] =
      std::from_chars(view.data(), view.data() + view.size(), value);
    if (ec != std::errc{} || ptr != view.data() + view.size()) {
      throw fhicl4::exception(fhicl4::other, "declarative units line ")
        << line_no << ": invalid " << field << " '" << text << "'";
    }
    return value;
  }

  double
  parse_positive_double(std::string_view const text,
                        std::size_t const line_no,
                        std::string_view const field)
  {
    std::istringstream iss{std::string{text}};
    iss.imbue(std::locale::classic());
    double value{};
    if (!(iss >> value) || !iss.eof() || !std::isfinite(value) ||
        value <= 0.0) {
      throw fhicl4::exception(fhicl4::other, "declarative units line ")
        << line_no << ": invalid " << field << " '" << text << "'";
    }
    return value;
  }

  class dim_expr_parser {
  public:
    dim_expr_parser(std::string_view const expr, std::size_t const line_no)
      : expr_{expr}, line_no_{line_no}
    {}

    fhicl4::dimension_vec
    parse()
    {
      auto result = parse_expr();
      if (pos_ != expr_.size()) {
        fail("unexpected trailing token");
      }
      return result;
    }

  private:
    [[noreturn]] void
    fail(std::string_view const reason) const
    {
      throw fhicl4::exception(fhicl4::other, "declarative units line ")
        << line_no_ << ": invalid dimension expression '" << expr_
        << "': " << reason;
    }

    fhicl4::dimension_vec
    parse_expr()
    {
      auto acc = parse_factor();
      while (pos_ < expr_.size() &&
             (expr_[pos_] == '*' || expr_[pos_] == '/')) {
        char const op = expr_[pos_++];
        auto rhs = parse_factor();
        acc = (op == '*') ? (acc * rhs) : (acc / rhs);
      }
      return acc;
    }

    fhicl4::dimension_vec
    parse_factor()
    {
      auto base = parse_primary();
      if (pos_ < expr_.size() && expr_[pos_] == '^') {
        ++pos_;
        std::size_t const start = pos_;
        if (pos_ < expr_.size() && (expr_[pos_] == '+' || expr_[pos_] == '-')) {
          ++pos_;
        }
        while (pos_ < expr_.size() && expr_[pos_] >= '0' &&
               expr_[pos_] <= '9') {
          ++pos_;
        }
        if (pos_ == start) {
          fail("missing exponent after '^'");
        }
        int const exp = parse_signed_int(
          expr_.substr(start, pos_ - start), line_no_, "exponent");
        base = base.pow(exp);
      }
      return base;
    }

    fhicl4::dimension_vec
    parse_primary()
    {
      if (pos_ >= expr_.size()) {
        fail("unexpected end of dimension expression");
      }
      if (expr_[pos_] == '(') {
        ++pos_;
        auto inner = parse_expr();
        if (pos_ >= expr_.size() || expr_[pos_] != ')') {
          fail("unclosed '('");
        }
        ++pos_;
        return inner;
      }
      std::size_t const start = pos_;
      while (pos_ < expr_.size() && std::string_view{"*/^()"}.find(
                                      expr_[pos_]) == std::string_view::npos) {
        ++pos_;
      }
      if (pos_ == start) {
        fail("expected base dimension identifier");
      }
      std::string_view const token = expr_.substr(start, pos_ - start);
      if (token == "1") {
        return fhicl4::dimension_vec{};
      }
      return fhicl4::dimension_vec::base(std::string{token});
    }

    std::string_view expr_;
    std::size_t line_no_;
    std::size_t pos_{0};
  };

  std::string
  format_scale(fhicl4::scaled_number const s)
  {
    return format_declarative_factor(s.factor) + "e" + std::to_string(s.exp10);
  }

  template <typename Map,
            typename KeyFmt,
            typename EqualFn,
            typename MismatchFn,
            typename MissingFn,
            typename ExtraFn>
  void
  compare_catalog_maps(Map const& expected,
                       Map const& actual,
                       std::ostringstream& diffs,
                       KeyFmt&& fmt_key,
                       EqualFn&& is_equal,
                       MismatchFn&& fmt_mismatch,
                       MissingFn&& fmt_missing,
                       ExtraFn&& fmt_extra)
  {
    for (auto const& [k, exp_val] : expected) {
      auto it = actual.find(k);
      if (it == actual.end()) {
        fmt_missing(diffs, fmt_key(k), exp_val);
      } else if (!is_equal(exp_val, it->second)) {
        fmt_mismatch(diffs, fmt_key(k), exp_val, it->second);
      }
    }
    for (auto const& [k, act_val] : actual) {
      if (!expected.contains(k)) {
        fmt_extra(diffs, fmt_key(k), act_val);
      }
    }
  }

} // namespace

// ======================================================================
// dimension_vec

fhicl4::dimension_vec::dimension_vec(std::vector<dimension_term> terms)
  : terms_{normalize(std::move(terms))}
{}

fhicl4::dimension_vec
fhicl4::dimension_vec::base(std::string id, int const exp)
{
  if (exp == 0) {
    return {};
  }
  return dimension_vec{{{std::move(id), exp}}};
}

fhicl4::dimension_vec
fhicl4::operator*(dimension_vec const& a, dimension_vec const& b)
{
  auto combined = a.terms_;
  combined.insert(combined.end(), b.terms_.begin(), b.terms_.end());
  return dimension_vec{std::move(combined)};
}

fhicl4::dimension_vec
fhicl4::operator/(dimension_vec const& a, dimension_vec const& b)
{
  auto combined = a.terms_;
  combined.reserve(combined.size() + b.terms_.size());
  for (auto const& t : b.terms_) {
    combined.push_back({t.base_id, -t.exp});
  }
  return dimension_vec{std::move(combined)};
}

fhicl4::dimension_vec
fhicl4::dimension_vec::pow(int const p) const
{
  if (p == 0) {
    return {};
  }
  std::vector<dimension_term> out;
  out.reserve(terms_.size());
  for (auto const& t : terms_) {
    out.push_back({t.base_id, t.exp * p});
  }
  return dimension_vec{std::move(out)};
}

std::vector<fhicl4::dimension_term>
fhicl4::dimension_vec::normalize(std::vector<dimension_term> raw)
{
  std::map<std::string, int> acc;
  for (auto& t : raw) {
    if (t.exp != 0) {
      acc[t.base_id] += t.exp;
    }
  }
  std::vector<dimension_term> out;
  out.reserve(acc.size());
  for (auto& [k, v] : acc) {
    if (v != 0) {
      out.push_back({k, v});
    }
  }
  return out;
}

// ======================================================================
// scaled_number

double
fhicl4::scaled_number::pow10(int const e)
{
  static constexpr double exact_pos[] = {
    1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
    1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
  if (e >= 0 && e <= 22) {
    return exact_pos[e];
  }
  if (e < 0 && -e <= 22) {
    return 1.0 / exact_pos[-e];
  }
  return std::pow(10.0, e);
}

double
fhicl4::scaled_number::to_double() const
{
  if (factor == 0.0) {
    return 0.0;
  }
  if (exp10 >= 0) {
    if (exp10 <= 308) {
      return factor * pow10(exp10);
    }
    return (factor * 1e154) * std::pow(10.0, exp10 - 154);
  }
  int const neg = -exp10;
  if (neg <= 308) {
    return factor / pow10(neg);
  }
  return (factor / 1e154) / std::pow(10.0, neg - 154);
}

fhicl4::scaled_number
fhicl4::scaled_number::negate() const
{
  if (factor == 0.0) {
    return {0.0, 0};
  }
  return {-factor, exp10};
}

fhicl4::scaled_number
fhicl4::scaled_number::pow(int const p) const
{
  if (p == 0) {
    return {1.0, 0};
  }
  if (factor == 0.0) {
    if (p < 0) {
      throw fhicl4::exception(fhicl4::parse_error,
                              "zero raised to negative power");
    }
    return {0.0, 0};
  }
  if (p == 1) {
    return *this;
  }
  if (p == -1) {
    return {1.0 / factor, -exp10};
  }
  return {std::pow(factor, p), exp10 * p};
}

fhicl4::scaled_number
fhicl4::operator*(scaled_number const a, scaled_number const b)
{
  if (a.factor == 0.0 || b.factor == 0.0) {
    return {0.0, 0};
  }
  return {a.factor * b.factor, a.exp10 + b.exp10};
}

fhicl4::scaled_number
fhicl4::operator/(scaled_number const a, scaled_number const b)
{
  if (b.factor == 0.0) {
    throw fhicl4::exception(fhicl4::parse_error,
                            "division by zero in quantity expression");
  }
  if (a.factor == 0.0) {
    return {0.0, 0};
  }
  return {a.factor / b.factor, a.exp10 - b.exp10};
}

fhicl4::scaled_number
fhicl4::operator+(scaled_number const a, scaled_number const b)
{
  if (a.factor == 0.0) {
    return b;
  }
  if (b.factor == 0.0) {
    return a;
  }
  int const hi = std::max(a.exp10, b.exp10);
  int const lo = std::min(a.exp10, b.exp10);
  int const diff = hi - lo;
  int common_exp{};
  double va{};
  double vb{};
  if (diff <= 22) {
    common_exp = lo;
    va = (a.exp10 == lo) ? a.factor : a.factor * scaled_number::pow10(diff);
    vb = (b.exp10 == lo) ? b.factor : b.factor * scaled_number::pow10(diff);
  } else {
    common_exp = hi;
    va = (a.exp10 == hi) ? a.factor : a.factor / scaled_number::pow10(diff);
    vb = (b.exp10 == hi) ? b.factor : b.factor / scaled_number::pow10(diff);
  }
  double const sum = va + vb;
  if (sum == 0.0) {
    return {0.0, 0};
  }
  return {sum, common_exp};
}

fhicl4::scaled_number
fhicl4::operator-(scaled_number const a, scaled_number const b)
{
  return a + b.negate();
}

// ======================================================================
// format_canonical_number

std::string
fhicl4::format_canonical_number(double const value)
{
  if (std::isnan(value)) {
    throw fhicl4::exception(fhicl4::other,
                            "cannot format NaN quantity magnitude");
  }
  if (value == 0.0) {
    return "0";
  }
  if (std::isinf(value)) {
    return value > 0 ? "+infinity" : "-infinity";
  }
  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  oss << std::setprecision(15) << value;
  return oss.str();
}

// ======================================================================
// unit_system

void
fhicl4::unit_system::register_base_dimension(std::string base_id,
                                             std::string canonical_symbol,
                                             scaled_number const scale_in_root)
{
  if (base_id.empty()) {
    throw fhicl4::exception(fhicl4::other,
                            "base dimension identifier must not be empty");
  }
  if (canonical_symbol.empty()) {
    throw fhicl4::exception(fhicl4::other,
                            "base display symbol must not be empty");
  }
  validate_scale(scale_in_root, canonical_symbol);
  if (!base_display_units_.contains(base_id)) {
    base_display_units_.emplace(
      std::move(base_id),
      display_unit{std::move(canonical_symbol), scale_in_root});
  }
}

void
fhicl4::unit_system::register_preferred_unit(std::string display_symbol,
                                             scaled_number const scale_in_root,
                                             dimension_vec dim)
{
  if (display_symbol.empty()) {
    throw fhicl4::exception(
      fhicl4::other, "preferred canonical unit symbol must not be empty");
  }
  validate_scale(scale_in_root, display_symbol);
  if (dim.empty()) {
    throw fhicl4::exception(fhicl4::other, "cannot register preferred unit '")
      << display_symbol << "' for dimensionless 1";
  }
  if (auto it = preferred_units_.find(dim); it != preferred_units_.end()) {
    if (it->second.symbol != display_symbol ||
        !scales_equivalent(it->second.scale_in_root, scale_in_root)) {
      throw fhicl4::exception(fhicl4::other,
                              "conflicting preferred canonical units '")
        << it->second.symbol << "' and '" << display_symbol
        << "' for the same dimension";
    }
    return;
  }
  if (dim.terms().size() == 1 && dim.terms()[0].exp == 1) {
    base_display_units_[dim.terms()[0].base_id] =
      display_unit{display_symbol, scale_in_root};
  }
  preferred_units_.emplace(
    std::move(dim), display_unit{std::move(display_symbol), scale_in_root});
}

void
fhicl4::unit_system::register_unit(std::string symbol,
                                   scaled_number const scale,
                                   dimension_vec dim)
{
  if (symbol.empty()) {
    throw fhicl4::exception(fhicl4::other, "unit symbol must not be empty");
  }
  validate_scale(scale, symbol);
  if (auto it = units_.find(symbol); it != units_.end()) {
    if (it->second.dim != dim || !scales_equivalent(it->second.scale, scale)) {
      throw fhicl4::exception(fhicl4::other,
                              "conflicting definition for unit '")
        << symbol << "'";
    }
    return;
  }
  units_.emplace(std::move(symbol), unit_def{scale, std::move(dim)});
}

std::optional<fhicl4::unit_def>
fhicl4::unit_system::lookup(std::string_view const symbol) const
{
  auto it = units_.find(symbol);
  if (it == units_.end()) {
    return std::nullopt;
  }
  return it->second;
}

fhicl4::unit_system::display_unit
fhicl4::unit_system::display_for_base(std::string const& base_id) const
{
  auto it = base_display_units_.find(base_id);
  if (it != base_display_units_.end()) {
    return it->second;
  }
  return display_unit{base_id, {1.0, 0}};
}

bool
fhicl4::unit_system::is_standard_si_root(std::string_view const id) noexcept
{
  return id == "m" || id == "g" || id == "s" || id == "A" || id == "K" ||
         id == "mol" || id == "cd";
}

fhicl4::unit_system::resolved_display
fhicl4::unit_system::resolve_display_(dimension_vec const& d) const
{
  // Tier 1a: exact match in preferred canonical units
  if (auto it = preferred_units_.find(d); it != preferred_units_.end()) {
    return {it->second.symbol, it->second.scale_in_root, false};
  }

  // Tier 1a-inv: exact inverse of a preferred canonical unit (e.g., 1/nb)
  dimension_vec const inv_d = d.pow(-1);
  if (auto it = preferred_units_.find(inv_d); it != preferred_units_.end()) {
    return {"1/" + maybe_parenthesize(it->second.symbol),
            it->second.scale_in_root,
            true};
  }

  auto join_terms = [this](std::vector<dimension_term> const& vec) {
    std::string s;
    for (std::size_t i = 0; i < vec.size(); ++i) {
      if (i > 0) {
        s += '*';
      }
      s += display_for_base(vec[i].base_id).symbol;
      if (vec[i].exp != 1) {
        s += '^' + std::to_string(vec[i].exp);
      }
    }
    return s;
  };

  auto scale_for_terms = [this](std::vector<dimension_term> const& vec) {
    scaled_number acc{1.0, 0};
    for (auto const& t : vec) {
      acc = acc * display_for_base(t.base_id).scale_in_root.pow(t.exp);
    }
    return acc;
  };

  // Tier 1b: mixed standard SI roots + custom/kind roots (e.g., V/ADC)
  std::vector<dimension_term> si_terms;
  std::vector<dimension_term> custom_terms;
  for (auto const& t : d.terms()) {
    if (is_standard_si_root(t.base_id)) {
      si_terms.push_back(t);
    } else {
      custom_terms.push_back(t);
    }
  }
  if (!si_terms.empty() && !custom_terms.empty()) {
    auto split_custom = [&custom_terms]() {
      std::vector<dimension_term> pos_c;
      std::vector<dimension_term> neg_c;
      for (auto const& t : custom_terms) {
        if (t.exp > 0) {
          pos_c.push_back(t);
        } else {
          neg_c.push_back({t.base_id, -t.exp});
        }
      }
      return std::pair{std::move(pos_c), std::move(neg_c)};
    };

    dimension_vec const si_d{si_terms};
    if (auto it = preferred_units_.find(si_d); it != preferred_units_.end()) {
      auto const [pos_c, neg_c] = split_custom();
      std::string num = it->second.symbol;
      if (!pos_c.empty()) {
        num = maybe_parenthesize(num) + "*" + join_terms(pos_c);
      }
      std::string sym = num;
      if (!neg_c.empty()) {
        std::string den = join_terms(neg_c);
        if (neg_c.size() > 1) {
          den = "(" + den + ")";
        }
        sym = maybe_parenthesize(num) + "/" + den;
      }
      return {std::move(sym),
              it->second.scale_in_root * scale_for_terms(custom_terms),
              false};
    }

    dimension_vec const inv_si_d = si_d.pow(-1);
    if (auto it = preferred_units_.find(inv_si_d);
        it != preferred_units_.end()) {
      auto const [pos_c, neg_c] = split_custom();
      std::string const num = pos_c.empty() ? "1" : join_terms(pos_c);
      std::string den = maybe_parenthesize(it->second.symbol);
      if (!neg_c.empty()) {
        den = "(" + den + "*" + join_terms(neg_c) + ")";
      }
      return {num + "/" + den,
              it->second.scale_in_root.pow(-1) * scale_for_terms(custom_terms),
              false};
    }
  }

  // Tier 2: fallback composition from base display units
  std::vector<dimension_term> pos;
  std::vector<dimension_term> neg;
  for (auto const& t : d.terms()) {
    if (t.exp > 0) {
      pos.push_back(t);
    } else if (t.exp < 0) {
      neg.push_back({t.base_id, -t.exp});
    }
  }
  std::string sym;
  if (neg.empty()) {
    sym = join_terms(pos);
  } else {
    std::string const num = pos.empty() ? "1" : join_terms(pos);
    std::string den = join_terms(neg);
    if (neg.size() > 1) {
      den = "(" + den + ")";
    }
    sym = num + "/" + den;
  }
  return {std::move(sym), scale_for_terms(d.terms()), false};
}

std::string
fhicl4::unit_system::format_dimension(dimension_vec const& d) const
{
  if (d.empty()) {
    return "1";
  }
  return resolve_display_(d).symbol;
}

std::string
fhicl4::unit_system::format_quantity(scaled_number const mag,
                                     dimension_vec const& d) const
{
  if (d.empty()) {
    return format_canonical_number(mag.to_double());
  }
  auto const resolved = resolve_display_(d);
  scaled_number const converted =
    resolved.invert_scale ? (mag * resolved.scale) : (mag / resolved.scale);
  return format_canonical_number(converted.to_double()) + " " + resolved.symbol;
}

fhicl4::quantity_value
fhicl4::unit_system::make_quantity(scaled_number const mag,
                                   dimension_vec dim) const
{
  std::string text = format_quantity(mag, dim);
  return quantity_value{mag, std::move(dim), std::move(text)};
}

std::string
fhicl4::unit_system::to_declarative_text() const
{
  auto check_dim_ids = [](dimension_vec const& d) {
    for (auto const& t : d.terms()) {
      ensure_declarative_token(
        t.base_id, "base dimension in expression", " \t\r\n\f\v#*/^()");
    }
  };

  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  for (auto const& [base_id, disp] : base_display_units_) {
    ensure_declarative_token(base_id, "base dimension", " \t\r\n\f\v#*/^()");
    ensure_declarative_token(disp.symbol, "base display symbol");
    oss << "BASE " << base_id << ' ' << disp.symbol << ' '
        << format_declarative_factor(disp.scale_in_root.factor) << ' '
        << disp.scale_in_root.exp10 << '\n';
  }
  for (auto const& [dim, disp] : preferred_units_) {
    ensure_declarative_token(disp.symbol, "preferred display symbol");
    check_dim_ids(dim);
    oss << "PREFERRED " << disp.symbol << ' '
        << format_declarative_factor(disp.scale_in_root.factor) << ' '
        << disp.scale_in_root.exp10 << ' ' << format_dimension_expr(dim)
        << '\n';
  }
  for (auto const& [symbol, def] : units_) {
    ensure_declarative_token(symbol, "unit symbol");
    check_dim_ids(def.dim);
    oss << "UNIT " << symbol << ' '
        << format_declarative_factor(def.scale.factor) << ' ' << def.scale.exp10
        << ' ' << format_dimension_expr(def.dim) << '\n';
  }
  return oss.str();
}

fhicl4::unit_system
fhicl4::unit_system::from_declarative_text(std::string_view const text)
{
  unit_system sys;
  base_display_map seen_bases;
  std::size_t pos = 0;
  std::size_t line_no = 0;

  auto parse_scale_and_dim = [&](std::vector<std::string_view> const& tokens,
                                 std::string_view const usage) {
    if (tokens.size() != 5) {
      throw fhicl4::exception(fhicl4::other, "declarative units line ")
        << line_no << ": expected '" << usage << "'";
    }
    double const factor = parse_positive_double(tokens[2], line_no, "factor");
    int const exp10 = parse_signed_int(tokens[3], line_no, "exp10");
    dimension_vec dim = dim_expr_parser{tokens[4], line_no}.parse();
    return std::pair{scaled_number{factor, exp10}, std::move(dim)};
  };

  while (pos <= text.size()) {
    std::size_t const nl = text.find('\n', pos);
    std::string_view line = (nl == std::string_view::npos) ?
                              text.substr(pos) :
                              text.substr(pos, nl - pos);
    ++line_no;

    if (auto const hash = line.find('#'); hash != std::string_view::npos) {
      line = line.substr(0, hash);
    }

    auto const tokens = split_whitespace(line);
    if (!tokens.empty()) {
      auto const directive = tokens[0];
      try {
        if (directive == "BASE") {
          if (tokens.size() != 5) {
            throw fhicl4::exception(fhicl4::other, "declarative units line ")
              << line_no
              << ": expected 'BASE <base_id> <display_symbol> <factor> "
                 "<exp10>'";
          }
          double const factor =
            parse_positive_double(tokens[3], line_no, "factor");
          int const exp10 = parse_signed_int(tokens[4], line_no, "exp10");
          scaled_number const scale{factor, exp10};
          std::string base_id{tokens[1]};
          std::string display_symbol{tokens[2]};
          if (auto it = seen_bases.find(base_id); it != seen_bases.end()) {
            if (it->second.symbol != display_symbol ||
                !scales_equivalent(it->second.scale_in_root, scale)) {
              throw fhicl4::exception(fhicl4::other,
                                      "conflicting BASE definition for '")
                << base_id << "'";
            }
          } else {
            seen_bases.emplace(base_id, display_unit{display_symbol, scale});
          }
          sys.register_base_dimension(
            std::move(base_id), std::move(display_symbol), scale);
        } else if (directive == "PREFERRED") {
          auto [scale, dim] = parse_scale_and_dim(
            tokens, "PREFERRED <display_symbol> <factor> <exp10> <dim_expr>");
          sys.register_preferred_unit(
            std::string{tokens[1]}, scale, std::move(dim));
        } else if (directive == "UNIT") {
          auto [scale, dim] = parse_scale_and_dim(
            tokens, "UNIT <symbol> <factor> <exp10> <dim_expr>");
          sys.register_unit(std::string{tokens[1]}, scale, std::move(dim));
        } else {
          throw fhicl4::exception(fhicl4::other, "declarative units line ")
            << line_no << ": unknown directive '" << directive << "'";
        }
      }
      catch (fhicl4::exception const& e) {
        std::string const msg = e.what();
        if (msg.find("declarative units line ") != std::string::npos) {
          throw;
        }
        throw fhicl4::exception(fhicl4::other, "declarative units line ")
          << line_no << ": " << msg;
      }
    }

    if (nl == std::string_view::npos) {
      break;
    }
    pos = nl + 1;
  }

  return sys;
}

void
fhicl4::unit_system::verify_matches(unit_system const& other) const
{
  std::ostringstream diffs;

  compare_catalog_maps(
    base_display_units_,
    other.base_display_units_,
    diffs,
    [](std::string const& id) { return id; },
    [](display_unit const& a, display_unit const& b) {
      return a.symbol == b.symbol &&
             scales_exact_match(a.scale_in_root, b.scale_in_root);
    },
    [](std::ostringstream& os,
       std::string const& id,
       display_unit const& exp_v,
       display_unit const& act_v) {
      os << "  base dimension '" << id << "': expected '" << exp_v.symbol
         << "' (" << format_scale(exp_v.scale_in_root) << "), got '"
         << act_v.symbol << "' (" << format_scale(act_v.scale_in_root) << ")\n";
    },
    [](std::ostringstream& os, std::string const& id, display_unit const&) {
      os << "  base dimension '" << id << "': missing from compared catalog\n";
    },
    [](std::ostringstream& os,
       std::string const& id,
       display_unit const& act_v) {
      os << "  base dimension '" << id << "': unexpected in compared catalog ('"
         << act_v.symbol << "')\n";
    });

  compare_catalog_maps(
    preferred_units_,
    other.preferred_units_,
    diffs,
    [](dimension_vec const& d) { return format_dimension_expr(d); },
    [](display_unit const& a, display_unit const& b) {
      return a.symbol == b.symbol &&
             scales_exact_match(a.scale_in_root, b.scale_in_root);
    },
    [](std::ostringstream& os,
       std::string const& dim_str,
       display_unit const& exp_v,
       display_unit const& act_v) {
      os << "  preferred unit for '" << dim_str << "': expected '"
         << exp_v.symbol << "' (" << format_scale(exp_v.scale_in_root)
         << "), got '" << act_v.symbol << "' ("
         << format_scale(act_v.scale_in_root) << ")\n";
    },
    [](std::ostringstream& os,
       std::string const& dim_str,
       display_unit const& exp_v) {
      os << "  preferred unit for '" << dim_str
         << "': missing from compared catalog (expected '" << exp_v.symbol
         << "')\n";
    },
    [](std::ostringstream& os,
       std::string const& dim_str,
       display_unit const& act_v) {
      os << "  preferred unit for '" << dim_str
         << "': unexpected in compared catalog ('" << act_v.symbol << "')\n";
    });

  compare_catalog_maps(
    units_,
    other.units_,
    diffs,
    [](std::string const& sym) { return sym; },
    [](unit_def const& a, unit_def const& b) {
      return a.dim == b.dim && scales_exact_match(a.scale, b.scale);
    },
    [](std::ostringstream& os,
       std::string const& sym,
       unit_def const& exp_v,
       unit_def const& act_v) {
      os << "  unit '" << sym << "': expected dim '"
         << format_dimension_expr(exp_v.dim) << "' scale "
         << format_scale(exp_v.scale) << ", got dim '"
         << format_dimension_expr(act_v.dim) << "' scale "
         << format_scale(act_v.scale) << "\n";
    },
    [](std::ostringstream& os, std::string const& sym, unit_def const&) {
      os << "  unit '" << sym << "': missing from compared catalog\n";
    },
    [](std::ostringstream& os, std::string const& sym, unit_def const& act_v) {
      os << "  unit '" << sym << "': unexpected in compared catalog (dim '"
         << format_dimension_expr(act_v.dim) << "')\n";
    });

  std::string const details = diffs.str();
  if (!details.empty()) {
    throw fhicl4::exception(fhicl4::other,
                            "unit_system catalogs do not match:\n")
      << details;
  }
}
