#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<Table<int>> tf;
}
