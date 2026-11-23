#include "fhiclcpp4/types/OptionalTuple.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<OptionalTuple<int, char, double>> os{
    Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<OptionalTuple<int, char, double>, 3> os_2{
    Name{"Sequence2"}};
}
