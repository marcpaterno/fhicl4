#include "fhicl4/types/TableFragment.h"
#include "fhicl4/types/TupleAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<TupleAs<int(char, double)>> tf;
}
