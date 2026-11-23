#include "fhiclcpp4/types/OptionalAtom.h"

#include <tuple>

int
main()
{
  [[maybe_unused]] fhicl4::OptionalAtom<std::tuple<int, long, double>> oa{1};
}
