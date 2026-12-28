#include "fhicl4/types/OptionalSequence.h"
#include "fhicl4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Tuple<int, char, OptionalSequence<int>> t{Name{"Tuple"}};
}
