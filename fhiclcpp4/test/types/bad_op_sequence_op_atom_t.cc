#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/OptionalSequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] OptionalSequence<OptionalAtom<int>> os{
    Name{"OptionalSequence"}};
  // array version
  [[maybe_unused]] OptionalSequence<OptionalAtom<int>, 3> os_2{
    Name{"OptionalSequence2"}};
}
