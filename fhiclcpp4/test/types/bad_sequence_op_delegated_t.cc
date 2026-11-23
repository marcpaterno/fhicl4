#include "fhiclcpp4/types/OptionalDelegatedParameter.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<OptionalDelegatedParameter> os{Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<OptionalDelegatedParameter, 3> os_2{
    Name{"Sequence2"}};
}
