#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Sequence.h"

#include <string>

using namespace fhicl4;
using namespace std::string_literals;

int
main()
{
  Atom<Sequence<int>> atom_sequence{Name{"Sequence_v"s}};
}
