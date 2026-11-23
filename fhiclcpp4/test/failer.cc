#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"

#include <iostream>

int
main()
try {
  std::string in("test_config_fail.fcl");
  fhicl4::lookup_policy policy{fhicl4::lookup_policy::mode::all};
  fhicl4::ParameterSet::make(in, policy);
  return 1;
}
catch (fhicl4::exception const& e) {
  std::cerr << e.what() << '\n';
  return e.categoryCode() == fhicl4::parse_error ? 0 : 1;
}
