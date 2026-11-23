#ifndef fhiclcpp4_detail_sqlite_db_h
#define fhiclcpp4_detail_sqlite_db_h

#include "sqlite3.h"

#include <memory>

namespace fhicl4::detail {
  struct close_sqlite_db {
    void
    operator()(sqlite3* db) const noexcept
    {
      sqlite3_close_v2(db);
    }
  };

  using sqlite_db = std::unique_ptr<sqlite3, close_sqlite_db>;
}

#endif
