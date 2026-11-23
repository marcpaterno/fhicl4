#include "fhiclcpp/types/OptionalAtom.h"
#include "fhiclcpp/types/TableFragment.h"

using namespace fhicl;

struct Config {};

int
main()
{
  [[maybe_unused]] OptionalAtom<TableFragment<Config>> oa{1};
}
