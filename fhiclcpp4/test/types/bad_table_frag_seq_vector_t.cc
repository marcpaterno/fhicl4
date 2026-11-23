#include "fhiclcpp4/types/TableFragment.h"
#include <vector>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<std::vector<int>> tf;
}
