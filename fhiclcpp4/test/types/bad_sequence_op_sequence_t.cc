#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<OptionalSequence<int>> os_1{Name{"Sequence1"}};
  [[maybe_unused]] Sequence<OptionalSequence<int, 3>> os_2{Name{"Sequence2"}};
  // array version
  [[maybe_unused]] Sequence<OptionalSequence<int, 3>, 3> os_3{
    Name{"Sequence3"}};
  [[maybe_unused]] Sequence<OptionalSequence<int>, 3> os_4{Name{"Sequence4"}};
}
