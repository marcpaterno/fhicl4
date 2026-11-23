#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TupleAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<TupleAs<int(char, double)>> t{Name{"Table"}};
}
