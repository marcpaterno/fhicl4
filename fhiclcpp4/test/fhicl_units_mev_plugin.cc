#include "fhiclcpp4/test/test_unit_catalog.h"
#include "fhiclcpp4/unit_system.h"

extern "C" __attribute__((visibility("default"))) fhicl4::unit_system const*
fhicl_get_unit_system()
{
  static fhicl4::unit_system const catalog =
    fhicl4_test::make_hep_catalog(false);
  return &catalog;
}
