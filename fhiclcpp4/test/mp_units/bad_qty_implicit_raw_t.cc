#include "fhiclcpp4/mp_units/Quantity.h"
#include <mp-units/systems/si/unit_symbols.h>

int
main()
{
  using ::mp_units::si::unit_symbols::mm;
  fhicl4::Quantity<mm> const x{5.0 * mm};
  double const bad = x;
  (void)bad;
}
