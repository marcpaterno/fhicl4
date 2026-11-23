// vim: set sw=2 expandtab :
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/ParameterSetRegistry.h"

#include "sqlite3.h"
#include <oneapi/tbb/task_group.h>

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace fhicl4;
using namespace std;
using namespace string_literals;

using fhicl4::detail::throwOnSQLiteFailure;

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
  auto expected_size = ParameterSetRegistry::size();
  sqlite3* db = nullptr;
  // The tasks share this connection, including on multi-thread SQLite builds.
  REQUIRE(!sqlite3_open_v2(":memory:",
                           &db,
                           SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE |
                             SQLITE_OPEN_FULLMUTEX,
                           nullptr));
  REQUIRE(sqlite3_db_mutex(db) != nullptr);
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
    oneapi::tbb::task_group tasks;
    for (size_t i = 0; i < testData.size(); ++i) {
      tasks.run([&, i] {
        auto const& [text, in_registry] = testData[i];
        v1[i] = {ParameterSet::make(text), in_registry};
      });
    }
    tasks.wait();
  }
  struct InsertResult {
    int step_status;
    bool was_present;
  };
  vector<InsertResult> insert_results(v1.size());
  // Insert ParameterSets into db in parallel
  {
    auto insert_into_db = [&db](auto const& pr) {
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
      auto const prepare_status = sqlite3_prepare_v2(
        db,
        "INSERT INTO ParameterSets(ID, PSetBlob) VALUES(?, ?);",
        -1,
        &oStmt,
        nullptr);
      throwOnSQLiteFailure(prepare_status);
      auto const& pset = pr.first;
      string const id{pset.id().to_string()};
      auto const rc1 =
        sqlite3_bind_text(oStmt, 1, id.c_str(), id.size() + 1, SQLITE_STATIC);
      throwOnSQLiteFailure(rc1);

      string const psBlob{pset.to_compact_string()};
      auto const rc2 = sqlite3_bind_text(
        oStmt, 2, psBlob.c_str(), psBlob.size() + 1, SQLITE_STATIC);
      throwOnSQLiteFailure(rc2);
      auto const step_status = sqlite3_step(oStmt);
      auto const rc3 = sqlite3_finalize(oStmt);
      throwOnSQLiteFailure(rc3);

      return InsertResult{step_status, ParameterSetRegistry::has(pset.id())};
    };
    oneapi::tbb::task_group tasks;
    for (size_t i = 0; i < v1.size(); ++i) {
      tasks.run([&, i] { insert_results[i] = insert_into_db(v1[i]); });
    }
    tasks.wait();
  }
  for (size_t i = 0; i < v1.size(); ++i) {
    REQUIRE(insert_results[i].step_status == SQLITE_DONE);
    REQUIRE(insert_results[i].was_present == v1[i].second);
  }
  REQUIRE(ParameterSetRegistry::size() == expected_size);
  ParameterSetRegistry::importFrom(db);
  // Make sure the registry didn't expand as a result of the insert.
  REQUIRE(ParameterSetRegistry::size() == expected_size);
  REQUIRE(sqlite3_close(db) == SQLITE_OK);
  // Read from registry in parallel
  {
    struct ReadResult {
      bool was_present;
      ParameterSet const* retrieved;
    };
    vector<ReadResult> read_results(v1.size());
    oneapi::tbb::task_group tasks;
    for (size_t i = 0; i < v1.size(); ++i) {
      tasks.run([&, i] {
        auto const& id = v1[i].first.id();
        auto const was_present = ParameterSetRegistry::has(id);
        read_results[i] = {was_present, &ParameterSetRegistry::get(id)};
      });
    }
    tasks.wait();
    // Catch2 assertions run on the test thread. The import leaves new
    // entries in the backing DB until the concurrent get() calls load them.
    for (size_t i = 0; i < v1.size(); ++i) {
      REQUIRE(read_results[i].was_present == v1[i].second);
      REQUIRE(*read_results[i].retrieved == v1[i].first);
      if (!v1[i].second) {
        ++expected_size;
      }
    }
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
