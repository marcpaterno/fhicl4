#include "fhiclcpp4/types/DelegatedParameter.h"
#include "fhiclcpp4/types/OptionalSequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] OptionalSequence<DelegatedParameter> os{
    Name{"OptionalSequence"}};
  // array version
  [[maybe_unused]] OptionalSequence<DelegatedParameter, 3> os_2{
    Name{"OptionalSequence2"}};
}
