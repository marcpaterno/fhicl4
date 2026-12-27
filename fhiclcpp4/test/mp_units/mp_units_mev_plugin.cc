#include "fhiclcpp4/test/mp_units/test_mp_units_catalog.h"
#include "fhiclcpp4/unit_system.h"

extern "C" __attribute__((visibility("default"))) fhicl4::unit_system const*
fhicl_get_unit_system()
{
  return &fhicl4_mp_test::mev_catalog();
}
