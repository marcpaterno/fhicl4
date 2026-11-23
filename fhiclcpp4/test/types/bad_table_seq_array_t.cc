#include "fhiclcpp4/types/Table.h"
#include <array>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<std::array<int, 3>> t{Name{"Table"}};
}
