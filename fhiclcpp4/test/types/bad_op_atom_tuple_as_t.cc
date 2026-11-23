#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/TupleAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalAtom<TupleAs<int(double, long)>> oa{1};
}
