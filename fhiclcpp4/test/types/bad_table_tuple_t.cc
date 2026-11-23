#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<Tuple<int, char, double>> t{Name{"Table"}};
}
