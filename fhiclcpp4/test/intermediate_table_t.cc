#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/parse.h"

#include <cstddef>
#include <iterator>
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

TEST_CASE("Intermediate table iterates in key order across prolog and body")
{
  auto table = parse_document(R"(BEGIN_PROLOG
z: 1
b: @nil
END_PROLOG
y: @nil
a: body)");

  std::vector<std::string> keys;
  for (auto const& [key, value] : table) {
    keys.push_back(key);
  }
  CHECK(keys == std::vector<std::string>{"a", "b", "y", "z"});
  CHECK(table.find("z").in_prolog);
  CHECK(table.get<int>("z") == 1);
  CHECK(table.find("b").in_prolog);
  CHECK(table.find("b").is_a(NIL));
  CHECK_FALSE(table.find("y").in_prolog);
  CHECK(table.find("y").is_a(NIL));
  CHECK_FALSE(table.find("a").in_prolog);
  CHECK(table.get<std::string>("a") == "body");
}

TEST_CASE("Intermediate table resolves references and splices in normal mode")
{
  auto table = parse_document(R"(BEGIN_PROLOG
source: { value: 7 }
numbers: [1, 2]
prolog_table: { @table::source }
prolog_sequence: [@sequence::numbers, 3]
END_PROLOG
copy: @local::source
@table::prolog_table
body_sequence: [@sequence::prolog_sequence, 4])");

  CHECK(table.find("prolog_table.value").in_prolog);
  CHECK(table.get<int>("prolog_table.value") == 7);
  CHECK(table.find("prolog_sequence").in_prolog);
  CHECK_FALSE(table.find("copy.value").in_prolog);
  CHECK(table.get<int>("copy.value") == 7);
  CHECK_FALSE(table.find("value").in_prolog);
  CHECK(table.get<int>("value") == 7);
  CHECK_FALSE(table.find("body_sequence").in_prolog);
  using sequence_t = intermediate_table::sequence_t;
  REQUIRE(table.get<sequence_t const&>("prolog_sequence").size() == 3u);
  REQUIRE(table.get<sequence_t const&>("body_sequence").size() == 4u);
  for (int i = 0; i < 3; ++i) {
    auto const index = "[" + std::to_string(i) + "]";
    CHECK(table.get<int>("prolog_sequence" + index) == i + 1);
    CHECK(table.get<int>("body_sequence" + index) == i + 1);
  }
  CHECK(table.get<int>("body_sequence[3]") == 4);
}

TEST_CASE("Intermediate table replaces repeated bindings")
{
  auto table = parse_document(R"(BEGIN_PROLOG
source: { value: 7 }
END_PROLOG
plain: 1
nested.child: 1
plain: 2
nested.child: 2
nested.child: @local::source.value
removed: @local::source
removed: @erase)");

  CHECK(std::distance(table.begin(), table.end()) == 3);
  CHECK(table.get<int>("plain") == 2);
  REQUIRE(table.find("nested").is_a(TABLE));
  CHECK(table.get<intermediate_table::table_t const&>("nested").size() == 1u);
  CHECK(table.get<int>("nested.child") == 7);
  CHECK_FALSE(table.exists("removed"));
}

namespace {
  auto const is_type_mismatch =
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& error) {
      return error.categoryCode() == fhicl4::error::type_mismatch;
    });
}

TEST_CASE("Sequence extension via intermediate_table::put fills gaps with @nil")
{
  intermediate_table table;
  table.put("sequence", std::vector<int>{5, 10, 15, 20, 25});
  table.put("sequence[6]", 35);

  CHECK(table.get<std::nullptr_t>("sequence[5]") == nullptr);
  CHECK_THROWS_MATCHES(
    table.get<std::string>("sequence[5]"), fhicl4::exception, is_type_mismatch);

  auto const pset = ParameterSet::make(table);
  CHECK(pset.get<int>("sequence[6]") == 35);
  CHECK(pset.get<std::nullptr_t>("sequence[5]") == nullptr);
  CHECK_THROWS_MATCHES(
    pset.get<std::string>("sequence[5]"), fhicl4::exception, is_type_mismatch);
}

TEST_CASE("Placeholder table entries from locate and update hold @nil")
{
  intermediate_table table;
  auto* top = table.locate("placeholder");
  REQUIRE(top != nullptr);
  auto& nested = table.update("nested.placeholder");

  CHECK(top->is_a(NIL));
  CHECK(nested.is_a(NIL));
  CHECK(table.get<std::nullptr_t>("placeholder") == nullptr);
  CHECK(table.get<std::nullptr_t>("nested.placeholder") == nullptr);
  CHECK_THROWS_MATCHES(
    table.get<std::string>("placeholder"), fhicl4::exception, is_type_mismatch);
  CHECK_THROWS_MATCHES(table.get<std::string>("nested.placeholder"),
                       fhicl4::exception,
                       is_type_mismatch);

  auto pset = ParameterSet::make(table);
  CHECK(pset.get<std::nullptr_t>("placeholder") == nullptr);
  CHECK(pset.get<std::nullptr_t>("nested.placeholder") == nullptr);
  CHECK_THROWS_MATCHES(
    pset.get<std::string>("placeholder"), fhicl4::exception, is_type_mismatch);
  CHECK_THROWS_MATCHES(pset.get<std::string>("nested.placeholder"),
                       fhicl4::exception,
                       is_type_mismatch);
  CHECK_NOTHROW(pset.put_or_replace_compatible("placeholder", ParameterSet{}));
}

TEST_CASE(
  "intermediate_table::putNil stores @nil across table and ParameterSet")
{
  intermediate_table table;
  REQUIRE(table.putNil("explicit_nil"));

  CHECK(table.find("explicit_nil").is_a(NIL));
  CHECK(table.find("explicit_nil").to_string() == "@nil");
  CHECK(table.get<std::nullptr_t>("explicit_nil") == nullptr);
  CHECK_THROWS_MATCHES(table.get<std::string>("explicit_nil"),
                       fhicl4::exception,
                       is_type_mismatch);

  auto const pset = ParameterSet::make(table);
  CHECK(pset.to_string() == "explicit_nil:@nil");
  CHECK(pset.get<std::nullptr_t>("explicit_nil") == nullptr);
  CHECK_THROWS_MATCHES(
    pset.get<std::string>("explicit_nil"), fhicl4::exception, is_type_mismatch);
}
