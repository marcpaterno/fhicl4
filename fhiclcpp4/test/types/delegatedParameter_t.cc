
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include "FixtureBase.h"
#include "fhiclcpp4/types/DelegatedParameter.h"
#include "fhiclcpp4/types/OptionalDelegatedParameter.h"

#include <string>

using namespace fhicl4;
using namespace std::string_literals;

namespace {
  struct S {
    DelegatedParameter da{Name("delegated_atom")};
    OptionalDelegatedParameter oda{Name("optional_delegated_atom")};
  };

  struct Config {
    DelegatedParameter dt{Name("delegated_table")};
    DelegatedParameter ds{Name("delegated_sequence")};
    Table<S> nested{Name("s")};
  };

  struct Fixture : fhiclcpp4_types::FixtureBase<Config> {
    Fixture() : FixtureBase("delegatedParameter_t.fcl") {}
  };

  void
  receive_PSet(ParameterSet const& pset)
  {
    std::set<std::string> const ref{
      "everything", "everything[0]", "you", "imagine"};
    auto const& test = pset.get_all_keys();
    CHECK_THAT(test, Catch::Matchers::RangeEquals(ref));
  }

  void
  receive_vector(std::vector<int> const& v)
  {
    std::vector const ref{1, 2, 3};
    CHECK(v == ref);
  }

  void
  receive_int(int const i)
  {
    CHECK(i == 3);
  }
}


TEST_CASE_METHOD(Fixture, "delegatedParameter_t/delegatedParameter_t/delegation_check")
{
  receive_PSet(config().dt.get<ParameterSet>());
  receive_vector(config().ds.get<std::vector<int>>());
  receive_int(config().nested().da.get<int>());
  auto const maybe_string = config().nested().oda.get_if_present<std::string>();
  REQUIRE(maybe_string.has_value());
  CHECK("Hello, Billy"s == *maybe_string);
}
