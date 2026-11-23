#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalAtom<int>> ot{
    Name{"OptionalTuple"}};
}
