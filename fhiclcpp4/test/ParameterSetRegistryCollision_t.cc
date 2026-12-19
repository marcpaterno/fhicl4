#include "fhiclcpp4/ParameterSetRegistry.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>
#include <oneapi/tbb/task_group.h>

#include <array>
#include <atomic>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace fhicl4;

namespace {
  constexpr std::string_view original_bytes =
    R"(collision_probe:"Long enough to survive a future compact ID round trip unchanged")";
  constexpr std::string_view different_bytes =
    R"(collision_probe:"Long enough to survive a future compact ID round trip unchanged" extra:1)";

  auto const collision = Catch::Matchers::Predicate<fhicl4::exception>(
    [](auto const& e) { return e.categoryCode() == cant_insert; });

  struct KeyedIterator {
    using value_type = ParameterSetRegistry::value_type;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::forward_iterator_tag;
    using pointer = value_type const*;
    using reference = std::reference_wrapper<value_type const>;

    reference
    operator*() const
    {
      return *current;
    }
    KeyedIterator&
    operator++()
    {
      ++current;
      return *this;
    }
    KeyedIterator
    operator++(int)
    {
      auto const previous = *this;
      ++*this;
      return previous;
    }
    bool operator==(KeyedIterator const&) const = default;

    pointer current{};
  };
}

void
ParameterSetID::reset(ParameterSet const& ps)
{
  auto const bytes = ps.to_string();
  if (bytes != original_bytes && bytes != different_bytes) {
    throw std::logic_error{"Unexpected input to collision fixture digest"};
  }
  *this = ParameterSetID{std::string(max_str_size(), '1')};
}

TEST_CASE(
  "All registration paths reject different canonical bytes for the same ID")
{
  auto const original = ParameterSet::make(std::string{original_bytes});
  auto const equal = ParameterSet::make(std::string{original_bytes} + "\n");
  auto const different = ParameterSet::make(std::string{different_bytes});
  auto const id = original.id();
  REQUIRE(equal.id() == id);
  REQUIRE(different.id() == id);
  REQUIRE(original.to_string() == original_bytes);
  REQUIRE(different.to_string() == different_bytes);
  REQUIRE(ParameterSetRegistry::put(original) == id);
  auto const size = ParameterSetRegistry::size();
  auto check_original = [&] {
    CHECK(ParameterSetRegistry::size() == size);
    CHECK(ParameterSetRegistry::has(id));
    ParameterSet found;
    REQUIRE(ParameterSetRegistry::get(id, found));
    CHECK(found.to_string() == original_bytes);
    CHECK(ParameterSetRegistry::get(id).to_string() == original_bytes);
  };

  SECTION("single value")
  {
    CHECK(ParameterSetRegistry::put(equal) == id);
    CHECK_THROWS_MATCHES(
      ParameterSetRegistry::put(different), fhicl4::exception, collision);
    check_original();
  }
  SECTION("value range")
  {
    std::array const values{equal, different};
    CHECK_NOTHROW(
      ParameterSetRegistry::put(values.begin(), values.begin() + 1));
    CHECK_THROWS_MATCHES(
      ParameterSetRegistry::put(values.begin(), values.end()),
      fhicl4::exception,
      collision);
    check_original();
  }
  SECTION("keyed range")
  {
    // Derive each key from its own value, including the colliding value.
    std::array<ParameterSetRegistry::value_type, 2> const pairs{
      {{equal.id(), equal}, {different.id(), different}}};
    CHECK_NOTHROW(ParameterSetRegistry::put(pairs.begin(), pairs.begin() + 1));
    CHECK_THROWS_MATCHES(ParameterSetRegistry::put(pairs.begin(), pairs.end()),
                         fhicl4::exception,
                         collision);
    CHECK_NOTHROW(ParameterSetRegistry::put(KeyedIterator{pairs.begin()},
                                            KeyedIterator{pairs.begin() + 1}));
    CHECK_THROWS_MATCHES(ParameterSetRegistry::put(KeyedIterator{pairs.begin()},
                                                   KeyedIterator{pairs.end()}),
                         fhicl4::exception,
                         collision);
    check_original();
  }
  SECTION("collection")
  {
    ParameterSetRegistry::collection_type const repeat{{equal.id(), equal}};
    ParameterSetRegistry::collection_type const conflict{
      {different.id(), different}};
    CHECK_NOTHROW(ParameterSetRegistry::put(repeat));
    CHECK_THROWS_MATCHES(
      ParameterSetRegistry::put(conflict), fhicl4::exception, collision);
    check_original();
  }
  SECTION("nested value and compact round trip")
  {
    ParameterSet parent;
    REQUIRE_NOTHROW(parent.put("child", equal));
    CHECK_THROWS_MATCHES(
      parent.put_or_replace("child", different), fhicl4::exception, collision);
    CHECK_THROWS_MATCHES(
      ParameterSet::make("child: {" + std::string{different_bytes} + '}'),
      fhicl4::exception,
      collision);
    auto const compact = parent.to_compact_string();
    REQUIRE(compact == "child:@id::" + id.to_string());
    auto const reparsed = ParameterSet::make(compact);
    CHECK(reparsed.to_string() ==
          "child:{" + std::string{original_bytes} + '}');
    CHECK(reparsed.get<ParameterSet>("child").to_string() == original_bytes);
    check_original();
  }
}

TEST_CASE("oneTBB tasks reject collisions while repeating and reading an ID")
{
  auto const original = ParameterSet::make(std::string{original_bytes});
  auto const different = ParameterSet::make(std::string{different_bytes});
  auto const id = ParameterSetRegistry::put(original);
  REQUIRE(different.id() == id);
  auto const size = ParameterSetRegistry::size();
  struct Result {
    bool repeat_matched;
    bool rejected;
    std::string content;
  };
  std::vector<Result> results(64);
  std::atomic<unsigned> active{0};
  std::atomic<bool> observed_overlap{false};
  oneapi::tbb::task_group tasks;
  for (std::size_t i = 0; i != results.size(); ++i) {
    tasks.run([&, i] {
      if (active.fetch_add(1, std::memory_order_relaxed) != 0) {
        observed_overlap.store(true, std::memory_order_relaxed);
      }
      bool rejected = false;
      try {
        ParameterSetRegistry::put(different);
      }
      catch (fhicl4::exception const& e) {
        rejected = e.categoryCode() == cant_insert;
      }
      results[i] = {ParameterSetRegistry::put(original) == id,
                    rejected,
                    ParameterSetRegistry::get(id).to_string()};
      active.fetch_sub(1, std::memory_order_relaxed);
    });
  }
  tasks.wait();
  CAPTURE(observed_overlap.load(std::memory_order_relaxed));
  for (auto const& result : results) {
    CHECK(result.repeat_matched);
    CHECK(result.rejected);
    CHECK(result.content == original_bytes);
  }
  CHECK(ParameterSetRegistry::size() == size);
  CHECK(ParameterSetRegistry::get(id).to_string() == original_bytes);
}
