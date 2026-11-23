#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/ParameterSet.h"

#include <string>


TEST_CASE("dotted_names/dotted_names_test/dotted_names_t")
{
  std::string text("m1: { val: 3 name: boo} ");
  auto const ps = fhicl4::ParameterSet::make(text);

  CHECK(ps.has_key("m1.val"));
  CHECK(!ps.has_key("m1.val.three"));
  CHECK(ps.get<int>("m1.val") == 3);
  CHECK(ps.get<std::string>("m1.name") == "boo");
  CHECK(!ps.has_key("m0"));
  CHECK(!ps.has_key("m0.nothing.to.see.here"));
}
