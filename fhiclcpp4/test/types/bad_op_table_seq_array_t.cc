#include "fhiclcpp4/types/OptionalTable.h"
#include <array>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<std::array<int, 3>> ot{1};
}
