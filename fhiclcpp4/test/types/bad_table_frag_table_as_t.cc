#include "fhiclcpp4/types/TableAs.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<TableAs<int, int>> tf;
}
