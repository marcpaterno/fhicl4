#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalAtom<Sequence<int, 2>> oa{1};
}
