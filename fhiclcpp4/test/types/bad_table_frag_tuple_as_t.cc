#include "fhiclcpp4/types/TableFragment.h"
#include "fhiclcpp4/types/TupleAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<TupleAs<int(char, double)>> tf;
}
