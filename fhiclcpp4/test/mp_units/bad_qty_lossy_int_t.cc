#include "fhiclcpp4/mp_units/Quantity.h"
#include <mp-units/systems/si/unit_symbols.h>

int
main()
{
  using ::mp_units::si::unit_symbols::mm;
  fhicl4::Quantity<mm, double> const d{5.5 * mm};
  fhicl4::Quantity<mm, int> const bad = d;
  (void)bad;
}
