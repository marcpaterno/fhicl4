#include "fhiclcpp4/mp_units/Quantity.h"
#include <mp-units/systems/si/unit_symbols.h>

int
main()
{
  using ::mp_units::si::unit_symbols::mm;
  using ::mp_units::si::unit_symbols::ns;
  fhicl4::Quantity<mm> const x{5.0 * mm};
  fhicl4::Quantity<ns> const y{7.0 * ns};
  bool const bad = (x == y);
  (void)bad;
}
