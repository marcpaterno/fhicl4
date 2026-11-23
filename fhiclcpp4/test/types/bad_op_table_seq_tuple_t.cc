#include "fhiclcpp4/types/OptionalTable.h"
#include <tuple>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<std::tuple<int, char, double>> ot{
    Name{"OptionalTable"}, 1};
}
