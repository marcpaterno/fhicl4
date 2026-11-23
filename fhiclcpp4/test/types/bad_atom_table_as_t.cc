#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/TableAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Atom<TableAs<int, int>> oa{1};
}
