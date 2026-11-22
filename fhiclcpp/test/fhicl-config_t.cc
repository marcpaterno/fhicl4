#include "fhiclcpp/lookup_policy.h"
#include "fhiclcpp/ParameterSet.h"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace fhicl;

int
main(int argc, char* argv[])
{
  if (argc != 2) {
    std::cerr << "ERROR: expect exactly one argument.\n";
    std::exit(1);
  }

  fhicl::lookup_policy policy{fhicl::lookup_policy::mode::all};

  std::string cfg_in(argv[1]);
  auto const pset = ParameterSet::make(cfg_in, policy);
  std::cout << pset.to_string() << std::endl;

  return 0;
}
