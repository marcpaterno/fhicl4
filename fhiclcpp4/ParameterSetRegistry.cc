#include "fhiclcpp4/ParameterSetRegistry.h"

#include "fhiclcpp4/ParameterSetID.h"
#include "fhiclcpp4/detail/sqlite_db.h"
#include "fhiclcpp4/exception.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using fhicl4::detail::throwOnSQLiteFailure;

std::recursive_mutex fhicl4::ParameterSetRegistry::mutex_{};

namespace {
  void
  check(sqlite3* db, int rc, int expected = SQLITE_OK)
  {
    if (rc != expected) {
      throw fhicl4::exception{fhicl4::error::sql_error, "SQLite error:"}
        << sqlite3_errmsg(db) << " (" << rc << ')';
    }
  }

  void
  createSchema(sqlite3* db, char const* ddl)
  {
    auto const exec = [db](char const* sql) {
      check(db, sqlite3_exec(db, sql, nullptr, nullptr, nullptr));
    };
    exec("BEGIN;");
    try {
      exec(ddl);
    }
    catch (...) {
      sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
      throw;
    }
    // As before, leave a failed commit for the connection's caller to handle.
    exec("COMMIT;");
  }

  sqlite3*
  openPrimaryDB()
  {
    sqlite3* result = nullptr;
    auto const rc = sqlite3_open(":memory:", &result);
    fhicl4::detail::sqlite_db db{result};
    if (!db) {
      throwOnSQLiteFailure(result);
    }
    check(result, rc);
    createSchema(
      result,
      "CREATE TABLE ParameterSets(ID TEXT PRIMARY KEY, PSetBlob TEXT);");
    return db.release();
  }

  using statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

  struct reset_statement {
    sqlite3_stmt* stmt;
    ~reset_statement() { sqlite3_reset(stmt); }
  };

  statement
  prepare(sqlite3* db, char const* sql)
  {
    sqlite3_stmt* raw = nullptr;
    auto const rc = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
    statement stmt{raw, sqlite3_finalize};
    check(db, rc);
    return stmt;
  }

  void
  bindText(sqlite3_stmt* stmt, int column, std::string const& text)
  {
    // Existing databases store the terminating NUL as part of the SQL TEXT.
    check(sqlite3_db_handle(stmt),
          sqlite3_bind_text64(stmt,
                              column,
                              text.c_str(),
                              text.size() + 1,
                              SQLITE_TRANSIENT,
                              SQLITE_UTF8));
  }

  std::string
  readText(sqlite3_stmt* stmt, int column)
  {
    // Legacy readers treated these values as C strings.
    auto const* text = sqlite3_column_text(stmt, column);
    if (!text) {
      throw fhicl4::exception{fhicl4::error::sql_error, "SQLite error:"}
        << "Unable to read ParameterSets text column " << column << '.';
    }
    return reinterpret_cast<char const*>(text);
  }

  std::vector<std::pair<std::string, std::string>>
  readRows(sqlite3* db)
  {
    // Read the two legacy columns by position, as the old importer did.
    auto const stmt = prepare(db, "SELECT * FROM ParameterSets;");
    std::vector<std::pair<std::string, std::string>> rows;
    int rc;
    while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
      if (sqlite3_column_count(stmt.get()) != 2) {
        throw fhicl4::exception{fhicl4::error::sql_error, "SQLite error:"}
          << "Expected two columns in ParameterSets.";
      }
      rows.emplace_back(readText(stmt.get(), 0), readText(stmt.get(), 1));
    }
    check(db, rc, SQLITE_DONE);
    return rows;
  }

  statement
  prepareInsert(sqlite3* db)
  {
    // The index constraint on ID prevents duplicates.
    return prepare(
      db, "INSERT OR IGNORE INTO ParameterSets(ID, PSetBlob) VALUES(?, ?);");
  }

  void
  insertRow(sqlite3_stmt* stmt, std::string const& id, std::string const& blob)
  {
    bindText(stmt, 1, id);
    bindText(stmt, 2, blob);
    auto* db = sqlite3_db_handle(stmt);
    check(db, sqlite3_step(stmt), SQLITE_DONE);
    check(db, sqlite3_reset(stmt));
  }
}

