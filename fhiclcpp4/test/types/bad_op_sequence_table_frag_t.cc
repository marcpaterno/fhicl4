#include "fhiclcpp4/types/OptionalSequence.h"
#include "fhiclcpp4/types/TableFragment.h"

using namespace fhicl4;

struct Config {};

int
main()
{
  // vector version
  [[maybe_unused]] OptionalSequence<TableFragment<Config>> os{
    Name{"OptionalSequence"}};
  // array version
  [[maybe_unused]] OptionalSequence<TableFragment<Config>, 3> os_2{
    Name{"OptionalSequence2"}};
}
