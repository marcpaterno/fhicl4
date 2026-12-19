#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Table.h"

#include <catch2/catch_test_macros.hpp>
#include <oneapi/tbb/task_group.h>

#include <array>
#include <optional>
#include <sstream>
#include <string>

namespace {
  struct Nested {
    fhicl4::Atom<int> value{fhicl4::Name{"value"}};
  };

  struct Config {
    fhicl4::Atom<bool> first{fhicl4::Name{"first"}};
    fhicl4::Table<Nested> nested{fhicl4::Name{"nested"}};
    fhicl4::Atom<int> last{fhicl4::Name{"last"}};
  };

  void
  check(fhicl4::Table<Config>& table, std::string const& root, int value)
  {
    auto const& config = table();
    CAPTURE(root);
    CHECK(table.key() == root);
    CHECK(config.first.key() == root + ".first");
    CHECK(config.nested.key() == root + ".nested");
    CHECK(config.nested().value.key() == root + ".nested.value");
    CHECK(config.last.key() == root + ".last");

    auto const& members = table.members();
    REQUIRE(members.size() == 3);
    CHECK(members[0] == &config.first);
    CHECK(members[1] == &config.nested);
    CHECK(members[2] == &config.last);

    table.validate(fhicl4::ParameterSet::make(
      "first: true nested: { value: " + std::to_string(value) + " } last: 99"));
    CHECK(config.first());
    CHECK(config.nested().value() == value);
    CHECK(config.last() == 99);

    std::ostringstream os;
    table.print_allowed_configuration(os);
    auto const printed = os.str();
    auto const top = printed.find(root + ": {");
    auto const first = printed.find("first: ");
    auto const nested = printed.find("nested: {");
    auto const inner = printed.find("value: ");
    auto const last = printed.find("last: ");
    CHECK(top < first);
    CHECK(first < nested);
    CHECK(nested < inner);
    CHECK(inner < last);
    CHECK(last != std::string::npos);
  }
}

TEST_CASE("Typed construction keeps nested tables isolated")
{
  fhicl4::Table<Config> first{fhicl4::Name{"First"}};
  fhicl4::Table<Config> second{fhicl4::Name{"Second"}};
  check(first, "First", 10);
  check(second, "Second", 20);

  std::array<std::optional<fhicl4::Table<Config>>, 10> tables;
  oneapi::tbb::task_group tasks;
  for (int i = 0; i < 10; ++i) {
    tasks.run(
      [&, i] { tables[i].emplace(fhicl4::Name{"Top" + std::to_string(i)}); });
  }
  tasks.wait();
  for (int i = 0; i < 10; ++i) {
    REQUIRE(tables[i].has_value());
    check(*tables[i], "Top" + std::to_string(i), i);
  }
}
