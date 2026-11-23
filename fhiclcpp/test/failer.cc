#include "fhiclcpp/ParameterSet.h"
#include "fhiclcpp/exception.h"

#include <iostream>

int
main()
try {
  std::string in("test_config_fail.fcl");
  fhicl::lookup_policy policy{fhicl::lookup_policy::mode::all};
  fhicl::ParameterSet::make(in, policy);
  return 1;
}
catch (fhicl::exception const& e) {
  std::cerr << e.what() << '\n';
  return e.categoryCode() == fhicl::parse_error ? 0 : 1;
}
