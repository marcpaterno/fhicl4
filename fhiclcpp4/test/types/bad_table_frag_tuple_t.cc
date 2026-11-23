#include "fhiclcpp4/types/TableFragment.h"
#include "fhiclcpp4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<Tuple<int, char, double>> tf;
}
