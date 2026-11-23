#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/intermediate_table.h"

#include <string>
#include <vector>

using namespace fhicl4;

TEST_CASE("intermediate_table_t/intermediate_table_t/main")
{
  intermediate_table table;
  using table_t = intermediate_table::table_t;
  using sequence_t = intermediate_table::sequence_t;
  table.put("string1", "string");
  table.put("string2", std::string("string"));
  table.put("complex", std::complex<double>(-3, -0.5));
  table.put("sequence", std::vector<int>{5, 10, 15, 20, 25});
  table.put("double", 28.5);
  table.put("sequence[6]", 35);
  table.put("table.val1", 92);
  table.put("table.t1.val", "oops");
  CHECK_NOTHROW(table.erase("table.t1.waldo"));
  CHECK_NOTHROW(table.erase("table.t1.val"));
  CHECK(!table.exists("table.t1.val"));
  CHECK_THROWS_AS(table.erase("table.val1.valX"), fhicl4::exception);
  CHECK(table.get<std::string>("string1") == "string");
  CHECK(table.get<std::string>("string2") == "string");
  CHECK(table.get<std::complex<double>>("complex") ==
             std::complex<double>(-3, -0.5));
  CHECK(table.get<sequence_t const&>("sequence").size() == 7u);
  CHECK(table.get<int>("sequence[3]") == 20);
  CHECK_THROWS_AS(table.get<int>("sequence[5]"), fhicl4::exception); // Nil
  CHECK(table.get<table_t const&>("table").size() == 2u);
  CHECK(table.get<table_t const&>("table.t1").size() == 0u);
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_erase_nested")
{
  char const* cfg = R"(BEGIN_PROLOG
w: { x: { y: { z: { a: 2 b: 3 } } } }
END_PROLOG
q: { @table::w.x.y })";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("q.z"));
  CHECK(!pset.has_key("w"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_erase_dotted")
{
  char const* cfg = R"(BEGIN_PROLOG
w.x.y: { z: { a: 2 b: 3 } }
END_PROLOG
q: { @table::w.x.y })";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("q.z"));
  CHECK(!pset.has_key("w"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_nested_partial_dup_nested")
{
  char const* cfg = R"(BEGIN_PROLOG
w: { x: { y: 7 } }
END_PROLOG
w: { b: { c: 6 } })";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.b"));
  CHECK(!pset.has_key("w.x"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_nested_partial_dup_dotted")
{
  char const* cfg = R"(BEGIN_PROLOG
w: { x: { y: 7 } }
END_PROLOG
w.b.c: 6)";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.b"));
  CHECK(!pset.has_key("w.x"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_dotted_partial_dup_nested")
{
  char const* cfg = R"(BEGIN_PROLOG
w.x.y: 7
END_PROLOG
w: { b: { c: 6 } })";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.b"));
  CHECK(!pset.has_key("w.x"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_dotted_partial_dup_dotted")
{
  char const* cfg = R"(BEGIN_PROLOG
w.x.y: 7
END_PROLOG
w.b.c: 6)";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.b"));
  CHECK(!pset.has_key("w.x"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_nested_dup_nested")
{
  char const* cfg = R"(BEGIN_PROLOG
w: { x: { y: 7 } }
END_PROLOG
w: { x: { c: 6 } })";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.x.c"));
  CHECK(!pset.has_key("w.x.y"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_nested_dup_dotted")
{
  char const* cfg = R"(BEGIN_PROLOG
w: { x: { y: 7 } }
END_PROLOG
w.x.c: 6)";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.x.c"));
  CHECK(!pset.has_key("w.x.y"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_dotted_dup_nested")
{
  char const* cfg = R"(BEGIN_PROLOG
w.x.y: 7
END_PROLOG
w: { x: { c: 6 } })";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.x.c"));
  CHECK(!pset.has_key("w.x.y"));
}

TEST_CASE("intermediate_table_t/intermediate_table_t/prolog_dotted_dup_dotted")
{
  char const* cfg = R"(BEGIN_PROLOG
w.x.y: 7
END_PROLOG
w.x.c: 6)";
  auto const pset = ParameterSet::make(cfg);
  CHECK(pset.has_key("w.x.c"));
  CHECK(!pset.has_key("w.x.y"));
}
