#include "fhicl4/types/OptionalTableAs.h"
#include "fhicl4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<OptionalTableAs<int, int>> os{Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<OptionalTableAs<int, int>, 3> os_2{
    Name{"Sequence2"}};
}
