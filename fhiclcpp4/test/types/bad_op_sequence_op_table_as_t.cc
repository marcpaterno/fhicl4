#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/OptionalTableAs.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] OptionalSequence<OptionalTableAs<int, int>> os{
    Name{"OptionalSequence"}};
  // array version
  [[maybe_unused]] OptionalSequence<OptionalTableAs<int, int>, 3> os_2{
    Name{"OptionalSequence2"}};
}
