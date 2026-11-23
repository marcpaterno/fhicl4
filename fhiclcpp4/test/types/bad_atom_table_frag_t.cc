#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

struct Config {};

int
main()
{
  [[maybe_unused]] Atom<TableFragment<Config>> oa{1};
}