void
fhicl4::detail::throwOnSQLiteFailure(int const errcode, char* msg)
{
  std::string const msgString{msg ? msg : ""};
  sqlite3_free(msg);
  if (errcode != SQLITE_OK) {
    // Caller's responsibility to make sure this really is an error
    // and not (say) SQLITE_ROW or SQLITE_DONE,
    throw exception(error::sql_error, "SQLite error:")
      << sqlite3_errstr(errcode) << " (" << errcode << ')'
      << (msgString.empty() ? "" : (std::string(": ") + msgString));
  }
}

void
fhicl4::detail::throwOnSQLiteFailure(sqlite3* db, char* msg)
{
  if (db == nullptr) {
    sqlite3_free(msg);
    throw fhicl4::exception(fhicl4::error::cant_open_db) << "Can't open DB.";
  }
  auto const errcode = sqlite3_errcode(db);
  throwOnSQLiteFailure(errcode, msg);
}

fhicl4::ParameterSetRegistry::~ParameterSetRegistry()
{
  sqlite3_finalize(stmt_);
  sqlite3_close_v2(primaryDB_);
}

void
fhicl4::ParameterSetRegistry::importFrom(sqlite3* db)
{
  assert(db);
  std::lock_guard sentry{mutex_};

  // This does *not* cause anything new to be imported into the
  // registry itself, just its backing DB.
  auto const stmt = prepareInsert(instance_().primaryDB_);
  for (auto const& [id, blob] : readRows(db)) {
    insertRow(stmt.get(), id, blob);
  }
}

void
fhicl4::ParameterSetRegistry::exportTo(sqlite3* db)
{
  assert(db);
  std::lock_guard sentry{mutex_};

  createSchema(db,
               "DROP TABLE IF EXISTS ParameterSets;"
               "CREATE TABLE ParameterSets(ID PRIMARY KEY, PSetBlob);");
  auto const stmt = prepareInsert(db);

  // Calling to_compact_string() can insert entries into the registry
  // container.  If that insertion causes a rehash, the iterators are
  // invalidated.  We therefore need to start over in that case and
  // make sure we can get through the entire list without causing a
  // rehash.
  while (std::any_of(get().begin(), get().end(), [&stmt](auto const& p) {
    // The rehash threshold is defined by the STL
    //    [container.requirements.unord.req.general]
    auto const current_rehash_threshold =
      get().max_load_factor() * get().bucket_count();
    std::string id(p.first.to_string());
    std::string psBlob(p.second.to_compact_string());
    if (get().size() > current_rehash_threshold) {
      return true;
    }
    insertRow(stmt.get(), id, psBlob);
    return false;
  })) {
  }

  for (auto const& [id, blob] : readRows(instance_().primaryDB_)) {
    insertRow(stmt.get(), id, blob);
  }
}

void
fhicl4::ParameterSetRegistry::stageIn()
{
  std::lock_guard sentry{mutex_};

  auto& self = instance_();
  for (auto const& [id, blob] : readRows(self.primaryDB_)) {
    auto const pset = ParameterSet::make(blob);
    self.registry_.emplace(ParameterSetID{id}, pset);
  }
}

fhicl4::ParameterSetRegistry::ParameterSetRegistry()
  : primaryDB_{openPrimaryDB()}
{}

auto
fhicl4::ParameterSetRegistry::find_(ParameterSetID const& id) -> const_iterator
{
  // No lock here -- it was already acquired by get(...).
  auto it = registry_.find(id);
  if (it == registry_.cend()) {
    // Look in primary DB for this ID and its contained IDs.
    if (stmt_ == nullptr) {
      stmt_ =
        prepare(primaryDB_, "SELECT PSetBlob FROM ParameterSets WHERE ID = ?;")
          .release();
    }
    std::string blob;
    {
      // Reset before parsing, which can recursively look up another ID.
      reset_statement const reset{stmt_};
      bindText(stmt_, 1, id.to_string());
      auto const rc = sqlite3_step(stmt_);
      if (rc == SQLITE_DONE) {
        return it;
      }
      check(primaryDB_, rc, SQLITE_ROW);
      blob = readText(stmt_, 0);
    }
    auto const pset = ParameterSet::make(blob);
    // Put into the registry without triggering ParameterSet::id().
    it = registry_.emplace(id, pset).first;
  }
  return it;
}
