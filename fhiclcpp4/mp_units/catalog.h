#ifndef fhiclcpp4_mp_units_catalog_h
#define fhiclcpp4_mp_units_catalog_h

// ======================================================================
//
// mp-units catalog builder for fhicl4::unit_system.
//
// Uses only slim <mp-units/framework.h>; experiments can include
// <mp-units/systems/...> in a single out-of-line translation unit that
// constructs and returns their fhicl4::unit_system catalog.
//
// ======================================================================

#include "fhiclcpp4/mp_units/detail/extract.h"
#include "fhiclcpp4/unit_system.h"

#include <string>
#include <utility>

namespace fhicl4 {

  template <::mp_units::Unit auto... Us>
  struct preferred_units {};

  template <::mp_units::Unit auto... Us>
  struct allowed_units {};

  template <::mp_units::Unit auto U>
  void
  register_preferred_unit(unit_system& sys, std::string symbol)
  {
    constexpr scaled_number sc = detail::extract_root_scale(U);
    dimension_vec dim = detail::extract_dimension_vec(U);
    if (detail::is_simple_unit_identifier(symbol)) {
      sys.register_unit(symbol, sc, dim);
    }
    sys.register_preferred_unit(std::move(symbol), sc, std::move(dim));
  }

  template <::mp_units::Unit auto U>
  void
  register_preferred_unit(unit_system& sys)
  {
    register_preferred_unit<U>(sys, detail::canonical_unit_symbol(U));
  }

  template <::mp_units::Unit auto U>
  void
  register_allowed_unit(unit_system& sys, std::string symbol)
  {
    constexpr scaled_number sc = detail::extract_root_scale(U);
    dimension_vec dim = detail::extract_dimension_vec(U);
    if (dim.terms().size() == 1 && dim.terms()[0].exp == 1) {
      sys.register_base_dimension(dim.terms()[0].base_id, symbol, sc);
    }
    sys.register_unit(std::move(symbol), sc, std::move(dim));
  }

  template <::mp_units::Unit auto U>
  void
  register_allowed_unit(unit_system& sys)
  {
    register_allowed_unit<U>(sys, detail::canonical_unit_symbol(U));
  }

  template <::mp_units::Unit auto U>
  void
  register_unit_alias(unit_system& sys, std::string alias)
  {
    register_allowed_unit<U>(sys, std::move(alias));
  }

  template <::mp_units::Unit auto... Prefs, ::mp_units::Unit auto... Allowed>
  [[nodiscard]] unit_system
  make_unit_system(preferred_units<Prefs...>, allowed_units<Allowed...>)
  {
    unit_system sys;
    (register_preferred_unit<Prefs>(sys), ...);
    (register_allowed_unit<Allowed>(sys), ...);
    return sys;
  }

} // namespace fhicl4

#endif /* fhiclcpp4_mp_units_catalog_h */

// Local Variables:
// mode: c++
// End:
