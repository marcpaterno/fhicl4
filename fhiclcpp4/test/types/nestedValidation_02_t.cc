
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/Tuple.h"
#include "fhiclcpp4/types/detail/validationException.h"

#include <string>

using namespace fhicl4;
using namespace std;
using namespace string_literals;

namespace {
  using Val_t = Sequence<Tuple<string, Sequence<string>>>;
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


TEST_CASE("nestedValidation_02_t/Nested_Validation/GoodTuple1")
{
  string const good{"pars: [[A, [B]], [X, [Y, Z]]]"s};
  std::vector<std::string> const ref1{"B"s};
  std::vector<std::string> const ref2{"Y"s, "Z"s};
  auto validatedConfig = validateConfig(good);
  auto const& pars = validatedConfig().pars();
  REQUIRE(pars.size() == 2ull);
  REQUIRE(std::get<0>(pars[0]) == "A"s);
  REQUIRE(std::get<1>(pars[0]) == ref1);
  REQUIRE(std::get<0>(pars[1]) == "X"s);
  REQUIRE(std::get<1>(pars[1]) == ref2);
}

TEST_CASE("nestedValidation_02_t/Nested_Validation/BadTuple1")
{
  string const bad{"pars: [[A], [X, [Y, Z]]]"s};
  REQUIRE_THROWS_AS(validateConfig(bad), detail::validationException);
}

TEST_CASE("nestedValidation_02_t/Nested_Validation/BadTuple2")
{
  string const bad{"pars: [[A]]"s};
  REQUIRE_THROWS_AS(validateConfig(bad), detail::validationException);
}

TEST_CASE("nestedValidation_02_t/Nested_Validation/BadTuple3")
{
  string const bad{"pars: [[A, 7]]"s};
  REQUIRE_THROWS_AS(validateConfig(bad), fhicl4::exception);
}
