// ======================================================================
//
// test optional atom
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/types/OptionalAtom.h"
#include "fhiclcpp4/types/detail/ParameterSchemaRegistry.h"

#include <iostream>
#include <string>
#include <vector>

using namespace fhicl4;
using namespace fhicl4::detail;
using namespace std;


// [1] Atom<T>
TEST_CASE("optionalAtom_t/optionalAtom_test/optionalAtom_t_01")
{
  ParameterSet p1;
  ParameterSet p2;
  p2.put("optAtom", 1);
  OptionalAtom<int> test{Name("optAtom")};
}
