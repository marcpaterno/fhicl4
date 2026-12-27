#include "fhiclcpp4/mp_units/Quantity.h"
#include <mp-units/systems/si/unit_symbols.h>

int
main()
{
  using ::mp_units::si::unit_symbols::mm;
  // Forgetting a boundary firewall such as from_larsoft_length(5.0) must fail.
  fhicl4::Quantity<mm> const bad = 5.0;
  (void)bad;
}
