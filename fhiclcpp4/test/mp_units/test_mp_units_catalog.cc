// ======================================================================
//
// Single-TU out-of-line mp-units catalog compilation and explicit
// template instantiations.
//
// ======================================================================

#include "fhiclcpp4/test/mp_units/test_mp_units_catalog.h"

#include "fhiclcpp4/mp_units/catalog.h"

namespace fhicl4_mp_test {

  namespace {

    template <::mp_units::Unit auto DefaultEnergy,
              ::mp_units::Unit auto DefaultMomentum,
              ::mp_units::Unit auto DefaultTime = ns>
    fhicl4::unit_system
    build_catalog()
    {
      auto sys =
        fhicl4::make_unit_system(fhicl4::preferred_units<mm,
                                                         DefaultTime,
                                                         DefaultEnergy,
                                                         DefaultMomentum,
                                                         V,
                                                         nb,
                                                         rad,
                                                         Hz,
                                                         Bq,
                                                         Gy,
                                                         ADC>{},
                                 fhicl4::allowed_units<mm,
                                                       cm,
                                                       m,
                                                       inch,
                                                       ns,
                                                       us,
                                                       ms,
                                                       s,
                                                       eV,
                                                       keV,
                                                       MeV,
                                                       GeV,
                                                       c,
                                                       g,
                                                       kg,
                                                       J,
                                                       V,
                                                       mV,
                                                       kV,
                                                       barn,
                                                       mb,
                                                       ub,
                                                       nb,
                                                       pb,
                                                       fb,
                                                       rad,
                                                       deg,
                                                       Hz,
                                                       kHz,
                                                       Bq,
                                                       kBq,
                                                       MBq,
                                                       Gy,
                                                       mGy,
                                                       ADC>{});
      return sys;
    }

  } // namespace

  fhicl4::unit_system const&
  mev_catalog()
  {
    static fhicl4::unit_system const sys = build_catalog<MeV, MeV / c, ns>();
    return sys;
  }

  fhicl4::unit_system const&
  gev_catalog()
  {
    static fhicl4::unit_system const sys = build_catalog<GeV, GeV / c, ns>();
    return sys;
  }

  fhicl4::unit_system const&
  second_preferred_catalog()
  {
    static fhicl4::unit_system const sys = build_catalog<MeV, MeV / c, s>();
    return sys;
  }

} // namespace fhicl4_mp_test

template struct fhicl4::value_codec<fhicl4_mp_test::Length>;
template struct fhicl4::value_codec<fhicl4_mp_test::Time>;
template struct fhicl4::value_codec<fhicl4_mp_test::Energy>;
template class fhicl4::Atom<fhicl4_mp_test::Length>;
template class fhicl4::OptionalAtom<fhicl4_mp_test::Energy>;
template class fhicl4::Sequence<fhicl4_mp_test::Time>;
template fhicl4_mp_test::Length
fhicl4::ParameterSet::get<fhicl4_mp_test::Length>(std::string const&) const;
template std::optional<fhicl4_mp_test::Length>
fhicl4::ParameterSet::get_if_present<fhicl4_mp_test::Length>(
  std::string const&) const;
