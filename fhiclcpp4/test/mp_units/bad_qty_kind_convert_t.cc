#include "fhiclcpp4/mp_units/Quantity.h"
#include "fhiclcpp4/test/mp_units/test_mp_units_kinds.h"

int
main()
{
  using fhicl4_mp_test::nb;
  using ::mp_units::si::unit_symbols::mm;
  fhicl4::Quantity<::mp_units::square(mm)> const pad{10.0 *
                                                     ::mp_units::square(mm)};
  // Unconstrained geometric Area must NOT implicitly convert downward into
  // specialized effective_cross_section.
  fhicl4::Quantity<nb> const bad = pad;
  (void)bad;
}
