#include "fhiclcpp4/types/DelegatedParameter.h"
#include "fhiclcpp4/types/Sequence.h"

using namespace fhicl4;

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<DelegatedParameter> os{Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<DelegatedParameter, 3> os_2{Name{"Sequence2"}};
}
