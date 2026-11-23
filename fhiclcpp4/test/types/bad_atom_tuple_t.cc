#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Tuple.h"

using namespace fhicl4;

int
main()
{
  [[maybe_unused]] Atom<Tuple<int, char, double>> oa{1};
}
