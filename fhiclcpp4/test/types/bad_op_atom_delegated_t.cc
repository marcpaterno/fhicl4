#include "fhiclcpp4/types/DelegatedParameter.h"
#include "fhiclcpp4/types/OptionalAtom.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalAtom<DelegatedParameter> oa{1};
}
