
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/Sequence.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/Tuple.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/validationException.h"

#include <string>

using namespace fhicl4;
using namespace std;
using namespace string_literals;

namespace {
  using Val_t = Sequence<Tuple<string, Sequence<string>>>;

  struct NestedConfig {

    using Default_t = Val_t::default_type;
    using DefaultElement_t = Val_t::default_type::value_type;

    explicit NestedConfig(Default_t defaultPars = {})
      : pars(Name("pars"), std::move(defaultPars))
    {}

    Val_t pars;
  };

  struct Config {
    Table<NestedConfig> nested{Name("nested")};
    Table<NestedConfig> nestedWithDef{
      Name("nestedWithDef"),
      NestedConfig::Default_t{
        NestedConfig::DefaultElement_t{"T", {"U", "V", "W"}}}};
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

TEST_CASE("nestedValidation_03_t/Nested_Validation/GoodTuple1")
{
  string const good{"nested: { pars: [[A, [B]], [X, [Y, Z]]] }"s};
  std::vector<std::string> const ref1{"B"s};
  std::vector<std::string> const ref2{"Y"s, "Z"s};
  std::vector<std::string> const ref3{"U"s, "V"s, "W"s};
  auto validatedConfig = validateConfig(good);
  auto const& pars = validatedConfig().nested().pars();
  REQUIRE(pars.size() == 2ull);
  CHECK(std::get<0>(pars[0]) == "A"s);
  CHECK(std::get<1>(pars[0]) == ref1);
  CHECK(std::get<0>(pars[1]) == "X"s);
  CHECK(std::get<1>(pars[1]) == ref2);
  auto const& defaultedPars = validatedConfig().nestedWithDef().pars();
  REQUIRE(defaultedPars.size() == 1ull);
  CHECK(std::get<0>(defaultedPars[0]) == "T"s);
  CHECK(std::get<1>(defaultedPars[0]) == ref3);
}

TEST_CASE("nestedValidation_03_t/Nested_Validation/GoodTuple2")
{
  string const good{"nested: { pars: [[A, [B]], [X, [Y, Z]]] }\n"s +
                    "nestedWithDef: { pars: [[M, [N, O, P, Q]], [R, [S]]] }"s};
  std::vector<std::string> const ref1{"B"s};
  std::vector<std::string> const ref2{"Y"s, "Z"s};
  std::vector<std::string> const ref3{"N"s, "O"s, "P"s, "Q"s};
  std::vector<std::string> const ref4{"S"s};
  auto validatedConfig = validateConfig(good);
  auto const& pars = validatedConfig().nested().pars();
  REQUIRE(pars.size() == 2ull);
  CHECK(std::get<0>(pars[0]) == "A"s);
  CHECK(std::get<1>(pars[0]) == ref1);
  CHECK(std::get<0>(pars[1]) == "X"s);
  CHECK(std::get<1>(pars[1]) == ref2);
  auto const& defaultedPars = validatedConfig().nestedWithDef().pars();
  REQUIRE(defaultedPars.size() == 2ull);
  CHECK(std::get<0>(defaultedPars[0]) == "M"s);
  CHECK(std::get<1>(defaultedPars[0]) == ref3);
  CHECK(std::get<0>(defaultedPars[1]) == "R"s);
  CHECK(std::get<1>(defaultedPars[1]) == ref4);
}

TEST_CASE("nestedValidation_03_t/Nested_Validation/BadTuple1")
{
  string const bad{"nested: { pars: [[A], [X, [Y, Z]]] }"s};
  REQUIRE_THROWS_AS(validateConfig(bad), detail::validationException);
  REQUIRE(detail::ConstructionScope::empty());
}

TEST_CASE("nestedValidation_03_t/Nested_Validation/BadTuple2")
{
  string const bad{"nested: { pars: [[A]] }"s};
  REQUIRE_THROWS_AS(validateConfig(bad), detail::validationException);
  REQUIRE(detail::ConstructionScope::empty());
}

TEST_CASE("nestedValidation_03_t/Nested_Validation/BadTuple3")
{
  string const bad{"nested: { pars: [[A, 7]] }"s};
  REQUIRE_THROWS_AS(validateConfig(bad), fhicl4::exception);
  REQUIRE(detail::ConstructionScope::empty());
}

TEST_CASE("nestedValidation_03_t/Nested_Validation/BadTuple4")
{
  string const bad{"nested: { pars: [[A, [7]]] }\n"s +
                   "nestedWithDef: { pars: [[A]]}"s};
  REQUIRE_THROWS_AS(validateConfig(bad), detail::validationException);
  REQUIRE(detail::ConstructionScope::empty());
}
