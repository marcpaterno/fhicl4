#include "fhicl4/types/OptionalTable.h"
#include "fhicl4/types/Table.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<Table<int>> ot{Name{"OptionalTable"}, 1};
}
