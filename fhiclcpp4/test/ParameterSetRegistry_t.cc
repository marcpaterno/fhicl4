// vim: set sw=2 expandtab :
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include "fhiclcpp4/ParameterSetRegistry.h"

#include <oneapi/tbb/task_group.h>

#include <atomic>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace fhicl4;
using namespace std;

TEST_CASE("The registry starts empty", "[cold-start]")
{
  CHECK(ParameterSetRegistry::empty());
  CHECK(ParameterSetRegistry::size() == 0);
}

TEST_CASE("ParameterSetRegistry_t/ParameterSetRegistry_t/Typedefs")
{
  using ctype =
    unordered_map<ParameterSetID, ParameterSet, detail::HashParameterSetID>;
  static_assert(is_same_v<ctype, ParameterSetRegistry::collection_type>);
  static_assert(is_same_v<ParameterSetID, ParameterSetRegistry::key_type>);
  static_assert(is_same_v<ParameterSet, ParameterSetRegistry::mapped_type>);
  static_assert(is_same_v<pair<ParameterSetID const, ParameterSet>,
                          ParameterSetRegistry::value_type>);
  static_assert(is_same_v<size_t, ParameterSetRegistry::size_type>);
  static_assert(
    is_same_v<ctype::const_iterator, ParameterSetRegistry::const_iterator>);
}

TEST_CASE("ParameterSetRegistry_t/ParameterSetRegistry_t/MakeAndAdd")
{
  auto const size = ParameterSetRegistry::size();
  REQUIRE(ParameterSetRegistry::empty() == (size == 0));
  auto const pset = ParameterSet::make(
    "x: 5 y: { a: \"oops\" b: 9 } z: { c: \"Looooong striiiiiing.\" }");
  REQUIRE(!ParameterSetRegistry::empty());
  REQUIRE(ParameterSetRegistry::size() == size + 2);
  ParameterSetRegistry::put(pset);
  REQUIRE(ParameterSetRegistry::size() == size + 3);
  auto ps2 = ParameterSetRegistry::get(pset.id());
  REQUIRE(pset.id() == ps2.id());
  REQUIRE(pset == ps2);
}

TEST_CASE("ParameterSetRegistry_t/ParameterSetRegistry_t/AddFromIterAndGet")
{
  vector<ParameterSet> v1;
  auto expected_size = ParameterSetRegistry::size() + 2ul; // a3, x.
  for (auto s :
       {"a1: 4 b1: 7.0 c1: [ 5, 4, 3 ]",
        "a2: [ oh, my, stars ]",
        "a3: { x: { y: [ now, is, the, time, for, all, good, men ] } }"}) {
    v1.push_back(ParameterSet::make(s));
  }
  REQUIRE(ParameterSetRegistry::size() == expected_size);
  vector<ParameterSetRegistry::value_type> v2;
  string const f{"filler"};
  for (auto p : v1) {
    p.put("f", f);
    v2.emplace_back(p.id(), std::move(p));
  }
  expected_size += 3;
  ParameterSetRegistry::put(v1.cbegin(), v1.cend());
  REQUIRE(ParameterSetRegistry::size() == expected_size);
  expected_size += 3;
  ParameterSetRegistry::put(v2.cbegin(), v2.cend());
  REQUIRE(ParameterSetRegistry::size() == expected_size);
  ParameterSet pset;
  REQUIRE(ParameterSetRegistry::get(v2.front().first, pset));
  REQUIRE(pset == v2.front().second);
  CHECK(pset.to_string() == R"(a1:4 b1:7 c1:[5,4,3] f:"filler")");
  auto p2 = ParameterSetRegistry::get(v2.back().first);
  REQUIRE(p2 == v2.back().second);
}

TEST_CASE("Registry lookup and equal insertion preserve canonical content")
{
  auto const original = ParameterSet::make("registry_probe: 12.50");
  auto const id = original.id();
  auto const size = ParameterSetRegistry::size();
  REQUIRE_FALSE(ParameterSetRegistry::has(id));
  auto found = ParameterSet::make("unchanged: true");
  CHECK_FALSE(ParameterSetRegistry::get(id, found));
  CHECK(found.to_string() == "unchanged:true");
  CHECK_THROWS_MATCHES(
    ParameterSetRegistry::get(id),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == cant_find; }));
  CHECK(ParameterSetRegistry::size() == size);

  CHECK(ParameterSetRegistry::put(original) == id);
  auto const equal = ParameterSet::make("registry_probe: 1.25e1");
  CHECK(ParameterSetRegistry::put(equal) == id);
  CHECK(ParameterSetRegistry::size() == size + 1);
  CHECK(ParameterSetRegistry::has(id));
  REQUIRE(ParameterSetRegistry::get(id, found));
  CHECK(found.to_string() == "registry_probe:1.25e1");
  CHECK(ParameterSetRegistry::get(id).to_string() == "registry_probe:1.25e1");
}

