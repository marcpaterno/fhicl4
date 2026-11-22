#include <catch2/catch_test_macros.hpp>

#include "cetlib/container_algorithms.h"
#include "fhiclcpp/ParameterSet.h"

#include <string>
#include <vector>

using namespace fhicl;
using namespace std::string_literals;

namespace {
  struct SortedNames {
    std::vector<std::string> names;
  };

  SortedNames
  to_sorted_names(std::vector<std::string> const& names)
  {
    SortedNames result{names};
    cet::sort_all(result.names);
    return result;
  }
}


TEST_CASE("get_via_t/via_test/via_test")
{
  auto const config = "number: 5 "
                      "names: ['Esther', 'Julian', 'Bobby']"s;
  auto const pset = ParameterSet::make(config);
  CHECK(pset.get<int>("number") == 5);

  auto check_value = [](int const& i) { return i == 5; };
  auto const supplied_5 = pset.get<bool, int>("number", check_value);
  CHECK(supplied_5);

  auto const sorted_names = pset.get("names", to_sorted_names);
  std::vector const ref{"Bobby"s, "Esther"s, "Julian"s};
  CHECK(sorted_names.names == ref);
}
