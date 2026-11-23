#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalTable<int>> ot{
    Name{"OptionalTuple"}};
}
