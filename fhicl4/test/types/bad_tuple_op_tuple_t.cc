#include "fhicl4/types/OptionalTuple.h"
#include "fhicl4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Tuple<int, char, OptionalTuple<int, char, float>> t{
    Name{"Tuple"}};
}
