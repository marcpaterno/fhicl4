#include "fhiclcpp4/ParameterSetRegistry.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/Table.h"
#include "fhiclcpp4/types/TableFragment.h"
#include "fhiclcpp4/types/TupleAs.h"

#include <catch2/catch_test_macros.hpp>
#include <oneapi/tbb/task_group.h>

#include <array>
#include <atomic>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
  using fhicl4::Name;
  using fhicl4::Table;

  struct Flag {
    fhicl4::Atom<bool> flag{fhicl4::Name{"flag"}};
  };

  struct ConfigError : std::runtime_error {
    using std::runtime_error::runtime_error;
  };

  struct FailingConfig : Flag {
    FailingConfig() { throw ConfigError{"configuration failed"}; }
  };

  template <class F>
  bool
  caught_original(F construct)
  {
    try {
      construct();
    }
    catch (ConfigError const& e) {
      return std::string_view{e.what()} == "configuration failed";
    }
    return false;
  }

  bool
  fail_table()
  {
    return caught_original([] { Table<FailingConfig> failed{Name{"Failed"}}; });
  }

  struct FailingIgnoreProvider {
    static thread_local std::optional<fhicl4::Atom<int>> escaped;

    std::set<std::string>
    operator()() const
    {
      escaped.emplace(Name{"escaped"});
      throw ConfigError{"configuration failed"};
    }
  };

  thread_local std::optional<fhicl4::Atom<int>> FailingIgnoreProvider::escaped;

  struct FailingDefault {
    static thread_local std::optional<fhicl4::Atom<int>> escaped;

    explicit FailingDefault(int) {}
    FailingDefault(FailingDefault const&)
    {
      escaped.emplace(Name{"escaped_default"});
      throw ConfigError{"configuration failed"};
    }
  };

  thread_local std::optional<fhicl4::Atom<int>> FailingDefault::escaped;

  struct Siblings {
    explicit Siblings(bool fail = false)
      : caught_child{fail && fail_table()}
      , caught_fragment{fail && caught_original([] {
                          fhicl4::TableFragment<FailingConfig> failed;
                        })}
      , caught_provider{fail && caught_original([] {
                          Table<Flag, FailingIgnoreProvider> failed{
                            fhicl4::ParameterSet{}};
                        })}
      , caught_default{fail && caught_original([] {
                         fhicl4::TupleAs<FailingDefault(int)> failed{
                           Name{"tuple"}, FailingDefault{0}};
                       })}
    {}

    fhicl4::Atom<int> first{Name{"first"}};
    bool caught_child;
    bool caught_fragment;
    bool caught_provider;
    bool caught_default;
    fhicl4::Atom<bool> last{Name{"last"}};
  };

  struct Nested {
    fhicl4::Atom<int> value{fhicl4::Name{"value"}};
  };

  struct Config {
    fhicl4::Atom<bool> first{fhicl4::Name{"first"}};
    fhicl4::Table<Nested> nested{fhicl4::Name{"nested"}};
    fhicl4::Atom<int> last{fhicl4::Name{"last"}};
  };

  std::string
  allowed(fhicl4::detail::TableBase const& table)
  {
    std::ostringstream os;
    table.print_allowed_configuration(os);
    return os.str();
  }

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

    auto const nested_pset =
      fhicl4::ParameterSet::make("value: " + std::to_string(value + 100));
    auto const id = fhicl4::ParameterSetRegistry::put(nested_pset).to_string();
    auto const document = "first: false nested: @id::" + id + " last: 98";
    table.validate(fhicl4::ParameterSet::make(document));
    CHECK_FALSE(config.first());
    CHECK(config.nested().value() == value + 100);
    CHECK(config.last() == 98);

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

TEST_CASE("A failed table does not change the next table's keys")
{
  Table<Flag> clean{Name{"Next"}};
  auto const pset = fhicl4::ParameterSet::make("flag: true");
  clean.validate(pset);
  REQUIRE(clean().flag.key() == "Next.flag");
  for (int i = 0; i < 3; ++i) {
    REQUIRE(fail_table());
    Table<Flag> next{Name{"Next"}};
    REQUIRE(next().flag.key() == "Next.flag");
    next.validate(pset);
    CHECK(next().flag());
    CHECK(next().flag() == clean().flag());
    CHECK(allowed(next) == allowed(clean));
  }
}

TEST_CASE("A parent that catches a failure keeps only its live siblings")
{
  Table<Siblings> clean{Name{"Parent"}};
  Table<Siblings> recovered{Name{"Parent"}, true};
  auto const& config = recovered();
  CHECK(config.caught_child);
  CHECK(config.caught_fragment);
  CHECK(config.caught_provider);
  CHECK(config.caught_default);
  REQUIRE(FailingIgnoreProvider::escaped.has_value());
  REQUIRE(FailingDefault::escaped.has_value());
  CHECK(config.first.key() == "Parent.first");
  CHECK(config.last.key() == "Parent.last");

  auto const& members = recovered.members();
  REQUIRE(members.size() == 2);
  FailingIgnoreProvider::escaped.reset();
  FailingDefault::escaped.reset();
  CHECK(members[0] == &config.first);
  CHECK(members[1] == &config.last);
  recovered.validate(fhicl4::ParameterSet::make("first: 27 last: true"));
  CHECK(config.first() == 27);
  CHECK(config.last());
  CHECK(allowed(recovered) == allowed(clean));
}

TEST_CASE("Typed construction keeps nested tables isolated")
{
  fhicl4::Table<Config> first{fhicl4::Name{"First"}};
  Table<Config> const clean_second{Name{"Second"}};
  REQUIRE(fail_table());
  fhicl4::Table<Config> second{fhicl4::Name{"Second"}};
  check(first, "First", 10);
  check(second, "Second", 20);
  CHECK(allowed(second) == allowed(clean_second));

  std::array<std::optional<fhicl4::Table<Config>>, 10> tables;
  std::array<bool, 10> caught{};
  std::atomic<unsigned> active_tasks{0};
  std::atomic<bool> observed_overlap{false};
  oneapi::tbb::task_group tasks;
  for (int i = 0; i < 10; ++i) {
    tasks.run([&, i] {
      if (active_tasks.fetch_add(1, std::memory_order_relaxed) != 0) {
        observed_overlap.store(true, std::memory_order_relaxed);
      }
      caught[i] = fail_table();
      tables[i].emplace(fhicl4::Name{"Top" + std::to_string(i)});
      active_tasks.fetch_sub(1, std::memory_order_relaxed);
    });
  }
  tasks.wait();
  // Report overlap without making correctness depend on available workers.
  CAPTURE(observed_overlap.load(std::memory_order_relaxed));
  for (int i = 0; i < 10; ++i) {
    auto const root = "Top" + std::to_string(i);
    CHECK(caught[i]);
    REQUIRE(tables[i].has_value());
    check(*tables[i], root, i);
    Table<Config> const clean{Name{root}};
    CHECK(allowed(*tables[i]) == allowed(clean));
  }
}
