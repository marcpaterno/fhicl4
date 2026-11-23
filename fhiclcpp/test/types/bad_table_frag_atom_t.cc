#include "fhiclcpp/types/Atom.h"
#include "fhiclcpp/types/TableFragment.h"

using namespace fhicl;

int
main()
{
  [[maybe_unused]] TableFragment<Atom<int>> tf;
}
