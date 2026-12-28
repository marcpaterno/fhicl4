#include "fhicl4/types/Atom.h"
#include "fhicl4/types/OptionalTable.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<Atom<int>> ot{Name{"OptionalTable"}, 1};
}
