#include "fhiclcpp4/types/Table.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<Table<int>> t{Name{"Table"}};
}
