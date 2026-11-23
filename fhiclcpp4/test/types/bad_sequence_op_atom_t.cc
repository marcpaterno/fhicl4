#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<OptionalAtom<int>> os{Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<OptionalAtom<int>, 3> os_2{Name{"Sequence2"}};
}
