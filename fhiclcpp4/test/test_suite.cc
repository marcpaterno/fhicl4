
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/lookup_policy.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

using namespace fhicl4;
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
  fhicl4::lookup_policy policy{fhicl4::lookup_policy::mode::nonabsolute};
  auto const test_file = std::getenv("TEST_FILE");
  REQUIRE(test_file != nullptr);
  auto const file_path = std::getenv("FHICL_FILE_PATH");
  REQUIRE(file_path != nullptr);
  REQUIRE(std::filesystem::is_regular_file(std::filesystem::path{file_path} /
                                           test_file));
  REQUIRE(std::ifstream{std::filesystem::path{file_path} / test_file}.good());
  auto const expect_failure = std::getenv("TEST_EXPECT_FAILURE");
  REQUIRE(expect_failure != nullptr);
  if (std::string{expect_failure} == "1") {
    CHECK_THROWS_AS(ParameterSet::make(test_file, policy), fhicl4::exception);
    return;
  }
  auto const ps1 = ParameterSet::make(test_file, policy);
  auto const ps2 = ParameterSet::make(ps1.to_string());
  CHECK(ps1 == ps2);

  // Alternative representation.
  auto const ps3 = ParameterSet::make(ps1.to_compact_string());
  CHECK(ps1 == ps3);
}
