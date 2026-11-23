#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/OptionalAtom.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalAtom<Atom<int>> oa{1};
}
