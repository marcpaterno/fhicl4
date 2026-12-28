#include "fhicl4/types/OptionalAtom.h"
#include "fhicl4/types/TableFragment.h"

using namespace fhicl4;

struct Config {};

int
main()
{
  [[maybe_unused]] OptionalAtom<TableFragment<Config>> oa{1};
}
