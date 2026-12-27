#include "fhiclcpp4/mp_units/Quantity.h"
#include "fhiclcpp4/test/mp_units/test_mp_units_kinds.h"

int
main()
{
  using fhicl4_mp_test::ADC;
  using ::mp_units::si::unit_symbols::mV;
  fhicl4::Quantity<ADC> const adc{500.0 * ADC};
  auto const bad = fhicl4::kind_cast<mV>(adc);
  (void)bad;
}
