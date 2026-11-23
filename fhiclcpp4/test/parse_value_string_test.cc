// ======================================================================
//
// test parse_value_string()
//
// ======================================================================

#include <catch2/catch_test_macros.hpp>

#include "fhiclcpp4/extended_value.h"
#include "fhiclcpp4/parse.h"

#include <string>
#include <utility>

using fhicl4::extended_value;
using fhicl4::parse_value_string;
using std::pair;
using std::string;

namespace {
  string const nil(9, '\0');
  string const failed(8, '\0');

  std::string
  parse_as(string const& input)
  {
    extended_value result;
    string unparsed;
    return parse_value_string(input, result, unparsed) ? result.to_string() :
                                                         failed;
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
  CHECK(parse_as(" true or false ") == failed);
  CHECK(parse_as(" TRUE or FALSE ") == failed);
  CHECK(parse_as("infinity") == "+infinity");
  CHECK(parse_as(" -infinity") == "-infinity");
  CHECK(parse_as("+ infinity") == failed);
  CHECK(parse_as("nil_") == dquoted("nil_"));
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
  CHECK(parse_as("X...") == failed);
  CHECK(parse_as("3a4B5c") == dquoted("3a4B5c"));
  CHECK(parse_as("0123Aa_") == dquoted("0123Aa_"));
  CHECK(parse_as("9...") == failed);
  CHECK(parse_as("nil") == dquoted("nil"));
  CHECK(parse_as(R"($\d+^)") == failed);

  CHECK(parse_as(" ( 1 , 2.3 ) ") == "(1,2.3)");
  CHECK(parse_as(" ( infinity , -infinity ) ") ==
              "(+infinity,-infinity)");
  CHECK(parse_as(dquoted("Hi, there!")) == dquoted("Hi, there!"));
  CHECK(parse_as(dquoted("\\t\\n")) == dquoted("\\t\\n"));
  CHECK(parse_as(squoted("Hi, there!")) == dquoted("Hi, there!"));
  CHECK(parse_as(squoted("\\t\\n")) == dquoted("\\\\t\\\\n"));
  CHECK(parse_as("infinityx") == dquoted("infinityx"));
  CHECK(parse_as(dquoted("Hi, \\\"Tom\\\"")) ==
              dquoted("Hi, \\\"Tom\\\""));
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
  CHECK(parse_as("{a : 1.2 b: hello}") ==
              "{a:1.2 b:" + dquoted("hello") + "}");
  CHECK(parse_as("{a : 3 b: 7 a: @erase}") == "{b:7}");
}
