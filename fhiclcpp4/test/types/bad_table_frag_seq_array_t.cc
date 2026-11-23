#include "fhiclcpp4/types/TableFragment.h"
#include <array>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<std::array<int, 3>> tf;
}
