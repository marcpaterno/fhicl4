#include "fhicl4/types/OptionalTable.h"
#include "fhicl4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalTable<int>> ot{
    Name{"OptionalTuple"}};
}
