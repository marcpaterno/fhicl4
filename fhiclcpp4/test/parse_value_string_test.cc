// ======================================================================
//
// test parse_value_string()
//
// ======================================================================

#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/extended_value.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/parse.h"
#include "fhiclcpp4/unit_system.h"

#include <any>
#include <string>
#include <tuple>

using fhicl4::extended_value;
using fhicl4::parse_value_string;
using std::string;

namespace {
  string const nil{"@nil"};

  std::string
  parse_as(string const& input)
  {
    extended_value result;
    string unparsed;
    REQUIRE(parse_value_string(input, result, unparsed));
    auto const end = input.find_last_not_of(" \t\r\n") + 1;
    CHECK(unparsed == input.substr(end));
    return result.to_string();
  }

  string
  dquoted(string s)
  {
    return '"' + s + '"';
  }

  string
  squoted(string s)
  {
    return '\'' + s + '\'';
  }
}

TEST_CASE("parse_value_string_test/document_test/symbols")
{
  CHECK(parse_as("@nil") == nil);
  CHECK(parse_as(" @nil") == nil);
  CHECK(parse_as(" @nil ") == nil);
  CHECK(parse_as("infinity") == "+infinity");
  CHECK(parse_as(" -infinity") == "-infinity");
  CHECK(parse_as("nil_") == dquoted("nil_"));

  extended_value nil_value;
  string unparsed;
  REQUIRE(parse_value_string("@nil", nil_value, unparsed));
  CHECK(unparsed.empty());
  CHECK(nil_value.is_a(fhicl4::NIL));
  CHECK(nil_value.to_string() == nil);
  CHECK_THROWS_AS(extended_value::atom_t(nil_value), std::bad_any_cast);
}

TEST_CASE("parse_value_string_test/document_test/numbers")
{
  CHECK(parse_as("0") == "0");
  CHECK(parse_as("000") == "0");
  CHECK(parse_as("123456") == "123456");
  CHECK(parse_as("1234567") == "1.234567e6");
  CHECK(parse_as("0.0") == "0");
  CHECK(parse_as("0.") == "0");

  CHECK(parse_as("+0") == "0");
  CHECK(parse_as("+000") == "0");
  CHECK(parse_as("+123456") == "123456");
  CHECK(parse_as("+1234567") == "1.234567e6");
  CHECK(parse_as("-0") == "0");
  CHECK(parse_as("-000") == "0");
  CHECK(parse_as("-123456") == "-123456");
  CHECK(parse_as("-1234567") == "-1.234567e6");
  CHECK(parse_as("1.23e-4") == "1.23e-4");

  CHECK(parse_as("+0.0E0") == "0");
  CHECK(parse_as("+00.") == "0");
  CHECK(parse_as("-0e99") == "0");
  CHECK(parse_as("-.00") == "0");
  CHECK(parse_as("+123456e0") == "123456");
  CHECK(parse_as("+1234567e-0") == "1.234567e6");
}

