#ifndef fhiclcpp4_test_test_unit_catalog_h
#define fhiclcpp4_test_test_unit_catalog_h

#include "fhiclcpp4/unit_system.h"

namespace fhicl4_test {

  inline fhicl4::dimension_vec
  energy_dim()
  {
    return fhicl4::dimension_vec{{{"g", 1}, {"m", 2}, {"s", -2}}};
  }

  inline fhicl4::dimension_vec
  voltage_dim()
  {
    return fhicl4::dimension_vec{{{"g", 1}, {"m", 2}, {"s", -3}, {"A", -1}}};
  }

  inline fhicl4::dimension_vec
  cross_section_dim()
  {
    return fhicl4::dimension_vec::base("kind_cross_section");
  }

  inline fhicl4::unit_system
  make_hep_catalog(bool const prefer_gev = false)
  {
    fhicl4::unit_system sys;
    // Base display units
    sys.register_base_dimension("m", "mm", {1.0, -3});
    sys.register_base_dimension("s", "ns", {1.0, -9});
    sys.register_base_dimension("g", "g", {1.0, 0});
    sys.register_base_dimension("A", "A", {1.0, 0});
    sys.register_base_dimension("ADC", "ADC", {1.0, 0});
    sys.register_base_dimension("kind_cross_section", "nb", {1.0, -37});

    // Preferred canonical display units
    sys.register_preferred_unit(
      "mm", {1.0, -3}, fhicl4::dimension_vec::base("m"));
    sys.register_preferred_unit(
      "ns", {1.0, -9}, fhicl4::dimension_vec::base("s"));
    sys.register_preferred_unit("nb", {1.0, -37}, cross_section_dim());
    sys.register_preferred_unit("V", {1.0, 3}, voltage_dim());
    if (prefer_gev) {
      sys.register_preferred_unit("GeV", {1.602176634, -7}, energy_dim());
    } else {
      sys.register_preferred_unit("MeV", {1.602176634, -10}, energy_dim());
    }

    // Explicit allowlisted unit symbols (no automatic SI prefix synthesis)
    sys.register_unit("m", {1.0, 0}, fhicl4::dimension_vec::base("m"));
    sys.register_unit("cm", {1.0, -2}, fhicl4::dimension_vec::base("m"));
    sys.register_unit("mm", {1.0, -3}, fhicl4::dimension_vec::base("m"));
    sys.register_unit("in", {2.54, -2}, fhicl4::dimension_vec::base("m"));
    sys.register_unit("s", {1.0, 0}, fhicl4::dimension_vec::base("s"));
    sys.register_unit("ns", {1.0, -9}, fhicl4::dimension_vec::base("s"));
    sys.register_unit("eV", {1.602176634, -16}, energy_dim());
    sys.register_unit("keV", {1.602176634, -13}, energy_dim());
    sys.register_unit("MeV", {1.602176634, -10}, energy_dim());
    sys.register_unit("GeV", {1.602176634, -7}, energy_dim());
    sys.register_unit("nb", {1.0, -37}, cross_section_dim());
    sys.register_unit("pb", {1.0, -40}, cross_section_dim());
    sys.register_unit("fb", {1.0, -43}, cross_section_dim());
    sys.register_unit("V", {1.0, 3}, voltage_dim());
    sys.register_unit("mV", {1.0, 0}, voltage_dim());
    sys.register_unit("ADC", {1.0, 0}, fhicl4::dimension_vec::base("ADC"));
    return sys;
  }

} // namespace fhicl4_test

#endif /* fhiclcpp4_test_test_unit_catalog_h */

// Local Variables:
// mode: c++
// End:
