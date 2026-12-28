#include "fhicl4/types/TableFragment.h"
#include "fhicl4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] TableFragment<Tuple<int, char, double>> tf;
}
