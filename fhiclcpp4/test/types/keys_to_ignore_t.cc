// ======================================================================
//
// Test KeysToIgnore functionality of table
//
// ======================================================================


#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/KeysToIgnore.h"
#include "fhiclcpp4/types/Table.h"

#include <iostream>

using namespace fhicl4;
using namespace fhicl4::detail;
using namespace std;

namespace {
  // Config to test against is empty.
  struct Config {
    struct KeysToIgnore {
      std::set<std::string>
      operator()()
      {
        return {"testing"};
      }
    };
  };

  struct KeysToIgnore2 {
    std::set<std::string>
    operator()()
    {
      return {"a", "z"};
    }
  };
}


TEST_CASE("keys_to_ignore_t/keys_to_ignore_t/simple_case")
{
  std::string const config{"testing: \"it works\""};
  auto const pset = ParameterSet::make(config);
  auto test = Table<Config, Config::KeysToIgnore>{pset};
  test.print_allowed_configuration(std::cout);
}

TEST_CASE("keys_to_ignore_t/keys_to_ignore_t/simple_case_2")
{
  std::string const config{"testing: { if: \"it works\" }"};
  auto const pset = ParameterSet::make(config);
  auto test = Table<Config>{pset, Config::KeysToIgnore{}()};
  test.print_allowed_configuration(std::cout);
}

TEST_CASE("keys_to_ignore_t/keys_to_ignore_t/template_test_1")
{
  auto const& ref = Config::KeysToIgnore{}();
  auto const& test = fhicl4::KeysToIgnore<Config::KeysToIgnore>{}();
  CHECK(test == ref);
}

TEST_CASE("keys_to_ignore_t/keys_to_ignore_t/template_test_2")
{
  auto const& ref = {"a", "testing", "z"};
  auto const& test =
    fhicl4::KeysToIgnore<Config::KeysToIgnore, KeysToIgnore2>{}();
  CHECK_THAT(test, Catch::Matchers::RangeEquals(ref));
}

TEST_CASE("keys_to_ignore_t/keys_to_ignore_t/null_case")
{
  auto const& test = fhicl4::KeysToIgnore<>{}();
  CHECK(test.empty());
}
