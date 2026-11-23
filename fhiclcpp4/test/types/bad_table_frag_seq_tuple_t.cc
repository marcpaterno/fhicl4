#include "fhiclcpp4/types/TableFragment.h"
#include <tuple>

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<std::tuple<int, char, float>> tf;
}
