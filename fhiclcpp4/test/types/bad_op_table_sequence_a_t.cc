#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<Sequence<int>> ot{Name{"OptionalTable"}, 1};
}
