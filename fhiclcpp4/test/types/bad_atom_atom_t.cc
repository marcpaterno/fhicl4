#include "fhiclcpp4/types/Atom.h"

#include <string>

using namespace fhicl4;
using namespace std::string_literals;

int
main()
{
  Atom<Atom<int>> atom_atom{Name{"Atom"s}};
}
