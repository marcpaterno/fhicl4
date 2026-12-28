#include "fhicl4/types/OptionalDelegatedParameter.h"
#include "fhicl4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalDelegatedParameter> ot{
    Name{"OptionalTuple"}};
}