TEST_CASE("Compact serialization reparses through registered nested references")
{
  auto const leaf = ParameterSet::make(
    R"(label: "This value is long enough to require a compact reference")");
  auto const leaf_id = ParameterSetRegistry::put(leaf).to_string();
  REQUIRE(leaf_id.size() == 32);
  for (auto const c : leaf_id) {
    CHECK(((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')));
  }
  auto mixed_case_leaf_id = leaf_id;
  for (auto& c : mixed_case_leaf_id) {
    if (c >= 'a' && c <= 'f') {
      c = static_cast<char>(c - 'a' + 'A');
      break;
    }
  }
  REQUIRE(mixed_case_leaf_id != leaf_id);
  auto const branch = ParameterSet::make("leaf: @id::" + mixed_case_leaf_id);
  CHECK(branch.get<ParameterSet>("leaf").to_string() == leaf.to_string());
  CHECK(branch.to_compact_string() == "leaf:@id::" + leaf_id);
  auto const branch_id = ParameterSetRegistry::put(branch).to_string();
  REQUIRE(branch_id.size() == 32);
  auto const top = ParameterSet::make("nodes: [@id::" + branch_id + "]");
  auto const compact = top.to_compact_string();
  REQUIRE(compact == "nodes:[@id::" + branch_id + "]");

  auto const reparsed = ParameterSet::make(compact);
  CHECK(reparsed.id() == top.id());
  CHECK(
    reparsed.to_string() ==
    R"(nodes:[{leaf:{label:"This value is long enough to require a compact reference"}}])");
  auto const nodes = reparsed.get<vector<ParameterSet>>("nodes");
  REQUIRE(nodes.size() == 1);
  CHECK(nodes.front().get<ParameterSet>("leaf").get<string>("label") ==
        "This value is long enough to require a compact reference");
}

TEST_CASE("oneTBB tasks insert and read the in-memory registry")
{
  auto const shared = ParameterSet::make("parallel_shared: 10");
  auto const shared_id = ParameterSetRegistry::put(shared);
  auto const size = ParameterSetRegistry::size();

  struct Result {
    bool distinct_present_before_insert;
    bool shared_present;
    bool duplicate_matched;
    bool inserted_present;
    string shared_content;
    string inserted_content;
  };
  vector<Result> results(32);
  atomic<unsigned> active_tasks{0};
  atomic<bool> observed_overlap{false};
  oneapi::tbb::task_group tasks;
  for (size_t i = 0; i < results.size(); ++i) {
    tasks.run([&, i] {
      auto const distinct =
        ParameterSet::make("parallel_distinct: " + to_string(i));
      if (active_tasks.fetch_add(1, memory_order_relaxed) != 0) {
        observed_overlap.store(true, memory_order_relaxed);
      }
      auto const was_present = ParameterSetRegistry::has(distinct.id());
      auto const shared_present = ParameterSetRegistry::has(shared_id);
      auto const shared_content =
        ParameterSetRegistry::get(shared_id).to_string();
      auto const duplicate_matched =
        ParameterSetRegistry::put(shared) == shared_id;
      auto const id = ParameterSetRegistry::put(distinct);
      results[i] = {was_present,
                    shared_present,
                    duplicate_matched,
                    ParameterSetRegistry::has(id),
                    shared_content,
                    ParameterSetRegistry::get(id).to_string()};
      active_tasks.fetch_sub(1, memory_order_relaxed);
    });
  }
  tasks.wait();
  // Record overlap without making correctness depend on available workers.
  CAPTURE(observed_overlap.load(memory_order_relaxed));

  CHECK(ParameterSetRegistry::size() == size + results.size());
  for (size_t i = 0; i < results.size(); ++i) {
    CAPTURE(i);
    auto const& result = results[i];
    CHECK_FALSE(result.distinct_present_before_insert);
    CHECK(result.shared_present);
    CHECK(result.duplicate_matched);
    CHECK(result.inserted_present);
    CHECK(result.shared_content == "parallel_shared:10");
    CHECK(result.inserted_content == "parallel_distinct:" + to_string(i));
  }
}
