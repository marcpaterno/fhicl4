#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/OptionalTupleAs.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] OptionalSequence<OptionalTupleAs<int(char, double)>> os{
    Name{"OptionalSequence"}};
  // array version
  [[maybe_unused]] OptionalSequence<OptionalTupleAs<int(char, double)>, 3> os_2{
    Name{"OptionalSequence2"}};
}
