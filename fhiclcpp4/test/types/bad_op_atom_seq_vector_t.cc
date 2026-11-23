#include "fhiclcpp4/types/OptionalAtom.h"

#include <vector>

int
main()
{
  [[maybe_unused]] fhicl4::OptionalAtom<std::vector<int>> oa{1};
}
