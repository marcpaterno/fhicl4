#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<Sequence<int, 3>> tf;
}
