#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TableAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<TableAs<int, int>> t{Name{"Table"}};
}
