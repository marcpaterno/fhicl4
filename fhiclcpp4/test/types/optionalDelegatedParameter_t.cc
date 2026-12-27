
#include <catch2/catch_test_macros.hpp>

#include "FixtureBase.h"
#include "fhiclcpp4/types/OptionalDelegatedParameter.h"

using namespace fhicl4;

namespace {
  struct S {
    OptionalDelegatedParameter nda{Name("nested_optional_delegated_atom")};
    OptionalDelegatedParameter ndt{Name("pset")};
  };

  struct Config {
    OptionalDelegatedParameter dt{Name("optional_delegated_table")};
    OptionalDelegatedParameter ds{Name("optional_delegated_sequence")};
    Table<S> nested{Name("s")};
  };

  struct Fixture : fhiclcpp4_types::FixtureBase<Config> {
    Fixture() : FixtureBase("optionalDelegatedParameter_t.fcl") {}
  };
}


TEST_CASE_METHOD(Fixture, "optionalDelegatedParameter_t/optionalDelegatedParameter_t/optional_delegation_check")
{
  auto const ps = config().dt.get_if_present<ParameterSet>();
  REQUIRE(ps.has_value());
  CHECK_FALSE(ps->is_empty());

  auto const nums = config().ds.get_if_present<std::vector<int>>();
  REQUIRE(nums.has_value());
  CHECK(*nums == std::vector<int>{1, 2, 3});

  auto const greeting = config().nested().nda.get_if_present<std::string>();
  REQUIRE(greeting.has_value());
  CHECK(*greeting == "Hello, Billy");

  CHECK_FALSE(config().nested().ndt.get_if_present<ParameterSet>().has_value());
}
