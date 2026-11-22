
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

  struct ArrayConfig {
    Sequence<string, 2> composers{Name{"composers"}, {"Mahler", "Elgar"}};
  };

  struct TupleConfig {
    Tuple<string, unsigned> ages{Name{"ages"}, {"David"s, 9}};
  };

  template <typename T>
  Table<T>
  validate(std::string const& cfg)
  {
    Table<T> validated_config{Name("validatedConfig")};
    validated_config.validate(ParameterSet::make(cfg));
    return validated_config;
  }
}


TEST_CASE("bounded_sequences_with_defaults_t/bounded_sequence_with_defaults/GoodArray")
{
  string const good{};
  auto const& validated = validate<ArrayConfig>(good);
  CHECK(validated().composers(0) == "Mahler"s);
  CHECK(validated().composers(1) == "Elgar"s);
}

TEST_CASE("bounded_sequences_with_defaults_t/bounded_sequence_with_defaults/GoodTuple")
{
  string const good{};
  auto const& validated = validate<TupleConfig>(good);
  CHECK(validated().ages.get<0>() == "David"s);
  CHECK(validated().ages.get<1>() == 9u);
}

/*TEST_CASE("bounded_sequences_with_defaults_t/bounded_sequence_with_defaults/BadSequence")
{
  string const bad{"composers: [Beethoven]"};
  // Because the 'composers' parameter is a bounded sequence of atomic
  // types, the preset_value function indirectly throws a
  // fhicl::exception instead of a fhicl::detail::validationException.
  // This should probably be fixed at some point.
  REQUIRE_THROWS_AS(validate<ArrayConfig>(bad), fhicl::exception);
}*/

TEST_CASE("bounded_sequences_with_defaults_t/bounded_sequence_with_defaults/BadTuple")
{
  string const bad{"ages: [Jenny]"};
  REQUIRE_THROWS_AS(validate<TupleConfig>(bad), detail::validationException);
}
