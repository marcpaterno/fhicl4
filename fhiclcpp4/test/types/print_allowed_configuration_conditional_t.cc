#include "CondConfig.h"
#include "fhiclcpp4/types/Table.h"
#include <iostream>

using namespace fhicl4;

int
main()
{
  Table<CondConfig> table{Name("pset")};
  table.print_allowed_configuration(std::cout);
}
