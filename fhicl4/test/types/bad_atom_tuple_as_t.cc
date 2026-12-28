#include "fhicl4/types/Atom.h"
#include "fhicl4/types/TupleAs.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Atom<TupleAs<long(int)>> oa{1};
}