TEST_CASE("parse_value_string_test/document_test/everything_else")
{
  CHECK(parse_as("Hello") == dquoted("Hello"));
  CHECK(parse_as("_123") == dquoted("_123"));
  CHECK(parse_as("_123Aa_") == dquoted("_123Aa_"));
  CHECK(parse_as(dquoted("3a4B5c")) == dquoted("3a4B5c"));
  CHECK(parse_as(dquoted("0123Aa_")) == dquoted("0123Aa_"));
  CHECK(parse_as("nil") == dquoted("nil"));

  CHECK(parse_as(" ( 1 , 2.3 ) ") == "(1,2.3)");
  CHECK(parse_as(" ( infinity , -infinity ) ") == "(+infinity,-infinity)");
  CHECK(parse_as(dquoted("Hi, there!")) == dquoted("Hi, there!"));
  CHECK(parse_as(dquoted("\\t\\n")) == dquoted("\\t\\n"));
  CHECK(parse_as(squoted("Hi, there!")) == dquoted("Hi, there!"));
  CHECK(parse_as(squoted("\\t\\n")) == dquoted("\\\\t\\\\n"));
  CHECK(parse_as("infinityx") == dquoted("infinityx"));
  CHECK(parse_as(dquoted("Hi, \\\"Tom\\\"")) == dquoted("Hi, \\\"Tom\\\""));
  CHECK(parse_as(dquoted("@Nil")) == dquoted("@Nil"));

  CHECK(parse_as(" [1,2.3] ") == "[1,2.3]");
  CHECK(parse_as(" [ 1 , 2.3 ] ") == "[1,2.3]");
  CHECK(parse_as(" [hello,there] ") ==
        "[" + dquoted("hello") + "," + dquoted("there") + "]");
  CHECK(parse_as("[ hello,\nthere\t] ") ==
        "[" + dquoted("hello") + "," + dquoted("there") + "]");
  CHECK(parse_as(" [ ] ") == "[]");

  CHECK(parse_as("{ }") == "{}");
  CHECK(parse_as("{a : 1.2 }") == "{a:1.2}");
  CHECK(parse_as("{a : 1.2 b: hello}") == "{a:1.2 b:" + dquoted("hello") + "}");
  CHECK(parse_as("{a : 3 b: 7 a: @erase}") == "{b:7}");
}

TEST_CASE("Public value parser stops after one value")
{
  for (auto const& [prefix, value, suffix] :
       {std::tuple<char const*, string, char const*>{
          " 42", "42", " \t# note\r\n"},
        {"@nil", nil, "#note"},
        {"1", "1", " // EOF comment"},
        {" true", "true", " or false "},
        {" TRUE", "\"TRUE\"", " or FALSE "},
        {"+ infinity", "+infinity", ", tail"},
        {"X...", "\"X...\"", ""},
        {"9.", "9", ".."},
        {R"($\d)", R"("$\\d")", "+^"},
        {"trueish", "\"trueish\"", ",]"},
        {"a", "\"a\"", ": 8"},
        {"a", "\"a\"", "[0]"},
        {"a", "\"a\"", " . b"},
        {"a.b", "\"a.b\"", ": 8"},
        {"0x2a", "42", "]"},
        {"0b11", "3", ")"},
        {"\r\n\t\"a\\\"b\"", "\"a\\\"b\"", " ':not parsed"},
        {"'a\nb'", "\"a\\nb\"", "\r trailing"},
        {"# start\n [1,\r\n {a: 'b'}]", "[1,{a:\"b\"}]", ", next"}}) {
    CAPTURE(prefix, suffix);
    extended_value result;
    string unparsed{"previous suffix"};
    REQUIRE(parse_value_string(string{prefix} + suffix, result, unparsed));
    CHECK(result.to_string() == value);
    CHECK(unparsed == suffix);
  }
}

TEST_CASE("Public value parser rejects malformed standalone values")
{
  for (string const input : {"",
                             " # comment only",
                             ":1",
                             "+",
                             "3a4B5c",
                             "0123Aa_",
                             "0x10eV",
                             "0b101mm",
                             "2026-12-25",
                             "[1,] tail",
                             "[1,2",
                             "{a: } next: 2",
                             "(1,2,3)",
                             "'unterminated",
                             "\"unterminated",
                             R"("a\/b")",
                             "@id::bad",
                             "@local::missing"}) {
    CAPTURE(input);
    extended_value result;
    string unparsed{"previous suffix"};
    CHECK_FALSE(parse_value_string(input, result, unparsed));
    CHECK(unparsed == input);
  }
}

TEST_CASE("Public value parser recognizes 32-digit table IDs")
{
  for (string const id : {"0123456789abcdefabcdef0123456789",
                          "0123456789ABCDEFABCDEF0123456789",
                          "0123456789abcdefABCDEF0123456789"}) {
    CAPTURE(id);
    string const input = "@id::" + id + " ,next";
    extended_value result;
    string unparsed;
    REQUIRE(parse_value_string(input, result, unparsed));
    CHECK(result.is_a(fhicl4::TABLEID));
    CHECK(result.to_string() == "@id::" + id);
    CHECK(unparsed == " ,next");
  }

  for (string const input : {"@id::0123456789abcdefABCDEF012345678",
                             "@id::0123456789abcdefABCDEF012345678G",
                             "@id::0123456789abcdefABCDEF01234567890",
                             "@id::0123456789abcdefABCDEF0123456789G",
                             "@id::0123456789abcdefABCDEF0123456789_",
                             "@id::0123456789abcdefABCDEF012345678\xc3\xa9",
                             "@id::0123456789abcdefABCDEF0123456789abcdefAB"}) {
    CAPTURE(input);
    extended_value result;
    string unparsed;
    CHECK_FALSE(parse_value_string(input, result, unparsed));
    CHECK(unparsed == input);
  }
}

