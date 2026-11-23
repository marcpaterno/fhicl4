#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] OptionalSequence<OptionalTuple<int, char, double>> os{
    Name{"OptionalSequence"}};
  // array version
  [[maybe_unused]] OptionalSequence<OptionalTuple<int, char, double>, 3> os_2{
    Name{"OptionalSequence2"}};
}
