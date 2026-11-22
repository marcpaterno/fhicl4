
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp/ParameterSet.h"
#include "fhiclcpp/types/Name.h"
#include "fhiclcpp/types/Sequence.h"
#include "fhiclcpp/types/Table.h"
#include "fhiclcpp/types/Tuple.h"
#include "fhiclcpp/types/detail/validationException.h"

#include <string>

using namespace fhicl;
using namespace std;
using namespace string_literals;

namespace {
  using Val_t = Tuple<string, Sequence<string>>;
  struct Config {
    Val_t pars{Name("pars")};
  };

  Table<Config>
  validateConfig(std::string const& cfg)
  {
    auto const ps = ParameterSet::make(cfg);
    Table<Config> validatedConfig{Name("validatedConfig")};
    validatedConfig.validate(ps);
    return validatedConfig;
  }
}


TEST_CASE("nestedValidation_01_t/Nested_Validation/GoodTuple")
{
  string const good{"pars: [X, [Y, Z]]"s};
  std::vector<std::string> const ref{"Y"s, "Z"s};
  auto validatedConfig = validateConfig(good);
  auto const& pars = validatedConfig().pars();
  REQUIRE(std::get<0>(pars) == "X"s);
  REQUIRE(std::get<1>(pars) == ref);
}

TEST_CASE("nestedValidation_01_t/Nested_Validation/BadTuple1")
{
  string const bad{"pars: [ X ]"s};
  REQUIRE_THROWS_AS(validateConfig(bad), detail::validationException);
}

TEST_CASE("nestedValidation_01_t/Nested_Validation/BadTuple2")
{
  string const bad{"pars: [ X, 1 ]"s};
  CHECK_THROWS_AS(validateConfig(bad), fhicl::exception);
}
