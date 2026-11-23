#include "fhiclcpp4/types/OptionalTuple.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

class A {};

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, TableFragment<A>> ot{
    Name{"OptionalTuple"}};
}
