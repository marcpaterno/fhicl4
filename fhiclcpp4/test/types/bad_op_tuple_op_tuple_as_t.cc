#include "fhiclcpp4/types/OptionalTuple.h"
#include "fhiclcpp4/types/OptionalTupleAs.h"

#include <tuple>

using namespace fhicl4;

struct ThreeNumbers {
  int i_, j_, k_;
  ThreeNumbers(int i, int j, int k) : i_{i}, j_{j}, k_{k} {}
};

int
main()
{
  [[maybe_unused]] OptionalTuple<int,
                                 char,
                                 OptionalTupleAs<ThreeNumbers(int, int, int)>>
    ot{Name{"OptionalTuple"}};
}
