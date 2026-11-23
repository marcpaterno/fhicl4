#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Tuple<int, char, OptionalTable<int>> t{Name{"Tuple"}};
}
