#ifndef fhiclcpp4_test_mp_units_test_mp_units_kinds_h
#define fhiclcpp4_test_mp_units_test_mp_units_kinds_h

// ======================================================================
//
// Shared specialized-kind (CrossSection) and independent base-dimension
// (ADC) unit definitions for fhiclcpp4::mp_units runtime and COMPILE_ONLY
// tests.
//
// ======================================================================

#include <mp-units/systems/isq/si_quantities.h>
#include <mp-units/systems/si/prefixes.h>
#include <mp-units/systems/si/unit_symbols.h>

namespace fhicl4_mp_test {

  // Specialized quantity kind for effective cross-section (kept distinct from
  // geometric isq::area in both unit_system and C++ Quantity<U, Rep>).
  // Note: mp_units::hep::barn in <mp-units/systems/hep.h> (mp-units 2.5.0) is
  // defined as plain 10^-28 * square(si::metre) without 'is_kind', so an
  // experiment catalog wanting Area vs. CrossSection isolation defines its own
  // kind-tagged barn hierarchy here.
  QUANTITY_SPEC(effective_cross_section,
                ::mp_units::isq::area,
                ::mp_units::is_kind);

  inline constexpr struct barn final
    : ::mp_units::named_unit<"b",
                             ::mp_units::mag_power<10, -28>* ::mp_units::square(
                               ::mp_units::si::metre),
                             ::mp_units::kind_of<effective_cross_section>> {
  } barn;

  inline constexpr auto mb = ::mp_units::si::milli<barn>;
  inline constexpr auto ub = ::mp_units::si::micro<barn>;
  inline constexpr auto nb = ::mp_units::si::nano<barn>;
  inline constexpr auto pb = ::mp_units::si::pico<barn>;
  inline constexpr auto fb = ::mp_units::si::femto<barn>;
  inline constexpr auto inv_fb = ::mp_units::one / fb;

  // Independent base dimension: uncalibrated detector ADC counts.
  inline constexpr struct dim_adc_count final
    : ::mp_units::base_dimension<"D_ADC"> {
  } dim_adc_count;
  QUANTITY_SPEC(adc_signal, dim_adc_count);
  inline constexpr struct adc_count final
    : ::mp_units::named_unit<"ADC", ::mp_units::kind_of<adc_signal>> {
  } adc_count;
  inline constexpr auto ADC = adc_count;

} // namespace fhicl4_mp_test

#endif /* fhiclcpp4_test_mp_units_test_mp_units_kinds_h */

// Local Variables:
// mode: c++
// End:
