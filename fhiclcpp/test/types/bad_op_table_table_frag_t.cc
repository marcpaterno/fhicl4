#include "fhiclcpp/types/OptionalTable.h"
#include "fhiclcpp/types/TableFragment.h"

using namespace fhicl;

struct Config {};

int
main()
{
  [[maybe_unused]] OptionalTable<TableFragment<Config>> ot{1};
}
