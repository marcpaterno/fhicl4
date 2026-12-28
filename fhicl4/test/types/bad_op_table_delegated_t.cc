#include "fhicl4/types/DelegatedParameter.h"
#include "fhicl4/types/OptionalTable.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] OptionalTable<DelegatedParameter> ot{Name{"OptionalTable"},
                                                        1};
}
