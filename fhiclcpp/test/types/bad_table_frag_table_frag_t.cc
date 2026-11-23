#include "fhiclcpp/types/TableFragment.h"

using namespace fhicl;

struct Config {};

int
main()
{
  [[maybe_unused]] TableFragment<TableFragment<Config>> tf;
}
