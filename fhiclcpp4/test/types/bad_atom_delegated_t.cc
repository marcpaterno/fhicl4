#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/DelegatedParameter.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Atom<DelegatedParameter> oa{1};
}
