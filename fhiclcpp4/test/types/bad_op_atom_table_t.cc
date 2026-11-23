#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/Table.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalAtom<Table<int>> oa{1};
}
