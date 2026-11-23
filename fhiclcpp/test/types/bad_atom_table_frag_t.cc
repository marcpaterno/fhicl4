#include "fhiclcpp/types/Atom.h"
#include "fhiclcpp/types/TableFragment.h"

using namespace fhicl;

struct Config {};

int
main()
{
  [[maybe_unused]] Atom<TableFragment<Config>> oa{1};
}
