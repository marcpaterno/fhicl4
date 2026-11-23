#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<Atom<int>> tf;
}
