#include "fhicl4/types/OptionalDelegatedParameter.h"
#include "fhicl4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Tuple<int, char, OptionalDelegatedParameter> t{
    Name{"Tuple"}};
}
