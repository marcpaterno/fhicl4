#include "fhiclcpp4/types/Table.h"
#include <tuple>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<std::tuple<int, char, float>> t{Name{"Table"}};
}
