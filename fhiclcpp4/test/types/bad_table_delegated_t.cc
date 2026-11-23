#include "fhiclcpp4/types/DelegatedParameter.h"
#include "fhiclcpp4/types/Table.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Table<DelegatedParameter> t{Name{"Table"}};
}
