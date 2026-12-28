#include "fhicl4/types/Atom.h"
#include "fhicl4/types/DelegatedParameter.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Atom<DelegatedParameter> oa{1};
}
