#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<Sequence<int, 3>> t{Name{"Table"}};
}
