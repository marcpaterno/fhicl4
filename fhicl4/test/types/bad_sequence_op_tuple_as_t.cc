#include "fhicl4/types/OptionalTupleAs.h"
#include "fhicl4/types/Sequence.h"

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
