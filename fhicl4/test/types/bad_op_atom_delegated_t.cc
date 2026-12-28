#include "fhicl4/types/DelegatedParameter.h"
#include "fhicl4/types/OptionalAtom.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalAtom<DelegatedParameter> oa{1};
}
