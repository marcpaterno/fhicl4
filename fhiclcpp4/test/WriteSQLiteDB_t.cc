
#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/DatabaseSupport.h"

#include "sqlite3.h"


TEST_CASE("WriteSQLiteDB_t/write_sqlitedb_test/write_sqlite")
{
  // Create an empty sqlite db on the filesystem, with no schema.
  sqlite3* db = nullptr;
  int rc = sqlite3_open_v2(
    "test.db", &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);

  CHECK(rc == SQLITE_OK);
  fhicl4::parse_file_and_fill_db("db_2.fcl", db);
  rc = sqlite3_close(db);
  CHECK(rc == SQLITE_OK);
}
