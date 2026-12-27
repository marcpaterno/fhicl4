// ======================================================================
//
// unit_system
//
// ======================================================================

#include "fhiclcpp4/unit_system.h"

#include "fhiclcpp4/exception.h"

#include <algorithm>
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
