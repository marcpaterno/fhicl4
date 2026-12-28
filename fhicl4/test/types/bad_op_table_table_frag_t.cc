#include "fhicl4/types/OptionalTable.h"
#include "fhicl4/types/TableFragment.h"

using namespace fhicl4;

struct Config {};

int
main()
{
  [[maybe_unused]] OptionalTable<TableFragment<Config>> ot{1};
}
