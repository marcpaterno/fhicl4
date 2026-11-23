#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TableFragment.h"

#include <iostream>
#include <string>

namespace {

  using namespace fhicl4;

  //============================================================================
  // Job configuration
  //

  struct S {
    Atom<std::string> test{Name("test"), Comment("this works")};
    Sequence<int> sequence{Name("sequence")};
    Sequence<double, 5> array{Name("array")};
  };

  struct Config {
    TableFragment<S> test;
  };
}

int
main()
{
  Table<Config> pset{Name("pset")};
  pset.print_allowed_configuration(std::cout);
}
