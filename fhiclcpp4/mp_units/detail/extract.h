#ifndef fhiclcpp4_mp_units_detail_extract_h
#define fhiclcpp4_mp_units_detail_extract_h

// ======================================================================
//
// Internal compile-time mp-units scale, symbol, kind, and dimension
// extractors for fhiclcpp4::mp_units.
//
// ======================================================================

#include "fhiclcpp4/unit_system.h"

#include <mp-units/framework.h>

#include <cctype>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace fhicl4::detail {

  inline constexpr ::mp_units::unit_symbol_formatting mp_units_ascii_fmt{
    .char_set = ::mp_units::character_set::portable};

  template <::mp_units::Unit U>
  consteval std::string_view
  portable_symbol(U u)
  {
    return ::mp_units::unit_symbol<mp_units_ascii_fmt>(u);
  }

  template <::mp_units::Unit U>
  std::string
  canonical_unit_symbol(U u)
  {
    std::string out{portable_symbol(u)};
    for (char& ch : out) {
      if (ch == ' ') {
        ch = '*';
      }
    }
    return out;
  }

  inline bool
  is_simple_unit_identifier(std::string_view const sym) noexcept
  {
    if (sym.empty()) {
      return false;
    }
    auto const is_alpha_or_us = [](unsigned char c) {
      return std::isalpha(c) != 0 || c == '_';
    };
    auto const is_alnum_or_us = [](unsigned char c) {
      return std::isalnum(c) != 0 || c == '_';
    };
    if (!is_alpha_or_us(static_cast<unsigned char>(sym.front()))) {
      return false;
    }
    for (std::size_t i = 1; i < sym.size(); ++i) {
      if (!is_alnum_or_us(static_cast<unsigned char>(sym[i]))) {
        return false;
      }
    }
    return true;
  }

  // Convert an internal mp-units type name into a valid ASCII identifier
  // ('[A-Za-z0-9_]+') suitable as a unit_system base_id. Keying on KindSpec's
  // C++ type name (via mp_units::detail::type_name) ensures distinct units of
  // the same kind (e.g., 'rad' and 'deg', or 'nb' and 'pb') map to one shared
  // catalog root ID that round-trips losslessly through declarative '.units'
  // files.
  inline std::string
  sanitize_kind_id(std::string_view const raw)
  {
    std::string out = "kind_";
    out.reserve(5 + raw.size());
    for (unsigned char const c : raw) {
      if (std::isalnum(c) != 0 || c == '_') {
        out.push_back(static_cast<char>(c));
      } else {
        out.push_back('_');
      }
    }
    return out;
  }

  // True when U carries a specialized mp-units quantity kind (such as
  // effective_cross_section on 'barn', angular_measure on 'rad'/'deg',
  // activity on 'Bq', frequency on 'Hz', or absorbed_dose on 'Gy') that
  // differs from the unmarked quantity_spec of its canonical reference unit.
  template <::mp_units::Unit U>
  consteval bool
  has_specialized_kind(U)
  {
    constexpr auto canon = ::mp_units::get_canonical_unit(U{});
    return ::mp_units::get_quantity_spec(U{}) !=
           ::mp_units::get_quantity_spec(canon.reference_unit);
  }

  // Enforce symmetric kind isolation on top of mp_units::quantity.
  // Raw mp-units 2.5.0 implicitly converts unconstrained derived units (such
  // as square(mm)) downward into 'is_kind' subtrees (effective_cross_section)
  // and 'kind_of' units (such as rad) upward into dimensionless 'one'; fhicl4
  // blocks both directions unless the caller opts in explicitly via
  // decay_kind() or kind_cast<TargetUnit>().
  template <::mp_units::Unit U1, ::mp_units::Unit U2>
  consteval bool
  kinds_compatible(U1, U2)
  {
    if constexpr (has_specialized_kind(U1{}) || has_specialized_kind(U2{})) {
      return ::mp_units::get_quantity_spec(U1{}) ==
             ::mp_units::get_quantity_spec(U2{});
    } else {
      return true;
    }
  }

  template <int E, ::mp_units::Unit U>
  consteval scaled_number
  scale_at_exp10(U)
  {
    constexpr auto canon = ::mp_units::get_canonical_unit(U{});
    constexpr auto shifted_u = ::mp_units::mag_power<10, -E> * U{};
    constexpr long double factor =
      (1.0L * shifted_u).numerical_value_in(canon.reference_unit);
    return scaled_number{static_cast<double>(factor), E};
  }

  template <::mp_units::Unit U>
  consteval int
  find_exp10_approx(U)
  {
    constexpr auto canon = ::mp_units::get_canonical_unit(U{});
    long double probe = (1.0L * U{}).numerical_value_in(canon.reference_unit);
    int exp10 = 0;
    while (probe >= 10.0L && exp10 < 300) {
      probe /= 10.0L;
      ++exp10;
    }
    while (probe > 0.0L && probe < 1.0L && exp10 > -300) {
      probe *= 10.0L;
      --exp10;
    }
    return exp10;
  }

  // Fast compile-time base-10 scale extractor (avoids Cartesian
  // integer_sequence pack expansion and binary long-double probe drift).
  template <::mp_units::Unit U>
  consteval int
  find_exp10(U)
  {
    constexpr int E = find_exp10_approx(U{});
    constexpr scaled_number s = scale_at_exp10<E>(U{});
    if constexpr (s.factor >= 10.0) {
      return E + 1;
    } else if constexpr (s.factor > 0.0 && s.factor < 1.0) {
      return E - 1;
    } else {
      return E;
    }
  }

  template <::mp_units::Unit U>
  consteval scaled_number
  extract_root_scale(U u)
  {
    constexpr int E = find_exp10(U{});
    return scale_at_exp10<E>(u);
  }

  template <::mp_units::Unit U>
  dimension_vec extract_dimension_vec(U);

  template <typename Elem>
  void
  append_unit_elem(std::vector<dimension_term>& out, int const sign)
  {
    if constexpr (std::is_same_v<Elem, struct ::mp_units::one>) {
      return;
    } else if constexpr (::mp_units::detail::is_specialization_of_power<Elem>) {
      static_assert(Elem::_exponent_.den == 1,
                    "FHiCL unit catalogs require integer dimension exponents.");
      using BaseU = typename Elem::_factor_;
      auto const sub = extract_dimension_vec(BaseU{}).pow(
        sign * static_cast<int>(Elem::_exponent_.num));
      for (auto const& t : sub.terms()) {
        out.push_back(t);
      }
    } else {
      auto const sub = extract_dimension_vec(Elem{}).pow(sign);
      for (auto const& t : sub.terms()) {
        out.push_back(t);
      }
    }
  }

  template <typename... Ts>
  void
  append_type_list(::mp_units::detail::type_list<Ts...>,
                   [[maybe_unused]] std::vector<dimension_term>& out,
                   [[maybe_unused]] int const sign)
  {
    (append_unit_elem<Ts>(out, sign), ...);
  }

  template <::mp_units::Unit U>
  consteval bool
  defines_quantity_spec() noexcept
  {
    return requires { U::_quantity_spec_; };
  }

  template <::mp_units::Unit U1, ::mp_units::Unit... Rest>
  consteval U1 first_unit_of(::mp_units::common_unit<U1, Rest...>) noexcept
  {
    return U1{};
  }

  // Extract the unit_system dimension_vec for U.
  //
  // Branch order matters because of how mp-units 2.5.0 structures unit types:
  //   1. common_unit<U1, Rest...> (formed by mixed-scale sums like rad + deg):
  //      U::_common_unit_ is built from
  //      get_canonical_unit(U1{}).reference_unit, which strips specialized
  //      kinds (turning angular_measure into 'one'). Recursing on
  //      first_unit_of(U{}) (U1{}) preserves the specialized kind, since all
  //      members of a common_unit share the same dimension and kind.
  //   2. !defines_quantity_spec<U>() wrapper unwrapping (_reference_unit_ and
  //      _num_/_den_): named kind units such as 'rad', 'Hz', 'Bq', and 'Gy'
  //      inherit _num_/_den_ from derived_unit_impl, and 'barn' inherits
  //      _reference_unit_ from scaled_unit_impl, while defining their own
  //      _quantity_spec_. Stopping as soon as U defines _quantity_spec_ lets
  //      pure prefix/scaled wrappers ('nb' -> 'barn', 'deg' -> 'rad') and
  //      compound derived expressions ('1/fb' -> fb^-1, 'J/kg' -> m^2*s^-2)
  //      unwrap without collapsing named kind units to unmarked SI roots.
  template <::mp_units::Unit U>
  dimension_vec
  extract_dimension_vec(U)
  {
    if constexpr (std::is_same_v<U, struct ::mp_units::one>) {
      return {};
    } else if constexpr (requires { first_unit_of(U{}); }) {
      return extract_dimension_vec(first_unit_of(U{}));
    } else if constexpr (!defines_quantity_spec<U>() &&
                         requires { U::_reference_unit_; }) {
      return extract_dimension_vec(U::_reference_unit_);
    } else if constexpr (!defines_quantity_spec<U>() && requires {
                           typename U::_num_;
                           typename U::_den_;
                         }) {
      // Factor derived units that do not introduce a new quantity kind
      // recursively so compound units with specialized kinds (e.g., rad/s,
      // 1/fb) match FHiCL's parsed dimension algebra while preserving named
      // kind units (e.g., rad, Hz, Bq, Gy).
      std::vector<dimension_term> terms;
      append_type_list(typename U::_num_{}, terms, +1);
      append_type_list(typename U::_den_{}, terms, -1);
      return dimension_vec{std::move(terms)};
    } else if constexpr (has_specialized_kind(U{})) {
      constexpr auto u_qs = ::mp_units::get_quantity_spec(U{});
      using KindSpec = std::remove_cvref_t<decltype(u_qs)>;
      return dimension_vec::base(
        sanitize_kind_id(::mp_units::detail::type_name<KindSpec>()), 1);
    } else {
      constexpr auto canon = ::mp_units::get_canonical_unit(U{});
      using RefU = std::remove_cvref_t<decltype(canon.reference_unit)>;
      if constexpr (std::is_same_v<RefU, struct ::mp_units::one>) {
        return {};
      } else if constexpr (requires {
                             typename RefU::_num_;
                             typename RefU::_den_;
                           }) {
        std::vector<dimension_term> terms;
        append_type_list(typename RefU::_num_{}, terms, +1);
        append_type_list(typename RefU::_den_{}, terms, -1);
        return dimension_vec{std::move(terms)};
      } else {
        return dimension_vec::base(std::string{portable_symbol(RefU{})}, 1);
      }
    }
  }

} // namespace fhicl4::detail

#endif /* fhiclcpp4_mp_units_detail_extract_h */

// Local Variables:
// mode: c++
// End:
