#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<OptionalTable<int>> os{Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<OptionalTable<int>, 3> os_2{Name{"Sequence2"}};
}
