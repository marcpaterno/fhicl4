// ======================================================================
//
// Characterize ParameterSet key queries (presence, shape, typed lookup)
// on constructed data and on equivalent parsed documents.
//
// Tests only: records the observable outcome of each query and asserts
// it. No traversal or error normalization is changed here.
//
// ======================================================================

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/parse.h"
#include "fhiclcpp4/parse_bison.h"
#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <optional>
#include <string>
#include <vector>

using namespace fhicl4;
using namespace std;

namespace {

  // Outcome of one query, normalized for comparison.
  //   "true" / "false"           - boolean result
  //   "value:<n>"                - typed value present
  //   "absent"                   - optional empty
  //   "throw:<error category>"   - fhicl4::exception with that category
  string
  outcome_of(function<string()> const& query)
  {
    try {
      return query();
    }
    catch (fhicl4::exception const& e) {
      return "throw:" + std::to_string(static_cast<int>(e.categoryCode()));
    }
  }

  string
  bool_text(bool b)
  {
    return b ? "true" : "false";
  }

  string
  int_text(std::optional<int> const& v)
  {
    return v ? "value:" + std::to_string(*v) : "absent";
  }

  // Category codes, spelled out so failures are readable.
  string
  cant_find_code()
  {
    return "throw:" + std::to_string(static_cast<int>(error::cant_find));
  }
  string
  type_mismatch_code()
  {
    return "throw:" + std::to_string(static_cast<int>(error::type_mismatch));
  }

  // The three queries from the ticket matrix, evaluated for one key.
  struct query_row {
    string key;
    string has_key;
    string is_key_to_atom;
    string get_if_present_int;
  };

  query_row
  run_queries(ParameterSet const& p, string const& key)
  {
    return {key,
            outcome_of([&] { return bool_text(p.has_key(key)); }),
            outcome_of([&] { return bool_text(p.is_key_to_atom(key)); }),
            outcome_of([&] { return int_text(p.get_if_present<int>(key)); })};
  }

  // Source shapes under test: constructed through public mutation, and the
  // equivalent document parsed by each parser.
  ParameterSet
  constructed()
  {
    ParameterSet inner;
    inner.put("js", std::vector<int>{3, 2, 67});
    ParameterSet result;
    result.put("p", inner);
    return result;
  }

  ParameterSet
  parsed_qi()
  {
    return ParameterSet::make(
      fhicl4::parse_document(std::string{"p: { js: [3, 2, 67] }"}));
  }

  ParameterSet
  parsed_bison()
  {
    return ParameterSet::make(
      fhicl4::bison::parse_document(std::string{"p: { js: [3, 2, 67] }"}));
  }

  void
  check_row(query_row const& actual, query_row const& expected)
  {
    INFO("key: " << actual.key);
    CHECK(actual.has_key == expected.has_key);
    CHECK(actual.is_key_to_atom == expected.is_key_to_atom);
    CHECK(actual.get_if_present_int == expected.get_if_present_int);
  }

  // Ticket matrix: same expectations for every source shape.
  void
  check_matrix(ParameterSet const& p)
  {
    check_row(run_queries(p, "p.js[2]"),
              {"p.js[2]", "true", "true", "value:67"});
    check_row(run_queries(p, "p.js[3]"),
              {"p.js[3]", "false", cant_find_code(), type_mismatch_code()});
    check_row(run_queries(p, "p.missing"),
              {"p.missing", "false", cant_find_code(), "absent"});
  }

  // Extra shapes requested by the ticket: each recorded and asserted here.
  void
  check_extras(ParameterSet const& p)
  {
    // Missing intermediate name: presence is false, shape throws cant_find.
    check_row(run_queries(p, "p.nope.x"),
              {"p.nope.x", "false", cant_find_code(), "absent"});
    // Multiple indices: a sequence of sequences.
    check_row(run_queries(p, "m[1][0]"),
              {"m[1][0]", "true", "true", "value:3"});
    check_row(run_queries(p, "m[2][0]"),
              {"m[2][0]", "false", cant_find_code(), type_mismatch_code()});
    // Failed conversion on a present key: string atom read as int.
    CHECK(outcome_of([&] { return int_text(p.get_if_present<int>("s")); }) ==
          type_mismatch_code());
    // Observed, not a failure: an integer atom read as string converts.
    CHECK(p.get_if_present<std::string>("p.js[0]") ==
          std::optional<std::string>{"3"});
  }

  ParameterSet
  with_extras_constructed()
  {
    ParameterSet result = constructed();
    result.put("m", std::vector<std::vector<int>>{{1, 2}, {3, 4}});
    result.put("s", std::string{"hello"});
    return result;
  }

  ParameterSet
  with_extras_parsed(bool bison)
  {
    std::string const doc =
      "p: { js: [3, 2, 67] }\nm: [[1, 2], [3, 4]]\ns: \"hello\"";
    return ParameterSet::make(bison ? fhicl4::bison::parse_document(doc) :
                                      fhicl4::parse_document(doc));
  }
}

TEST_CASE("ParameterSet key queries: constructed and parsed matrix")
{
  SECTION("constructed through public mutation")
  {
    check_matrix(constructed());
  }
  SECTION("parsed by the Qi parser")
  {
    check_matrix(parsed_qi());
  }
  SECTION("parsed by the Flex/Bison parser")
  {
    check_matrix(parsed_bison());
  }
}

TEST_CASE("ParameterSet key queries: table in a sequence")
{
  // Records the actual outcome for a table element addressed by index.
  auto const doc = std::string{"t: [ { a: 1 } ]"};
  for (auto const& p :
       {ParameterSet::make(fhicl4::parse_document(doc)),
        ParameterSet::make(fhicl4::bison::parse_document(doc))}) {
    INFO("parsed document: " << p.to_compact_string());
    CHECK(p.has_key("t[0]"));
    CHECK(p.is_key_to_table("t[0]"));
    CHECK(p.has_key("t[0].a"));
    CHECK(p.get_if_present<int>("t[0].a") == std::optional<int>{1});
    CHECK(p.is_key_to_atom("t[0].a"));
  }
}

TEST_CASE("ParameterSet key queries: multiple indices and extras")
{
  SECTION("constructed")
  {
    check_extras(with_extras_constructed());
  }
  SECTION("parsed by the Qi parser")
  {
    check_extras(with_extras_parsed(false));
  }
  SECTION("parsed by the Flex/Bison parser")
  {
    check_extras(with_extras_parsed(true));
  }
}
