#include "fhiclcpp4/types/Atom.h"

#include <string>
#include <tuple>

using namespace fhicl4;
using namespace std::string_literals;

int
main()
{
  Atom<std::tuple<int, int>> tuple_atom{Name{"Tuple"s}};
}
