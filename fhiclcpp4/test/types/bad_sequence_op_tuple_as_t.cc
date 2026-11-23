#include "fhiclcpp4/types/OptionalTupleAs.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<OptionalTupleAs<int(char, double)>> os{
    Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<OptionalTupleAs<int(char, double)>, 3> os_2{
    Name{"Sequence2"}};
}
