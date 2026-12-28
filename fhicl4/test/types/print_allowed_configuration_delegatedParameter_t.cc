#include "fhicl4/types/DelegatedParameter.h"
#include "fhicl4/types/OptionalDelegatedParameter.h"
#include "fhicl4/types/Table.h"

#include <iostream>

using namespace fhicl4;

namespace {
  struct S {
    DelegatedParameter dp{Name("my_nested_delegate")};
    OptionalDelegatedParameter odp{Name("my_optional_nested_delegate")};
  };

  struct Config {
    DelegatedParameter dp{Name("my_delegate")};
    Table<S> s{Name("s")};
  };
}

int
main()
{
  Table<Config> pset{Name("pset")};
  pset.print_allowed_configuration(std::cout);
}
