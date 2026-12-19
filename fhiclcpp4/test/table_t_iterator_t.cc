#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/extended_value.h"

using namespace fhicl4;
using table_t = fhicl4::extended_value::table_t;

TEST_CASE("table_t_iterator_t/table_t_iterator_t/iterator_comparisons_1")
{
  table_t table;
  table_t const& ctable = table;
  CHECK(table.cbegin() == table.cend());
  CHECK(table.cbegin() == table.end());
  CHECK(table.begin() == table.end());
  CHECK(table.begin() == table.cend());
  CHECK(ctable.begin() == ctable.end());
  CHECK(table.begin() == table.end());
  CHECK(ctable.begin() == table.end());
  CHECK(table.begin() == ctable.end());
  table.emplace("string1", extended_value{false, STRING, "string"});
  CHECK(table.cbegin() != table.cend());
  CHECK(table.cbegin() != table.end());
  CHECK(table.begin() != table.end());
  CHECK(table.begin() != table.cend());
  CHECK(ctable.begin() != ctable.end());
  CHECK(table.begin() != table.end());
  CHECK(ctable.begin() != table.end());
  CHECK(table.begin() != ctable.end());
}

TEST_CASE("Table iterators advance in key order after duplicate insertion")
{
  table_t table;
  table.emplace("z", extended_value{});
  table.emplace("a", extended_value{});
  CHECK_FALSE(table.emplace("a", extended_value{}).second);

  auto it = table.begin();
  REQUIRE(it != table.end());
  CHECK(it->first == "a");
  REQUIRE(++it != table.end());
  CHECK(it->first == "z");
  CHECK(++it == table.cend());
}
