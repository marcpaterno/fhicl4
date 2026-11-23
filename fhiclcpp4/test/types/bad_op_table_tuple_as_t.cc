#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/TupleAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<TupleAs<long(int)>> ot{Name{"OptionalTable"}};
}
