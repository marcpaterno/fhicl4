#include "fhicl4/types/DelegatedParameter.h"
#include "fhicl4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Tuple<int, char, DelegatedParameter> t{Name{"Tuple"}};
}
