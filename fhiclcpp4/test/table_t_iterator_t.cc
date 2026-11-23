#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/extended_value.h"

using namespace fhicl4;
using table_t = fhicl4::extended_value::table_t;

TEST_CASE("table_t_iterator_t/table_t_iterator_t/iterator_comparisons_1")
{
  CHECK(::shims::isSnippetMode(SNIPPET_MODE) == SNIPPET_MODE);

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
