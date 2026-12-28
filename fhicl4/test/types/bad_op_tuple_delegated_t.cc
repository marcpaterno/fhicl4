#include "fhicl4/types/DelegatedParameter.h"
#include "fhicl4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, DelegatedParameter> ot{
    Name{"OptionalTuple"}};
}
