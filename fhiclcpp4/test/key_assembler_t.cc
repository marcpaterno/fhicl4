
#include "fhiclcpp4/ParameterSet.h"
#include <catch2/catch_test_macros.hpp>

#include <set>
#include <string>
#include <vector>

using namespace fhicl4;

// KeyAssembler is used by ParameterSet::get_all_keys()


TEST_CASE("key_assembler_t/key_assembler_test/t1")
{
  std::string const doc = "p1: {}\n"
                          "p3: {\n"
                          "   a: else\n"
                          "   b: []\n"
                          "   d: [ 11, 12 ]\n"
                          "   p4: { e: f }\n"
                          "   g: [ {h1: i1}, {h2: i2} ]\n"
                          "}\n";
  auto const pset = ParameterSet::make(doc);
  auto const keys = pset.get_all_keys();
  std::set<std::string> const sorted_keys{keys.begin(), keys.end()};

  auto const ref = {"p1",
                    "p3",
                    "p3.a",
                    "p3.b",
                    "p3.d",
                    "p3.d[0]",
                    "p3.d[1]",
                    "p3.p4",
                    "p3.p4.e",
                    "p3.g",
                    "p3.g[0]",
                    "p3.g[0].h1",
                    "p3.g[1]",
                    "p3.g[1].h2"};
  std::set<std::string> const sorted_ref{ref.begin(), ref.end()};
  CHECK(sorted_keys == sorted_ref);
}
