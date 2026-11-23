#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/TableAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalAtom<TableAs<int, long>> oa{1};
}
