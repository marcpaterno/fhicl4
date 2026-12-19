#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/DatabaseSupport.h"
#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/lookup_policy.h"

#include <string>
#include <vector>

TEST_CASE("File and in-memory decomposition preserve canonical records")
{
  std::string file;
  std::vector<std::string> expected;
  SECTION("No nesting")
  {
    file = "db_0.fcl";
    expected = {R"(a:[1,2,3] b:"cow" c:1.03e1)"};
  }
  SECTION("Two levels of nesting")
  {
    file = "db_1.fcl";
    expected = {R"(a:1.025e1 b:{a:"cow" z:{q:"moose"}})",
                R"(a:"cow" z:{q:"moose"})",
                R"(q:"moose")"};
  }
  SECTION("Sequence of tables")
  {
    file = "db_2.fcl";
    expected = {"a:[{},{b:10}]", "", "b:10"};
  }

  std::vector<std::string> records;
  std::vector<std::string> hashes;
  fhicl4::decompose_fhicl(file, records, hashes);
  REQUIRE(records == expected);
  REQUIRE(hashes.size() == records.size());
  for (std::size_t i = 0; i < records.size(); ++i) {
    auto const pset = fhicl4::ParameterSet::make(records[i]);
    CHECK(pset.to_string() == expected[i]);
    CHECK(pset.id().to_string() == hashes[i]);
  }

  fhicl4::lookup_policy policy;
  auto const pset = fhicl4::ParameterSet::make(file, policy);
  std::vector<std::string> memory_records;
  std::vector<std::string> memory_hashes;
  fhicl4::decompose_parameterset(pset, memory_records, memory_hashes);
  CHECK(memory_records == expected);
  CHECK(memory_hashes == hashes);
}
