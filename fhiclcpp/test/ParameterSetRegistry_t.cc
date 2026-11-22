// vim: set sw=2 expandtab :
#include <catch2/catch_test_macros.hpp>

#include "cetlib/container_algorithms.h"
#include "fhiclcpp/ParameterSetRegistry.h"
#include "hep_concurrency/simultaneous_function_spawner.h"

#include "sqlite3.h"

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace fhicl;
using namespace hep::concurrency;
using namespace std;
using namespace string_literals;

using fhicl::detail::throwOnSQLiteFailure;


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
  REQUIRE(ParameterSetRegistry::empty());
  REQUIRE(ParameterSetRegistry::size() == 0ul);
  auto const pset = ParameterSet::make(
    "x: 5 y: { a: \"oops\" b: 9 } z: { c: \"Looooong striiiiiing.\" }");
  REQUIRE(!ParameterSetRegistry::empty());
  REQUIRE(ParameterSetRegistry::size() == 2ul);
  ParameterSetRegistry::put(pset);
  REQUIRE(ParameterSetRegistry::size() == 3ul);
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
  ParameterSetRegistry::get(v2.front().first, pset);
  REQUIRE(pset == v2.front().second);
  auto p2 = ParameterSetRegistry::get(v2.back().first);
  REQUIRE(p2 == v2.back().second);
}

