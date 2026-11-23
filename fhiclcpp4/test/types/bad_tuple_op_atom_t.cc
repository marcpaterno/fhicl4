#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Tuple<int, char, OptionalAtom<int>> t{Name{"Tuple"}};
}
