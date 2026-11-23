#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalSequence<int>> ot{
    Name{"OptionalTuple"}};
}