TEST_CASE("Public value parser preserves every suffix byte")
{
  using namespace std::string_literals;
  string const suffix = "\0\t,\xc3\xa9"s;
  auto const input = "# \xc3\xa9\r\n \"x\"" + suffix;
  extended_value result;
  string unparsed;
  REQUIRE(parse_value_string(input, result, unparsed));
  CHECK(result.to_string() == "\"x\"");
  CHECK(unparsed == suffix);
}

TEST_CASE("Public value parser leaves following document entries in the suffix")
{
  string const suffix = "\n__tmpval__: 2\nnext: [3,4]";
  string const input = "1" + suffix;
  extended_value result;
  string unparsed;
  REQUIRE(parse_value_string(input, result, unparsed));
  CHECK(result.to_string() == "1");
  CHECK(unparsed == suffix);

  auto doc = fhicl4::parse_document("__tmpval__: " + input);
  CHECK(doc.get<int>("__tmpval__") == 2);
  CHECK(doc.find("next").to_string() == "[3,4]");
}

TEST_CASE(
  "Public value parser supports unit_system overloads and suffix tracking")
{
  fhicl4::unit_system units;
  units.register_base_dimension("m", "mm", {1.0, -3});
  units.register_base_dimension("s", "ns", {1.0, -9});
  units.register_preferred_unit(
    "mm", {1.0, -3}, fhicl4::dimension_vec::base("m"));
  units.register_preferred_unit(
    "ns", {1.0, -9}, fhicl4::dimension_vec::base("s"));
  units.register_unit("mm", {1.0, -3}, fhicl4::dimension_vec::base("m"));
  units.register_unit("cm", {1.0, -2}, fhicl4::dimension_vec::base("m"));
  units.register_unit("s", {1.0, 0}, fhicl4::dimension_vec::base("s"));

  extended_value result;
  string unparsed;
  REQUIRE(parse_value_string(" 5.4 mm, next", result, unparsed, units));
  CHECK(result.is_a(fhicl4::QUANTITY));
  CHECK(result.to_string() == "5.4 mm");
  CHECK(unparsed == ", next");

  REQUIRE(parse_value_string("8.12cm\ns: 2", result, unparsed, units));
  CHECK(result.is_a(fhicl4::QUANTITY));
  CHECK(result.to_string() == "81.2 mm");
  CHECK(unparsed == "\ns: 2");

  // Top-level delimiter suffixes (':', '[') must not steal the unit identifier,
  // while inline tables inside a value still recognize comma-free keys.
  REQUIRE(parse_value_string("5.4 mm: 8", result, unparsed, units));
  CHECK(result.is_a(fhicl4::QUANTITY));
  CHECK(result.to_string() == "5.4 mm");
  CHECK(unparsed == ": 8");

  REQUIRE(parse_value_string("5.4 mm[0]", result, unparsed, units));
  CHECK(result.is_a(fhicl4::QUANTITY));
  CHECK(result.to_string() == "5.4 mm");
  CHECK(unparsed == "[0]");

  REQUIRE(parse_value_string("{ a: 5 s: 2 } tail", result, unparsed, units));
  CHECK(result.is_a(fhicl4::TABLE));
  CHECK(result.to_string() == "{a:5 s:2}");
  CHECK(unparsed == " tail");

  // Default unitless overload rejects unit identifiers and restores full input.
  CHECK_FALSE(parse_value_string("5.4 mm", result, unparsed));
  CHECK(unparsed == "5.4 mm");
}
