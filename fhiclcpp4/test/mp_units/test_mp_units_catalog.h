#ifndef fhiclcpp4_test_mp_units_test_mp_units_catalog_h
#define fhiclcpp4_test_mp_units_test_mp_units_catalog_h

// ======================================================================
//
// Out-of-line experiment catalog declarations and optional extern
// template declarations for fhiclcpp4::mp_units tests.
//
// Notice: the catalog builder implementations live in a single .cc TU
// (test_mp_units_catalog.cc), while consumer TUs only pull in the unit
// symbols they actually reference.
//
// ======================================================================

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/mp_units/Quantity.h"
#include "fhiclcpp4/mp_units/value_codec.h"
#include "fhiclcpp4/test/mp_units/test_mp_units_kinds.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/unit_system.h"

#include <mp-units/systems/hep.h>
#include <mp-units/systems/international.h>
#include <mp-units/systems/si/units.h>

#include <optional>
#include <string>

namespace fhicl4_mp_test {

  inline constexpr auto mm = ::mp_units::si::unit_symbols::mm;
  inline constexpr auto cm = ::mp_units::si::unit_symbols::cm;
  inline constexpr auto m = ::mp_units::si::unit_symbols::m;
  inline constexpr auto inch = ::mp_units::international::inch;

  inline constexpr auto ns = ::mp_units::si::unit_symbols::ns;
  inline constexpr auto us = ::mp_units::si::unit_symbols::us;
  inline constexpr auto ms = ::mp_units::si::unit_symbols::ms;
  inline constexpr auto s = ::mp_units::si::unit_symbols::s;

  inline constexpr auto eV = ::mp_units::hep::unit_symbols::eV;
  inline constexpr auto keV = ::mp_units::hep::unit_symbols::keV;
  inline constexpr auto MeV = ::mp_units::hep::unit_symbols::MeV;
  inline constexpr auto GeV = ::mp_units::hep::unit_symbols::GeV;
  inline constexpr auto c = ::mp_units::hep::unit_symbols::c;
  inline constexpr auto kg = ::mp_units::si::unit_symbols::kg;

  inline constexpr auto V = ::mp_units::si::unit_symbols::V;
  inline constexpr auto mV = ::mp_units::si::unit_symbols::mV;
  inline constexpr auto kV = ::mp_units::si::unit_symbols::kV;
  inline constexpr auto J = ::mp_units::si::unit_symbols::J;
  inline constexpr auto g = ::mp_units::si::unit_symbols::g;

  // Standard SI specialized-kind units.
  inline constexpr auto rad = ::mp_units::si::unit_symbols::rad;
  inline constexpr auto deg = ::mp_units::si::unit_symbols::deg;
  inline constexpr auto Hz = ::mp_units::si::unit_symbols::Hz;
  inline constexpr auto kHz = ::mp_units::si::unit_symbols::kHz;
  inline constexpr auto Bq = ::mp_units::si::unit_symbols::Bq;
  inline constexpr auto kBq = ::mp_units::si::unit_symbols::kBq;
  inline constexpr auto MBq = ::mp_units::si::unit_symbols::MBq;
  inline constexpr auto Gy = ::mp_units::si::unit_symbols::Gy;
  inline constexpr auto mGy = ::mp_units::si::unit_symbols::mGy;

  using Length = fhicl4::Quantity<mm>;
  using Area = fhicl4::Quantity<::mp_units::square(mm)>;
  using CrossSection = fhicl4::Quantity<nb>;
  using NumberDensity =
    fhicl4::Quantity<::mp_units::one / ::mp_units::cubic(cm)>;
  using Angle = fhicl4::Quantity<rad>;
  using Frequency = fhicl4::Quantity<Hz>;
  using Activity = fhicl4::Quantity<Bq>;
  using AbsorbedDose = fhicl4::Quantity<Gy>;
  using SpecificEnergy = fhicl4::Quantity<J / kg>;
  using AdcCount = fhicl4::Quantity<ADC>;
  using AdcGain = fhicl4::Quantity<mV / ADC>;
  using Time = fhicl4::Quantity<ns>;
  using Energy = fhicl4::Quantity<MeV>;
  using Momentum = fhicl4::Quantity<MeV / c>;
  using Voltage = fhicl4::Quantity<V>;
  using CrossSectionFb = fhicl4::Quantity<fb, float>;
  using InvLumiFb = fhicl4::Quantity<inv_fb, float>;

  // Out-of-line single-TU catalog accessors.
  fhicl4::unit_system const& mev_catalog();
  fhicl4::unit_system const& gev_catalog();
  fhicl4::unit_system const& second_preferred_catalog();

  // Typed boundary firewall wrappers for a legacy package whose implicit
  // length convention is centimetres (e.g., LArSoft).
  [[nodiscard]] constexpr Length
  from_larsoft_length(double const cm_val) noexcept
  {
    return fhicl4::from_raw<cm>(cm_val);
  }

  [[nodiscard]] constexpr double
  to_larsoft_length(Length const len) noexcept
  {
    return fhicl4::to_raw<cm>(len);
  }

} // namespace fhicl4_mp_test

// Optional extern template declarations instantiated in
// test_mp_units_catalog.cc.
extern template struct fhicl4::value_codec<fhicl4_mp_test::Length>;
extern template struct fhicl4::value_codec<fhicl4_mp_test::Time>;
extern template struct fhicl4::value_codec<fhicl4_mp_test::Energy>;
extern template class fhicl4::Atom<fhicl4_mp_test::Length>;
extern template class fhicl4::OptionalAtom<fhicl4_mp_test::Energy>;
extern template class fhicl4::Sequence<fhicl4_mp_test::Time>;
extern template fhicl4_mp_test::Length
fhicl4::ParameterSet::get<fhicl4_mp_test::Length>(std::string const&) const;
extern template std::optional<fhicl4_mp_test::Length>
fhicl4::ParameterSet::get_if_present<fhicl4_mp_test::Length>(
  std::string const&) const;

#endif /* fhiclcpp4_test_mp_units_test_mp_units_catalog_h */

// Local Variables:
// mode: c++
// End:
