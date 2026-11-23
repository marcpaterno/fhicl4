#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/lookup_policy.h"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace fhicl4;

int
main(int argc, char* argv[])
{
  if (argc != 2) {
    std::cerr << "ERROR: expect exactly one argument.\n";
    std::exit(1);
  }

  fhicl4::lookup_policy policy{fhicl4::lookup_policy::mode::all};

  std::string cfg_in(argv[1]);
  auto const pset = ParameterSet::make(cfg_in, policy);
  std::cout << pset.to_string() << std::endl;

  return 0;
}
