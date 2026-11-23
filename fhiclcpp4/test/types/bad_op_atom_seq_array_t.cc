#include "fhiclcpp4/types/OptionalAtom.h"

#include <array>

using namespace fhicl4;
int
main()
{
  [[maybe_unused]] OptionalAtom<std::array<int, 1>> oa{1};
}
