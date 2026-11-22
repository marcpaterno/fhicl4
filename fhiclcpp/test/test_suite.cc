
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp/lookup_policy.h"
#include "fhiclcpp/ParameterSet.h"

#include <cstdlib>
#include <fstream>
#include <string>

using namespace fhicl;
using namespace std;

void
readFile(string fileName, string& content)
{
  ifstream in(fileName.c_str());
  for (string line; getline(in, line);)
    content.append(line).append("\n");
}


TEST_CASE("test_suite/document_test/doc")
{
  fhicl::lookup_policy policy{fhicl::lookup_policy::mode::nonabsolute};
  auto const test_file = std::getenv("TEST_FILE");
  REQUIRE(test_file != nullptr);
  auto const ps1 = ParameterSet::make(test_file, policy);
  auto const ps2 = ParameterSet::make(ps1.to_string());
  CHECK(ps1 == ps2);

  // Alternative representation.
  auto const ps3 = ParameterSet::make(ps1.to_compact_string());
  CHECK(ps1 == ps3);
}
