#include "fhiclcpp4/types/OptionalTable.h"
#include <vector>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<std::vector<int>> ot{Name{"OptionalTable"}, 1};
}
