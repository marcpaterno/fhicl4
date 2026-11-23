#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Table.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<Atom<int>> t{Name{"Table"}};
}
