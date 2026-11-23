#include "fhiclcpp4/types/OptionalDelegatedParameter.h"
#include "fhiclcpp4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalDelegatedParameter> ot{
    Name{"OptionalTuple"}};
}
