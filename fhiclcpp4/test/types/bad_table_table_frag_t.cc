#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

struct Config {};

int
main()
{
  [[maybe_unused]] Table<TableFragment<Config>> t{Name{"Table"}};
}
