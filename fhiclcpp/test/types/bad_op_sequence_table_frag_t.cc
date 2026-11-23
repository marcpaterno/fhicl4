#include "fhiclcpp/types/OptionalSequence.h"
#include "fhiclcpp/types/TableFragment.h"

using namespace fhicl;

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
