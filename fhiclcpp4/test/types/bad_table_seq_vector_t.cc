#include "fhiclcpp4/types/Table.h"
#include <vector>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<std::vector<int>> t{Name{"Table"}};
}
