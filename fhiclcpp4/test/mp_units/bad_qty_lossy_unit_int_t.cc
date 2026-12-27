#include "fhiclcpp4/mp_units/Quantity.h"
#include <mp-units/systems/si/unit_symbols.h>

int
main()
{
  using ::mp_units::si::unit_symbols::m;
  using ::mp_units::si::unit_symbols::mm;
  fhicl4::Quantity<mm, int> const fine{500 * mm};
  fhicl4::Quantity<m, int> const bad = fine;
  (void)bad;
}
