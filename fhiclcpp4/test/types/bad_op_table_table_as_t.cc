#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/TableAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<TableAs<int, int>> ot{1};
}
