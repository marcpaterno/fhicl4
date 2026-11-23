
#include "fhiclcpp4/ParameterSet.h"
#include <catch2/catch_test_macros.hpp>

using namespace fhicl4;

TEST_CASE("equalTest/document_test/leading_zeros")
{
  auto const pset1 = ParameterSet::make("x : 5");
  auto const pset2 = ParameterSet::make("x : 005");
  CHECK(pset1 == pset2);
  CHECK(pset1.get<int>("x") == pset2.get<int>("x"));
}
