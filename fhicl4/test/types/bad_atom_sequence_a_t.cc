#include "fhicl4/types/Atom.h"
#include "fhicl4/types/Sequence.h"

#include <string>

using namespace fhicl4;
using namespace std::string_literals;

int
main()
{
  Atom<Sequence<int, 3>> atom_sequence{Name{"Sequence_a"s}};
}
