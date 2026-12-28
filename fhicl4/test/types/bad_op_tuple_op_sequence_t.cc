#include "fhicl4/types/OptionalSequence.h"
#include "fhicl4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalSequence<int>> ot{
    Name{"OptionalTuple"}};
}
