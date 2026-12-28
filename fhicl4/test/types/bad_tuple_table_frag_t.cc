#include "fhicl4/types/TableFragment.h"
#include "fhicl4/types/Tuple.h"

using namespace fhicl4;

class A {};

int
main()
{
  [[maybe_unused]] Tuple<int, char, TableFragment<A>> tu{Name{"Tuple"}};
}
