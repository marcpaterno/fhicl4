#include "fhicl4/mp_units/Quantity.h"
#include "fhicl4/test/mp_units/test_mp_units_kinds.h"

int
main()
{
  using fhicl4_mp_test::nb;
  using ::mp_units::si::unit_symbols::mm;
  fhicl4::Quantity<::mp_units::square(mm)> const pad{10.0 *
                                                     ::mp_units::square(mm)};
  fhicl4::Quantity<nb> const sigma{6.5 * nb};
  bool const bad = (pad == sigma);
  (void)bad;
}