TEST_CASE("ParameterSetRegistry_t/ParameterSetRegistry_t/TestImport")
{
  atomic<size_t> expected_size{ParameterSetRegistry::size()};
  sqlite3* db = nullptr;
  REQUIRE(!sqlite3_open(":memory:", &db));
  throwOnSQLiteFailure(db);
  char* errMsg = nullptr;
  sqlite3_exec(db,
               "BEGIN TRANSACTION; DROP TABLE IF EXISTS ParameterSets;"
               "CREATE TABLE ParameterSets(ID PRIMARY KEY, PSetBlob); COMMIT;",
               nullptr,
               nullptr,
               &errMsg);
  throwOnSQLiteFailure(db, errMsg);
  // testData: bool represents whether the top-level set is already
  // expected to be in the registry or not.
  vector<pair<string, bool>> testData{
    {"x: [ 1, 3, 5, 7 ]", false},
    {"a2: [ oh, my, stars ]", true}, // Should match a2, above.
    {"y1: \"Oh, home on the range\" y2: \"Where the deer and the antelope "
     "roam\"",
     false}};
  vector<pair<ParameterSet, bool>> v1(testData.size());
  // Make ParameterSets in parallel
  {
    vector<function<void()>> tasks;
    cet::for_all_with_index(testData,
                            [&v1, &tasks](size_t const i, auto const& p) {
                              auto& entry = v1[i];
                              tasks.push_back([&entry, &p] {
                                auto pset = ParameterSet::make(p.first);
                                entry = make_pair(pset, p.second);
                              });
                            });
    simultaneous_function_spawner sfs{tasks};
  }
  // Insert ParameterSets into db in parallel
  {
    std::recursive_mutex m{};
    auto insert_into_db = [&db, &m](auto const& pr) {
      // Since this lambda is intended to be executed in parallel, one
      // should not specify a BEGIN (IMMEDIATE|EXCLUSIVE) TRANSACTION
      // statement--when executed in parallel, two or more BEGIN
      // statements could be executed in succession, which is an
      // error.  Rather, one should rely on the SQLite's internal
      // locking mechanisms to ensure an appropriate transaction.
      // Note that SQLite implicitly assumes a transaction is in
      // flight until an sqlite3_reset or sqlite3_finalize function
      // call is made, at which point it is committed.
      sqlite3_stmt* oStmt = nullptr;
      sqlite3_prepare_v2(
        db,
        "INSERT INTO ParameterSets(ID, PSetBlob) VALUES(?, ?);",
        -1,
        &oStmt,
        nullptr);
      throwOnSQLiteFailure(db);
      auto const& pset = pr.first;
      bool const inRegistry{pr.second};
      string const id{pset.id().to_string()};
      auto const rc1 =
        sqlite3_bind_text(oStmt, 1, id.c_str(), id.size() + 1, SQLITE_STATIC);
      throwOnSQLiteFailure(rc1);

      string const psBlob{pset.to_compact_string()};
      auto const rc2 = sqlite3_bind_text(
        oStmt, 2, psBlob.c_str(), psBlob.size() + 1, SQLITE_STATIC);
      throwOnSQLiteFailure(rc2);
      {
        // FIXME: sqlite3_step is not thread-safe according to tsan!
        std::lock_guard sentry{m};
        assert(sqlite3_step(oStmt) == SQLITE_DONE);
      }
      auto const rc3 = sqlite3_finalize(oStmt);
      throwOnSQLiteFailure(rc3);

      assert(ParameterSetRegistry::has(pset.id()) == inRegistry);
    };
    vector<function<void()>> tasks;
    cet::transform_all(
      v1, back_inserter(tasks), [insert_into_db](auto const& pr) {
        return [insert_into_db, pr] { insert_into_db(pr); };
      });
    simultaneous_function_spawner sfs{tasks};
  }
  REQUIRE(ParameterSetRegistry::size() == expected_size);
  ParameterSetRegistry::importFrom(db);
  // Make sure the registry didn't expand as a result of the insert.
  REQUIRE(ParameterSetRegistry::size() == expected_size);
  REQUIRE(sqlite3_close(db) == SQLITE_OK);
  // Read from registry in parallel
  {
    std::recursive_mutex m{};
    auto read_from_registry = [&expected_size, &m](auto const& p) {
      auto const& id = p.first.id();
      if (p.second) {
        {
          // FIXME: Not thread-safe according to tsan!
          std::lock_guard sentry{m};
          // Should be in registry already.
          REQUIRE(ParameterSetRegistry::has(id));
        }
      } else {
        {
          // FIXME: Not thread-safe according to tsan!
          std::lock_guard sentry{m};
          // Make sure the import didn't inject them into the registry.
          REQUIRE(!ParameterSetRegistry::has(id));
        }
        // We expect the get() call below to increase the size of the
        // registry by pulling the entry in from the backing DB.
        ++expected_size;
      }
      {
        // FIXME: Not thread-safe according to tsan!
        std::lock_guard sentry{m};
        auto const& p2 = ParameterSetRegistry::get(id);
        REQUIRE(p2 == p.first);
      }
    };
    vector<function<void()>> tasks;
    cet::transform_all(
      v1, back_inserter(tasks), [read_from_registry](auto const& p) {
        return [read_from_registry, p] { read_from_registry(p); };
      });
    simultaneous_function_spawner sfs{tasks};
    REQUIRE(ParameterSetRegistry::size() == expected_size);
  }
}

TEST_CASE("ParameterSetRegistry_t/ParameterSetRegistry_t/TestExport")
{
  sqlite3* db = nullptr;
  REQUIRE(!sqlite3_open(":memory:", &db));
  // Check empty!
  sqlite3_stmt* stmt = nullptr;
  // Make sure we get our own fresh and empty DB.
  sqlite3_prepare_v2(
    db,
    "SELECT 1 from sqlite_master where type='table' and name='ParameterSets';",
    -1,
    &stmt,
    nullptr);
  REQUIRE(sqlite3_step(stmt) == SQLITE_DONE); // No rows.
  sqlite3_reset(stmt);
  ParameterSetRegistry::exportTo(db);
  REQUIRE(sqlite3_step(stmt) == SQLITE_ROW); // Found table.
  sqlite3_finalize(stmt);
  sqlite3_prepare_v2(
    db, "SELECT COUNT(*) from ParameterSets;", -1, &stmt, nullptr);
  REQUIRE(sqlite3_step(stmt) == SQLITE_ROW);
  REQUIRE(sqlite3_column_int64(stmt, 0) == 13l);
  sqlite3_finalize(stmt);
  sqlite3_close(db);
}
