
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
  ParameterSet ps;
  CHECK(config().dt.get_if_present(ps));

  std::vector<int> nums;
  CHECK(config().ds.get_if_present(nums));

  std::string greeting;
  CHECK(config().nested().nda.get_if_present(greeting));
  CHECK(greeting == "Hello, Billy");

  ps = ParameterSet{};
  CHECK(not config().nested().ndt.get_if_present(ps));
  CHECK(ps.is_empty());
}
