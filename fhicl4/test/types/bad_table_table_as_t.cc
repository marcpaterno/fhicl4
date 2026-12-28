#include "fhicl4/types/Table.h"
#include "fhicl4/types/TableAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<TableAs<int, int>> t{Name{"Table"}};
}
