#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

struct Config {};

int
main()
{
  // vector version
  [[maybe_unused]] Sequence<TableFragment<Config>> os{Name{"Sequence"}};
  // array version
  [[maybe_unused]] Sequence<TableFragment<Config>, 3> os_2{Name{"Sequence2"}};
}
