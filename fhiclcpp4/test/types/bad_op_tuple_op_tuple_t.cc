#include "fhiclcpp4/types/OptionalTuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTuple<int, char, OptionalTuple<int, char, float>> ot{
    Name{"OptionalTuple"}};
}
