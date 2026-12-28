#include "fhicl4/types/OptionalTuple.h"
#include "fhicl4/types/TableFragment.h"

using namespace fhicl4;

class A {};

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, TableFragment<A>> ot{
    Name{"OptionalTuple"}};
}
