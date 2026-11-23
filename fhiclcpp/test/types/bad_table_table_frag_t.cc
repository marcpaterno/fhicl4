#include "fhiclcpp/types/Table.h"
#include "fhiclcpp/types/TableFragment.h"

using namespace fhicl;

struct Config {};

int
main()
{
  [[maybe_unused]] Table<TableFragment<Config>> t{Name{"Table"}};
}
