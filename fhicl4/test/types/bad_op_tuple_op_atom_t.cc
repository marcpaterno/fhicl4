#include "fhicl4/types/OptionalAtom.h"
#include "fhicl4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalAtom<int>> ot{
    Name{"OptionalTuple"}};
}
