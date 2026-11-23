#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

struct Config {};

int
main()
{
  [[maybe_unused]] OptionalAtom<TableFragment<Config>> oa{1};
}
