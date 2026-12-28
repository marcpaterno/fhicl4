#include "fhicl4/types/TableAs.h"
#include "fhicl4/types/TableFragment.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<TableAs<int, int>> tf;
}
