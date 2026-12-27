// ======================================================================
//
// test ParameterSet values
//
// ======================================================================

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/intermediate_table.h"
#include "fhiclcpp4/parse.h"
#include "fhiclcpp4/unit_system.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <limits>
#include <ostream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <string_view>
#include <vector>

namespace fhicl4 {
  std::ostream&
  boost_test_print_type(std::ostream& os, Protection const protection)
  {
    return os << to_string(protection);
  }
}

using namespace fhicl4;
using namespace std;

TEST_CASE("parse_document_test/document_test/empty_document")
{
  std::string document;
  auto const tbl = fhicl4::parse_document(document);
  auto const pset = ParameterSet::make(tbl);
  CHECK(pset.is_empty());
}

TEST_CASE("parse_document_test/document_test/nonempty_document")
{
  std::string document = "a: 1\n"
                         "b: 2\n";
  auto const tbl = fhicl4::parse_document(document);
  auto const pset = ParameterSet::make(tbl);
  CHECK(!pset.is_empty());
  CHECK(pset.get<int>("a") == 1);
  CHECK(pset.get<int>("b") == 2);
  CHECK(pset.get<unsigned>("a") == 1u);
  CHECK(pset.get<unsigned>("b") == 2u);
  CHECK(pset.get<string>("a") == "1");
  CHECK(pset.get<string>("b") == "2");
}

TEST_CASE("parse_document_test/document_test/nested_document")
{
  std::string document = "x.a: 1\n"
                         "x.b: 2\n";
  auto const tbl = fhicl4::parse_document(document);
  auto const pset = ParameterSet::make(tbl);
  CHECK(!pset.is_empty());
  REQUIRE_NOTHROW(pset.get<ParameterSet>("x"));
  REQUIRE(!pset.get<ParameterSet>("x").is_empty());
  CHECK(pset.get<int>("x.a") == 1);
  CHECK(pset.get<int>("x.b") == 2);
  CHECK(pset.get<unsigned>("x.a") == 1u);
  CHECK(pset.get<unsigned>("x.b") == 2u);
  CHECK(pset.get<string>("x.a") == "1");
  CHECK(pset.get<string>("x.b") == "2");
}

TEST_CASE("parse_document_test/document_test/badly_nested_document")
{
  std::string document = "{ x.a: 1\n"
                         "  x.b: 2\n"
                         "}\n";
  CHECK_THROWS_AS(fhicl4::parse_document(document), fhicl4::exception);
}

TEST_CASE("parse_document_test/document_test/overridden_prolog_document")
{
  std::string document = "BEGIN_PROLOG\n"
                         "  a: 1\n"
                         "  t: { a: 11\n"
                         "       b: 12\n"
                         "     }\n"
                         "END_PROLOG\n"
                         "a: 2\n"
                         "t.a: @local::t.b\n";
  auto const tbl = fhicl4::parse_document(document);
  auto const pset = ParameterSet::make(tbl);
  CHECK(pset.get<int>("a") == 2);
  REQUIRE_NOTHROW(pset.get<ParameterSet>("t"));
  REQUIRE(!pset.get<ParameterSet>("t").is_empty());
  CHECK(pset.get<int>("t.a") == 12);
  CHECK_THROWS_AS(pset.get<int>("t.b"), fhicl4::exception);
}

TEST_CASE("parse_document_test/document_test/contiguous_prolog")
{
  std::string document = "BEGIN_PROLOG\n"
                         "  a: 1\n"
                         "  t: { a: 11\n"
                         "       b: 12\n"
                         "     }\n"
                         "END_PROLOG\n"
                         "BEGIN_PROLOG\n"
                         "  c: 47\n"
                         "END_PROLOG\n";
  auto const tbl = fhicl4::parse_document(document);
  CHECK(tbl.exists("c"));
}

TEST_CASE("parse_document_test/document_test/noncontiguous_prolog")
{
  std::string document = "BEGIN_PROLOG\n"
                         "  a: 1\n"
                         "  t: { a: 11\n"
                         "       b: 12\n"
                         "     }\n"
                         "END_PROLOG\n"
                         "d: 27\n"
                         "BEGIN_PROLOG\n"
                         "  c: 47\n"
                         "END_PROLOG\n";
  REQUIRE_THROWS_AS(fhicl4::parse_document(document), fhicl4::exception);
}

TEST_CASE("parse_document_test/document_test/overridden_toplevel_document")
{
  std::string document = "a: 1\n"
                         "b: 2\n"
                         "a: 3\n"
                         "c: 4\n"
                         "b: 5\n"
                         "a: 6\n";
  auto const tbl = fhicl4::parse_document(document);
  auto const pset = ParameterSet::make(tbl);
  CHECK(pset.get<int>("a") == 6);
  CHECK(pset.get<int>("b") == 5);
  CHECK(pset.get<int>("c") == 4);
}

TEST_CASE("parse_document_test/document_test/overridden_nested_document")
{
  std::string document = "t: { a: 1\n"
                         "     b: 2\n"
                         "     a: 3\n"
                         "     c: 4\n"
                         "     b: 5\n"
                         "     a: 6\n"
                         "   }\n";
  auto const tbl = fhicl4::parse_document(document);
  auto const pset = ParameterSet::make(tbl);
  CHECK(pset.get<int>("t.a") == 6);
  CHECK(pset.get<int>("t.b") == 5);
  CHECK(pset.get<int>("t.c") == 4);
}

TEST_CASE("parse_document_test/document_test/nil_value")
{
  std::string document = "a: @nil\n"
                         "b: nil\n"
                         "c: \"@nil\"\n"
                         "d: \"nil\"\n"
                         "t: { a: @nil\n"
                         "     b: nil\n"
                         "     c: \"@nil\"\n"
                         "     d: \"nil\"\n"
                         "   }\n";
  auto const tbl = fhicl4::parse_document(document);
  auto const pset = ParameterSet::make(tbl);

  using nil_t = std::nullptr_t;
  CHECK(pset.get<nil_t>("a") == nil_t{});
  CHECK(pset.get<nil_t>("t.a") == nil_t{});
  CHECK_THROWS_AS(pset.get<string>("a"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<double>("a", 14.), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<string>("t.a"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get_if_present<string>("a"), fhicl4::exception);
  CHECK(pset.get<string>("b") == "nil");
  CHECK(pset.get<string>("t.b") == "nil");
  CHECK(pset.get<string>("c") == "@nil");
  CHECK(pset.get<string>("t.c") == "@nil");
  CHECK(pset.get<string>("d") == "nil");
  CHECK(pset.get<string>("t.d") == "nil");
}

TEST_CASE("Sequence extension via parse_document fills gaps with @nil")
{
  // Quick Start Guide sequence-extension example.
  char const* cfg = R"(
fib   : [ @nil, 1, 1, "", 3, 5 ]  # 6 elements; heterogeneous
fib[0]: 0                         # @nil changed to 0
fib[3]: 2                         # now a homogeneous sequence
fib[6]: 8                         # now 7 elements
fib[8]: 21                        # now 9 elements (fib[7] is @nil)
)";
  auto const is_type_mismatch =
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& error) {
      return error.categoryCode() == fhicl4::error::type_mismatch;
    });

  auto table = fhicl4::parse_document(cfg);
  CHECK(table.get<std::nullptr_t>("fib[7]") == nullptr);
  CHECK_THROWS_MATCHES(
    table.get<std::string>("fib[7]"), fhicl4::exception, is_type_mismatch);

  auto const pset = ParameterSet::make(table);
  CHECK(pset.get<int>("fib[0]") == 0);
  CHECK(pset.get<int>("fib[3]") == 2);
  CHECK(pset.get<int>("fib[6]") == 8);
  CHECK(pset.get<int>("fib[8]") == 21);
  CHECK(pset.get<std::nullptr_t>("fib[7]") == nullptr);
  CHECK_THROWS_MATCHES(
    pset.get<std::string>("fib[7]"), fhicl4::exception, is_type_mismatch);
  CHECK_THROWS_MATCHES(pset.get_if_present<std::string>("fib[7]"),
                       fhicl4::exception,
                       is_type_mismatch);
}

TEST_CASE("parse_document_test/document_test/erase_value")
{
  std::string document = "BEGIN_PROLOG\n"
                         "x: 27\n"
                         "z: 43\n"
                         "z: @erase\n"
                         "END_PROLOG\n"
                         "a: 27\n"
                         "b: { x: 7 y: 12 }\n"
                         "c: { x: 7 y: 12 x: @erase }\n"
                         "a: @erase\n"
                         "b.x: @erase\n";
  auto const tbl = fhicl4::parse_document(document);
  CHECK(tbl.exists("x"));
  CHECK(!tbl.exists("z"));
  CHECK(!tbl.exists("a"));
  CHECK(tbl.exists("b"));
  CHECK(!tbl.exists("b.x"));
  CHECK(tbl.exists("b.y"));
  CHECK(tbl.exists("c"));
  CHECK(!tbl.exists("c.x"));
  CHECK(tbl.exists("c.y"));
}

TEST_CASE("parse_document_test/document_test/expand_nested_tables")
{
  std::string document = "BEGIN_PROLOG\n"
                         "A: { B: { x: foo } }\n"
                         "END_PROLOG\n"
                         "modules: {\n"
                         "   A: {\n"
                         "      @table::A\n"
                         "      B:{ @table::A.B x:bar }\n"
                         "   }\n"
                         "}\n";
  auto tbl = fhicl4::parse_document(document);
  CHECK(tbl.get<std::string>("modules.A.B.x") == std::string("bar"));
}

TEST_CASE("parse_document_test/document_test/expand_table")
{
  std::string document = "BEGIN_PROLOG\n"
                         "fred: { bill: twelve charlie: 27 }\n"
                         "y: { @table::fred bill: \"one dozen\" }\n"
                         "END_PROLOG\n"
                         "x: { ethel: 14 bill: 12 @table::fred }\n"
                         "@table::fred\n"
                         "y: @local::y\n";
  auto tbl = fhicl4::parse_document(document);
  CHECK(tbl.exists("x.ethel"));
  CHECK(tbl.exists("x.charlie"));
  CHECK(tbl.exists("bill"));
  CHECK(tbl.exists("charlie"));
  CHECK(tbl.exists("y.bill"));
  CHECK(tbl.exists("y.charlie"));
  CHECK(tbl.get<std::string>("x.bill") == std::string("twelve"));
  CHECK(tbl.get<std::string>("bill") == std::string("twelve"));
  CHECK(tbl.get<std::string>("y.bill") == std::string("one dozen"));
}

TEST_CASE("parse_document_test/document_test/expand_sequence")
{
  std::string document = "BEGIN_PROLOG\n"
                         "fred: [ three, four, five ]\n"
                         "END_PROLOG\n"
                         "bill: [ one, two, @sequence::fred, six ]\n"
                         "charlie: @local::fred\n"
                         "ethel: [ @sequence::fred, six ]\n";
  auto const tbl = fhicl4::parse_document(document);
  CHECK(tbl.exists("fred"));
  CHECK(tbl.exists("bill"));
  CHECK(tbl.exists("charlie"));
  CHECK(tbl.exists("ethel"));

  auto const pset = ParameterSet::make(tbl);

  CHECK(pset.get<std::vector<std::string>>("charlie").size() == 3ul);

  std::vector<std::string> const billref{
    "one", "two", "three", "four", "five", "six"};
  std::vector<std::string> const ethelref{"three", "four", "five", "six"};

  CHECK(pset.get<std::vector<std::string>>("bill") == billref);
  CHECK(pset.get<std::vector<std::string>>("ethel") == ethelref);
}

TEST_CASE("parse_document_test/document_test/string_escaping")
{
  CHECK_THROWS_AS(fhicl4::parse_document(R"(x: "$\d+^")"), fhicl4::exception);
  CHECK_NOTHROW(fhicl4::parse_document(R"(x: "$\\d+^")"));
  CHECK_NOTHROW(fhicl4::parse_document(R"(x: '$\d+^')"));
}

TEST_CASE("Document parsing preserves canonical number spellings")
{
  struct Example {
    char const* input;
    char const* canonical;
  };
  constexpr Example examples[]{{"+000123.4500e-2", "1.2345"},
                               {"-.00025E+1", "-2.5e-3"},
                               {"-0.00e99", "0"},
                               {"123456", "123456"},
                               {"1234567", "1.234567e6"},
                               {"0X00fF", "255"},
                               {"0b001011", "11"}};
  for (auto const& [input, canonical] : examples) {
    CAPTURE(input);
    auto const table = fhicl4::parse_document(std::string{"value: "} + input);
    auto const& value = table.find("value");
    CHECK(value.is_a(NUMBER));
    CHECK(value.to_string() == canonical);
  }
}

TEST_CASE(
  "Document parsing preserves canonical strings and their decoded values")
{
  struct Example {
    char const* input;
    char const* canonical;
    char const* decoded;
  };
  constexpr Example examples[]{
    {"word", R"("word")", "word"},
    {"''", R"("")", ""},
    {R"('a\nb')", R"("a\\nb")", "a\\nb"},
    {R"("a\nb\t\"c\'\\d")", R"("a\nb\t\"c\'\\d")", "a\nb\t\"c'\\d"},
  };
  for (auto const& [input, canonical, decoded] : examples) {
    CAPTURE(input);
    auto const table = fhicl4::parse_document(std::string{"value: "} + input);
    auto const& value = table.find("value");
    CHECK(value.is_a(STRING));
    CHECK(value.to_string() == canonical);
    CHECK(ParameterSet::make(table).get<std::string>("value") == decoded);
  }
  auto const parse_error =
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& error) {
      return error.categoryCode() == fhicl4::parse_error;
    });
  CHECK_THROWS_MATCHES(fhicl4::parse_document(R"(value: "unknown\q")"),
                       fhicl4::exception,
                       parse_error);
  CHECK_THROWS_MATCHES(fhicl4::parse_document("value: \"bad\x01\""),
                       fhicl4::exception,
                       parse_error);
}

TEST_CASE("Public parser lexical rules distinguish names from string values")
{
  auto const table = fhicl4::parse_document("_Part2.Member_3: lower\n"
                                            "Part2: upper\n"
                                            "part2: distinct\n"
                                            "true_2: longer\n"
                                            "a.true: qualified\n");
  CHECK(table.find("_Part2.Member_3").to_string() == R"("lower")");
  CHECK(table.find("Part2").to_string() == R"("upper")");
  CHECK(table.find("part2").to_string() == R"("distinct")");
  CHECK(table.find("true_2").to_string() == R"("longer")");
  CHECK(table.find("a.true").to_string() == R"("qualified")");
  CHECK_THROWS_AS(fhicl4::parse_document("a . true: 1"), fhicl4::exception);

  for (auto const* key : {"2part",
                          "123",
                          "part-name",
                          R"("part")",
                          "true",
                          "false",
                          "infinity",
                          "BEGIN_PROLOG",
                          "END_PROLOG"}) {
    CAPTURE(key);
    CHECK_THROWS_AS(fhicl4::parse_document(std::string{key} + ": 1"),
                    fhicl4::exception);
  }
}

TEST_CASE(
  "Public parser lexical rules recognize line comments at token boundaries")
{
  auto const table = fhicl4::parse_document("# ignored: 1\n"
                                            "// ignored: 2\r\n"
                                            "first:\tword# ignored: 3\n"
                                            "second: word // ignored: 4\r\n"
                                            "third: word// ignored: 5\n"
                                            "fourth: '# // not comments'\n"
                                            "fifth:\v'/*ordinary*/'\n"
                                            "// ignored at end of input");
  CHECK_FALSE(table.exists("ignored"));
  CHECK(table.find("first").to_string() == R"("word")");
  CHECK(table.find("second").to_string() == R"("word")");
  CHECK(table.find("third").to_string() == R"("word")");
  CHECK(table.find("fourth").to_string() == R"("# // not comments")");
  CHECK(table.find("fifth").to_string() == R"("/*ordinary*/")");
  CHECK_THROWS_AS(fhicl4::parse_document("fifth: /*ordinary*/"),
                  fhicl4::exception);
}

TEST_CASE(
  "Public parser lexical rules canonicalize scalar and complex literals")
{
  struct Example {
    char const* input;
    value_tag tag;
    char const* canonical;
  };
  constexpr Example examples[]{
    {"true", BOOL, "true"},
    {"false", BOOL, "false"},
    {"+007", NUMBER, "7"},
    {"010", NUMBER, "10"},
    {"999999", NUMBER, "999999"},
    {"1000000", NUMBER, "1e6"},
    {"2.", NUMBER, "2"},
    {".5", NUMBER, "5e-1"},
    {"1.2500", NUMBER, "1.25"},
    {"1E+2", NUMBER, "100"},
    {"0x10", NUMBER, "16"},
    {"0B101", NUMBER, "5"},
    {"infinity", NUMBER, "+infinity"},
    {"+infinity", NUMBER, "+infinity"},
    {"-infinity", NUMBER, "-infinity"},
    {"+ 1", NUMBER, "1"},
    {"-0x10", NUMBER, "-16"},
    {"+0b10", NUMBER, "2"},
    {"( 0X10, // real part\n 0b101 )", COMPLEX, "(16,5)"},
    {"(infinity, -.5)", COMPLEX, "(+infinity,-5e-1)"},
    {"_Part2", STRING, R"("_Part2")"},
    {"Part2.Member_3", STRING, R"("Part2.Member_3")"},
    {R"("3abc_2")", STRING, R"("3abc_2")"},
    {R"("part-name")", STRING, R"("part-name")"},
    {R"($\d!~)", STRING, R"("$\\d!~")"},
    {"True", STRING, R"("True")"},
    {"true_2", STRING, R"("true_2")"},
    {"falsehood", STRING, R"("falsehood")"},
    {R"("true")", STRING, R"("true")"},
    {"'false'", STRING, R"("false")"},
    {"Infinity", STRING, R"("Infinity")"},
    {"infinity2", STRING, R"("infinity2")"},
    {"nil", STRING, R"("nil")"},
    {"Nil", STRING, R"("Nil")"},
    {"NIL", STRING, R"("NIL")"},
    {"@Nil", STRING, R"("@Nil")"},
    {"@nilx", STRING, R"("@nilx")"},
    {R"("@nil")", STRING, R"("@nil")"},
    {R"("")", STRING, R"("")"},
    {"'a\nb\tc'", STRING, R"("a\nb\tc")"},
    {"\"a\nb\tc\"", STRING, R"("a\nb\tc")"},
  };
  for (auto const& [input, tag, canonical] : examples) {
    CAPTURE(input);
    auto const table = fhicl4::parse_document(std::string{"v: "} + input);
    auto const& value = table.find("v");
    CHECK(value.is_a(tag));
    CHECK(value.to_string() == canonical);
  }

  if constexpr (std::numeric_limits<int>::digits == 31 &&
                std::numeric_limits<long>::digits == 63) {
    auto const table = fhicl4::parse_document("v: 1e4294967296");
    CHECK(table.find("v").is_a(NUMBER));
    CHECK(table.find("v").to_string() == "1");
  }

  auto const table = fhicl4::parse_document(
    "sequence: [@nil,@nil] table: {v: @nil} commented: @nil#note\n"
    "spaced: @nil #note\nlast: @nil");
  for (auto const* key : {"sequence[0]",
                          "sequence[1]",
                          "table.v",
                          "commented",
                          "spaced",
                          "last"}) {
    CAPTURE(key);
    auto const& value = table.find(key);
    CHECK(value.is_a(NIL));
    CHECK(value.to_string() == "@nil");
  }
  CHECK(table.find("sequence").to_string() == "[@nil,@nil]");
  CHECK(table.find("table").to_string() == "{v:@nil}");
  CHECK(
    ParameterSet::make(table).to_string() ==
    "commented:@nil last:@nil sequence:[@nil,@nil] spaced:@nil table:{v:@nil}");

  for (auto const* input : {".",
                            "+",
                            "-",
                            "3abc_2",
                            "part-name",
                            R"($\d+^)",
                            "0xG",
                            "0b102",
                            "(1, @nil)",
                            "(true, 1)",
                            "(1, '2')",
                            "(1, 0b102)",
                            "(1, 2, 3)",
                            "'a' 'b'",
                            R"("a""b")",
                            "'unterminated",
                            "\"unterminated",
                            "'bad\x01'",
                            R"("a\/b")"}) {
    CAPTURE(input);
    CHECK_THROWS_AS(fhicl4::parse_document(std::string{"v: "} + input),
                    fhicl4::exception);
  }
}

TEST_CASE("Value parsing recognizes nil and comments at scanner EOF")
{
  // The value entry point does not append the document loader's final newline.
  extended_value value;
  std::string unparsed;
  REQUIRE(fhicl4::parse_value_string("@nil", value, unparsed));
  CHECK(value.is_a(NIL));
  REQUIRE(fhicl4::parse_value_string("1 // note", value, unparsed));
  CHECK(value.to_string() == "1");
  REQUIRE(fhicl4::parse_value_string("1#note", value, unparsed));
  CHECK(value.to_string() == "1");
}

TEST_CASE("Public document structure and separators")
{
  auto const prolog_only =
    fhicl4::parse_document("BEGIN_PROLOG a: 1 END_PROLOG");
  CHECK(prolog_only.exists("a"));
  CHECK(ParameterSet::make(prolog_only).is_empty());
  auto const table = fhicl4::parse_document(
    "# empty prolog and adjacent prologs\n"
    "BEGIN_PROLOG END_PROLOG\n"
    "BEGIN_PROLOG hidden: 7 END_PROLOG\n"
    "BEGIN_PROLOG other: @local::hidden END_PROLOG\n"
    "result: @local::other empty_table: {} empty_seq: []\n"
    "t: { a: 1 # separator\n b: [2, // separator\n 3] }");
  auto const pset = ParameterSet::make(table);
  CHECK(table.exists("hidden"));
  CHECK_FALSE(pset.has_key("hidden"));
  CHECK_FALSE(pset.has_key("other"));
  CHECK(pset.get<int>("result") == 7);
  CHECK(pset.get<int>("t.a") == 1);
  CHECK(pset.get<std::vector<int>>("t.b") == std::vector<int>{2, 3});
  CHECK(pset.get<ParameterSet>("empty_table").is_empty());
  CHECK(pset.get<std::vector<int>>("empty_seq").empty());

  for (auto const* document :
       {"BEGIN_PROLOG BEGIN_PROLOG END_PROLOG END_PROLOG",
        "BEGIN_PROLOG x: 1",
        "END_PROLOG",
        "x: 1 BEGIN_PROLOG END_PROLOG",
        "{ x: 1 }",
        "x: 1, y: 2",
        "t: {a: 1, b: 2}",
        "t: {a.b: 1}",
        "s: [,1]",
        "s: [1,]",
        "s: [1,,2]",
        "s: [1 2]"}) {
    CAPTURE(document);
    CHECK_THROWS_AS(fhicl4::parse_document(document), fhicl4::exception);
  }
}

TEST_CASE("Document references resolve completed root bindings at parse time")
{
  auto const table =
    fhicl4::parse_document("BEGIN_PROLOG\n"
                           "base: { item: 10 seq: [11, 12] }\n"
                           "END_PROLOG\n"
                           "before: @local::base.item\n"
                           "indexed: @local::base.seq[1]\n"
                           "nested: { value: @local::base . seq [ 0 ] }\n"
                           "whole: [@local::base.seq, 13]\n"
                           "source: 20 snapshot: @local::source\n"
                           "source: 21 later: @local::source\n");
  auto const pset = ParameterSet::make(table);
  CHECK(pset.get<int>("before") == 10);
  CHECK(pset.get<int>("indexed") == 12);
  CHECK(pset.get<int>("nested.value") == 11);
  CHECK(table.find("whole[0][1]").to_string() == "12");
  CHECK(table.find("whole[1]").to_string() == "13");
  CHECK(pset.get<int>("snapshot") == 20);
  CHECK(pset.get<int>("later") == 21);

  auto const cant_find = Catch::Matchers::Predicate<fhicl4::exception>(
    [](auto const& e) { return e.categoryCode() == error::cant_find; });
  for (auto const* document : {"x: @local::later later: 1",
                               "t: { a: 1 b: @local::a }",
                               "t: { a: 1 b: @local::t.a }",
                               "s: [1] x: @local::s[1]"}) {
    CAPTURE(document);
    CHECK_THROWS_MATCHES(
      fhicl4::parse_document(document), fhicl4::exception, cant_find);
  }
}

TEST_CASE("Document splice directives copy table and sequence contents")
{
  auto const table = fhicl4::parse_document(
    "BEGIN_PROLOG\n"
    "templates: { tab: { a: 1 b: [2,3] } seq: [4,5] }\n"
    "empty: []\n"
    "END_PROLOG\n"
    "@table::templates.tab\n"
    "nested: { @table::templates.tab c: 6 }\n"
    "items: [0, @sequence::templates.seq, @sequence::empty, 7]\n"
    "single: [@local::templates.seq]\n");
  auto const pset = ParameterSet::make(table);
  CHECK(pset.get<int>("a") == 1);
  CHECK(pset.get<std::vector<int>>("b") == std::vector<int>{2, 3});
  CHECK(pset.get<int>("nested.a") == 1);
  CHECK(pset.get<int>("nested.c") == 6);
  CHECK(pset.get<std::vector<int>>("items") == std::vector<int>{0, 4, 5, 7});
  CHECK(pset.get<std::vector<std::vector<int>>>("single") ==
        std::vector<std::vector<int>>{{4, 5}});

  auto const type_mismatch = Catch::Matchers::Predicate<fhicl4::exception>(
    [](auto const& e) { return e.categoryCode() == error::type_mismatch; });
  for (auto const* document :
       {"v: 1 @table::v", "v: 1 t: { @table::v }", "v: 1 s: [@sequence::v]"}) {
    CAPTURE(document);
    CHECK_THROWS_MATCHES(
      fhicl4::parse_document(document), fhicl4::exception, type_mismatch);
  }
  for (auto const* document : {"@table::missing", "s: [@sequence::missing]"}) {
    CAPTURE(document);
    CHECK_THROWS_MATCHES(
      fhicl4::parse_document(document),
      fhicl4::exception,
      Catch::Matchers::Predicate<fhicl4::exception>(
        [](auto const& e) { return e.categoryCode() == error::cant_find; }));
  }
}

TEST_CASE("Document directive spelling and database identifiers")
{
  for (std::string const id : {"0123456789abcdefabcdef0123456789",
                               "0123456789ABCDEFABCDEF0123456789",
                               "0123456789abcdefABCDEF0123456789"}) {
    CAPTURE(id);
    auto const table = fhicl4::parse_document("id: @id::" + id);
    CHECK(table.find("id").is_a(TABLEID));
    CHECK(table.find("id").to_string() == "@id::" + id);
  }

  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("v: @db::name"),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == error::unimplemented; }));
  for (auto const* document :
       {"v: @id::0123",
        "v: @id:: 0123456789abcdefABCDEF0123456789",
        "v: @id::0123456789abcdefABCDEF012345678G",
        "v: @id::0123456789abcdefABCDEF012345678",
        "v: @id::0123456789abcdefABCDEF01234567890",
        "v: @id::0123456789abcdefABCDEF0123456789G",
        "v: @id::0123456789abcdefABCDEF0123456789_",
        "v: @id::0123456789abcdefABCDEF012345678\xc3\xa9",
        "v: @id::0123456789abcdefABCDEF0123456789abcdefAB",
        "v: @local:: name",
        "v: @db:: name",
        "@table:: name",
        "v: [@sequence:: name]",
        "v: @sequence::name",
        "v: @table::name",
        "@local::name"}) {
    CAPTURE(document);
    CHECK_THROWS_AS(fhicl4::parse_document(document), fhicl4::exception);
  }
}

TEST_CASE("parse_document_test/document_test/bad_lookup")
{
  std::string document = "x: @local::dead\n";
  CHECK_THROWS_AS(fhicl4::parse_document(document), fhicl4::exception);
}

TEST_CASE("parse_document_test/document_test/bad_expand_table")
{
  std::string document = "BEGIN_PROLOG\n"
                         "bad: John\n"
                         "END_PROLOG\n"
                         "@table::bad\n";
  CHECK_THROWS_AS(fhicl4::parse_document(document), fhicl4::exception);
}

TEST_CASE("parse_document_test/document_test/bad_expand_sequence")
{
  std::string document = "BEGIN_PROLOG\n"
                         "bad: John\n"
                         "END_PROLOG\n"
                         "f: [ @sequence::bad ]\n";
  CHECK_THROWS_AS(fhicl4::parse_document(document), fhicl4::exception);
}

TEST_CASE("parse_document_test/document_test/colon_spacing")
{
  std::string const prolog = "BEGIN_PROLOG\n"
                             "t: { a: 7 b: 6}\n"
                             "s: [ 7, 6, 7 ]\n"
                             "END_PROLOG\n";
  std::vector<std::string> refs{
    "t1: @local::t\n",
    "@table::t\n",
    "s2: [ 1, 2, @sequence::s ]\n",
    "a: @id::00010203040506070809101112131415\n",
    "t1: { t2: @local::t }\n",
    "t1: { @table::t }\n",
    "t1: { s1: [ 1, 2, 3, @sequence::s ] }\n",
    "t1: { a: @id::00010203040506070809101112131415 }\n",
  };
  for (auto const& ref : refs) {
    CHECK_NOTHROW(fhicl4::parse_document(prolog + ref));
    auto const cpos = ref.find("::");
    REQUIRE(cpos != std::string::npos);
    std::string bad1{ref};
    std::string bad2{ref};
    bad1.insert(cpos, " ");
    CHECK_THROWS_AS(fhicl4::parse_document(prolog + bad1), fhicl4::exception);
    bad2.insert(cpos + 2, " ");
    CHECK_THROWS_AS(fhicl4::parse_document(prolog + bad2), fhicl4::exception);
  }
}

TEST_CASE("parse_document_test/document_test/protect_ignore_01")
{
  std::string const doc = "x @protect_ignore: 29\n"
                          "x: 33\n"
                          "x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_02")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_ignore: 29\n"
                          "x: 33\n"
                          "END_PROLOG\n"
                          "x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("x") == 37ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_03")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_ignore: 29\n"
                          "END_PROLOG\n"
                          "x @protect_ignore: 33\n"
                          "x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("x") == 33ul);
}

#define PV_EXCEPTION                                                           \
  CHECK_THROWS_MATCHES(fhicl4::parse_document(doc),                            \
                       fhicl4::exception,                                      \
                       Catch::Matchers::Predicate<fhicl4::exception>(          \
                         [](fhicl4::exception const& e) -> bool {              \
                           return e.categoryCode() ==                          \
                                    fhicl4::error::parse_error &&              \
                                  e.root_cause() == "Protection violation";    \
                         }))

TEST_CASE("parse_document_test/document_test/protect_ignore_04")
{
  std::string const doc = "x @protect_ignore: 29\n"
                          "x @protect_ignore: 33\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_05")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_ignore: 29\n"
                          "x @protect_ignore: 33\n"
                          "END_PROLOG\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_06")
{
  std::string const doc = "a: { x @protect_ignore: 29 }\n"
                          "a.x: 33\n"
                          "a.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_07")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { x @protect_ignore: 29 }\n"
                          "a.x: 33\n"
                          "END_PROLOG\n"
                          "a.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 37ul);
  CHECK(tbl.find("a.x").protection == fhicl4::Protection::NONE);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_08")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { x @protect_ignore: 29 } \n"
                          "END_PROLOG\n"
                          "a.x @protect_ignore: 33\n"
                          "a.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_09")
{
  std::string const doc = "a: { x @protect_ignore: 29 }\n"
                          "a.x @protect_ignore: 33\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_10")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { x @protect_ignore: 29 }\n"
                          "a.x @protect_ignore: 33\n"
                          "END_PROLOG\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_11")
{
  std::string const doc = "a @protect_ignore: { x: 29 }\n"
                          "a.x: 33\n"
                          "a.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_12")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a @protect_ignore: { x: 29 }\n"
                          "a.x: 33\n"
                          "END_PROLOG\n"
                          "a.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 37ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_13")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a @protect_ignore: { x: 29 }\n"
                          "END_PROLOG\n"
                          "a @protect_ignore: { x: 33 }\n"
                          "a.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_14")
{
  std::string const doc = "a @protect_ignore: { x: 29 }\n"
                          "a @protect_ignore: { x: 33 }\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_15")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a @protect_ignore: { x: 29 }\n"
                          "a @protect_ignore: { x: 33 }\n"
                          "END_PROLOG\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_16")
{
  std::string const doc = "a: { b @protect_ignore: { x: 29 } }\n"
                          "a.b.x: 33\n"
                          "a.b.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_17")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { b @protect_ignore: { x: 29 } }\n"
                          "a.b.x: 33\n"
                          "END_PROLOG\n"
                          "a: { b @protect_ignore: { x: 37 } }\n"
                          "a.b.x: 41\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 37ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_18")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { b @protect_ignore: { x: 29 } }\n"
                          "END_PROLOG\n"
                          "a: { b @protect_ignore: { x: 33 } }\n"
                          "a.b.x: 37\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_19")
{
  std::string const doc = "a: { b @protect_ignore: { x: 29 } }\n"
                          "a: { b @protect_ignore: { x: 33 } }\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_20")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { b @protect_ignore: { x: 29 } }\n"
                          "a: { b @protect_ignore: { x: 33 } }\n"
                          "END_PROLOG\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_ignore_21")
{
  std::string const doc = "a: { x: 29 }\n"
                          "a.x @protect_ignore: 33\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_ignore_22")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { x: 29 }\n"
                          "a.x @protect_ignore: 33\n"
                          "END_PROLOG\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_ignore_23")
{
  // Even though 'x' is nested inside of 'a', which has a protection
  // of PROTECT_IGNORE, the protection of 'x' is still NONE.
  std::string const doc = "a @protect_ignore: { x: 29 }\n"
                          "a.x: 33";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 29ul);
  CHECK(tbl.find("a").protection == Protection::PROTECT_IGNORE);
  CHECK(tbl.find("a.x").protection == Protection::NONE);
}

TEST_CASE("parse_document_test/document_test/protect_error_01")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_error: 29\n"
                          "x: 37\n"
                          "END_PROLOG\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_error_02")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_error: 29\n"
                          "END_PROLOG\n"
                          "x: 33\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_error_03")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_error: 29\n"
                          "END_PROLOG\n"
                          "x @protect_error: 33\n"
                          "x: 37\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_error_04")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_ignore: 29\n"
                          "x @protect_error: 33\n"
                          "END_PROLOG\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_error_05")
{
  std::string const doc = "x @protect_ignore: 29\n"
                          "x @protect_error: 33\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_error_06")
{
  std::string const doc = "a: { x @protect_error: 29 }\n"
                          "a: { x @protect_error: 33 }\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_error_07")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { x @protect_error: 29 }\n"
                          "a: { x @protect_error: 33 }\n"
                          "END_PROLOG\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.x") == 33ul);
}

TEST_CASE("parse_document_test/document_test/protect_error_08")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { x @protect_error: 29 }\n"
                          "a.x: 33\n"
                          "END_PROLOG\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_error_09")
{
  std::string const doc = "a: { x @protect_error: 29 }\n"
                          "a.x: 33\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_error_10")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { b: { x @protect_error: 29 } } \n"
                          "a.b.x: 33\n"
                          "END_PROLOG\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_error_11")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "a: { b @protect_error: { x: 29 } }\n"
                          "a.b: { x: 33 }\n"
                          "END_PROLOG\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/erase_01")
{
  std::string const doc = "x: 29\n"
                          "x: @erase";
  auto const tbl = fhicl4::parse_document(doc);
  CHECK(tbl.empty());
}

TEST_CASE("parse_document_test/document_test/erase_02")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x: 29\n"
                          "x: @erase"
                          "END_PROLOG\n";
  auto const tbl = fhicl4::parse_document(doc);
  CHECK(tbl.empty());
}

TEST_CASE("parse_document_test/document_test/erase_03")
{
  std::string const doc = "x @protect_ignore: 29\n"
                          "x: @erase";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/erase_04")
{
  std::string const doc = "x @protect_error: 29\n"
                          "x: @erase";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/erase_05")
{
  std::string const doc = "a: { b @protect_ignore: { x: 29 } }\n"
                          "a: @erase\n";
  auto const tbl = fhicl4::parse_document(doc);
  CHECK(tbl.empty());
}

TEST_CASE("parse_document_test/document_test/erase_06")
{
  std::string const doc = "a: { b @protect_ignore: { x: 29 } }\n"
                          "a.b: @erase\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/erase_07")
{
  std::string const doc = "a: { b @protect_ignore: { x: 29 } }\n"
                          "a.b.x: @erase\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/erase_08")
{
  std::string const doc = "a: { b @protect_ignore: { c: { x: 29 } } }\n"
                          "a.b.c: @erase\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.c.x") == 29ul);
}

TEST_CASE("parse_document_test/document_test/erase_09")
{
  std::string const doc = "a: { b @protect_error: { c: { x: 29 } } }\n"
                          "a.b.c: @erase\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/erase_10")
{
  std::string const doc = "a: { b @protect_error: { c: { x: 29 } } }\n"
                          "a.b: @erase\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/erase_11")
{
  std::string const doc = "a: { b @protect_error: { x: 29 } }\n"
                          "a: @erase\n";
  auto const tbl = fhicl4::parse_document(doc);
  CHECK(tbl.empty());
}

TEST_CASE("parse_document_test/document_test/protect_local_01")
{
  std::string const doc = "a @protect_ignore: 42\n"
                          "b: @local::a\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.find("b").protection == Protection::NONE);
}

TEST_CASE("parse_document_test/document_test/protect_local_02")
{
  std::string const doc = "a @protect_error: 42\n"
                          "b: 43\n"
                          "b: @local::a\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("b") == 42ul);
}

TEST_CASE("parse_document_test/document_test/protect_local_03")
{
  std::string const doc = "a @protect_ignore: 42\n"
                          "b: @local::a\n"
                          "b: @erase\n"
                          "b: 43\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("b") == 43ul);
}

TEST_CASE("parse_document_test/document_test/protect_local_04")
{
  std::string const doc = "a @protect_error: 42\n"
                          "b: @local::a\n"
                          "b: 43\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("b") == 43ul);
}

TEST_CASE("parse_document_test/document_test/protect_local_05")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_ignore: 27\n"
                          "a: { b: { x: @local::x } }\n"
                          "END_PROLOG\n"
                          "a: @local::a\n"
                          "a.b.x: 29\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 29ul);
  CHECK(tbl.find("a.b.x").protection == Protection::NONE);
}

TEST_CASE("parse_document_test/document_test/protect_local_06")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_ignore: 27\n"
                          "a: { b: { x: @local::x } }\n"
                          "END_PROLOG\n"
                          "a @protect_error: @local::a\n"
                          "a.b.x: 29\n";
  PV_EXCEPTION;
}

TEST_CASE("parse_document_test/document_test/protect_local_07")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x @protect_ignore: 27\n"
                          "a: { b: { x: @local::x } }\n"
                          "END_PROLOG\n"
                          "a @protect_ignore: @local::a\n"
                          "a.b.x: 29\n";
  auto tbl = fhicl4::parse_document(doc);
  CHECK(tbl.get<std::size_t>("a.b.x") == 27ul);
  CHECK(tbl.find("a.b.x").protection == Protection::NONE);
  CHECK(tbl.find("a").protection == Protection::PROTECT_IGNORE);
}

namespace {
  bool
  is_parse_error_at(fhicl4::exception const& e, size_t line, size_t charpos)
  {
    bool result = e.categoryCode() == fhicl4::error::parse_error;
    if (result) {
      using std::to_string;
      static std::regex const RE(
        "detected at or near line (\\d+), character (\\d+)");
      std::smatch sm;
      std::string match_string = e.what();
      result = std::regex_search(match_string, sm, RE) &&
               sm[1] == to_string(line) && sm[2] == to_string(charpos);
    }
    return result;
  }
}

#define PARSE_ERROR(line, charpos)                                             \
  CHECK_THROWS_MATCHES(                                                        \
    fhicl4::parse_document(doc),                                               \
    fhicl4::exception,                                                         \
    Catch::Matchers::Predicate<fhicl4::exception>(                             \
      std::bind(&is_parse_error_at, std::placeholders::_1, line, charpos)));

TEST_CASE("parse_document_test/document_test/bad_par_01")
{
  std::string const doc = "x: 26\n"
                          "a 36\n";
  PARSE_ERROR(2, 1);
}

TEST_CASE("parse_document_test/document_test/bad_par_02")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x: 26\n"
                          "a: 36\n"
                          "END_PROLOG\n"
                          "y: 26\n"
                          "b 36\n";
  PARSE_ERROR(6, 1);
}

TEST_CASE("parse_document_test/document_test/bad_prolog")
{
  std::string const doc = "BEGIN_PROLOG\n"
                          "x: 26\n"
                          "a 36\n"
                          "END_PROLOG\n";
  PARSE_ERROR(3, 1);
}

TEST_CASE("parse_document_test/document_test/parse_error_source_excerpt")
{
  std::string const doc = "x: 26\n"
                          "  a 36\n";
  CHECK_THROWS_MATCHES(fhicl4::parse_document(doc),
                       fhicl4::exception,
                       Catch::Matchers::Predicate<fhicl4::exception>(
                         [](fhicl4::exception const& e) {
                           std::string const message = e.what();
                           return is_parse_error_at(e, 2, 3) &&
                                  message.find("    a 36\n    ^") !=
                                    std::string::npos;
                         }));
}

namespace {
  namespace fs = std::filesystem;

  struct lookup_fixture {
    fs::path previous = fs::current_path();
    std::string root =
      (fs::temp_directory_path() / "fhicl-lookup-XXXXXX").string();

    lookup_fixture()
    {
      REQUIRE(::mkdtemp(root.data()) != nullptr);
      try {
        fs::create_directory(fs::path{root} / "search");
        fs::current_path(root);
      }
      catch (...) {
        std::error_code ec;
        fs::remove_all(root, ec);
        throw;
      }
    }

    ~lookup_fixture()
    {
      std::error_code ec;
      fs::current_path(previous, ec);
      fs::remove_all(root, ec);
    }

    static void
    write(char const* path, std::string_view text)
    {
      std::ofstream out{path, std::ios::binary};
      out << text;
      out.close();
      REQUIRE(out.good());
    }
  };

  using lookup_mode = lookup_policy::mode;

  auto
  diagnostic(error category, std::initializer_list<std::string_view> parts)
  {
    return Catch::Matchers::Predicate<fhicl4::exception>(
      [category, parts = std::vector<std::string_view>{parts}](auto const& e) {
        if (e.categoryCode() != category)
          return false;
        std::string_view message{e.what()};
        for (auto part : parts) {
          auto const pos = message.find(part);
          if (pos == std::string_view::npos)
            return false;
          message.remove_prefix(pos + part.size());
        }
        return true;
      });
  }
}

TEST_CASE_METHOD(lookup_fixture,
                 "Document lookup honors literal and search paths")
{
  write("selected.fcl", "v: 1");
  write("search/selected.fcl", "v: 2");
  write("search/only.fcl", "v: 3");
  fs::create_symlink("unreadable.fcl", "unreadable.fcl");
  auto const absolute = (fs::path{root} / "selected.fcl").string();
  lookup_policy literal;
  CHECK(literal("./selected.fcl") == "./selected.fcl");
  lookup_policy search{lookup_mode::all, "missing:search:"};
  CHECK(search("./selected.fcl") == "search/./selected.fcl");
  lookup_policy nonabsolute{lookup_mode::nonabsolute, "search:"};
  CHECK(nonabsolute(absolute) == absolute);
  CHECK(nonabsolute("selected.fcl") == "search/selected.fcl");
  lookup_policy permissive{lookup_mode::permissive, "search"};
  CHECK(permissive("only.fcl") == "search/only.fcl");
  permissive.reset();
  CHECK(permissive(absolute) == absolute);

  // CTest supplies FHICL_FILE_PATH=. for this target.
  lookup_policy environment{lookup_mode::all};
  CHECK(environment("selected.fcl") == "./selected.fcl");
  CHECK_THROWS_MATCHES(search("absent.fcl"),
                       fhicl4::exception,
                       diagnostic(error::cant_find, {"absent.fcl"}));
  CHECK_THROWS_MATCHES(
    lookup_policy(lookup_mode::all, "FHICL_TEST_UNSET_LOOKUP_PATH"),
    fhicl4::exception,
    diagnostic(error::cant_find,
               {"environment variable", "FHICL_TEST_UNSET_LOOKUP_PATH"}));

  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("absent.fcl", literal),
    fhicl4::exception,
    diagnostic(error::cant_find, {"can't open", "absent.fcl"}));
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("unreadable.fcl", literal),
    fhicl4::exception,
    diagnostic(error::cant_find, {"can't open", "unreadable.fcl"}));
  struct failing_buffer : std::streambuf {
    int_type
    underflow() override
    {
      throw std::runtime_error{"read failure"};
    }
  } buffer;
  std::istream unreadable{&buffer};
  CHECK_THROWS_MATCHES(fhicl4::parse_document(unreadable, literal),
                       fhicl4::exception,
                       diagnostic(error::cant_find, {"Can't read", "-"}));
}

TEST_CASE_METHOD(lookup_fixture,
                 "Document lookup preserves first-file policy state")
{
  for (auto const* file : {"first.fcl", "second.fcl", "include.fcl"}) {
    write(file, "v: 1");
    auto const searched = std::string{"search/"} + file;
    write(searched.c_str(), "v: 2");
  }
  write("search/failed.fcl", "v: 2");

  for (auto mode : {lookup_mode::after1, lookup_mode::permissive}) {
    CAPTURE(mode);
    lookup_policy policy{mode, "search:"};
    CHECK(fhicl4::parse_document("first.fcl", policy).get<int>("v") == 1);
    CHECK(fhicl4::parse_document("second.fcl", policy).get<int>("v") == 2);
    policy.reset();
    CHECK(fhicl4::parse_document("second.fcl", policy).get<int>("v") == 1);

    policy.reset();
    auto const* missing =
      mode == lookup_mode::after1 ? "failed.fcl" : "absent.fcl";
    CHECK_THROWS_MATCHES(fhicl4::parse_document(missing, policy),
                         fhicl4::exception,
                         diagnostic(error::cant_find, {missing}));
    CHECK(fhicl4::parse_document("first.fcl", policy).get<int>("v") == 2);

    policy.reset();
    std::istringstream input{"#include \"include.fcl\"\n"};
    CHECK(fhicl4::parse_document(input, policy).get<int>("v") == 1);
    CHECK(fhicl4::parse_document("second.fcl", policy).get<int>("v") == 2);
  }
}

TEST_CASE_METHOD(lookup_fixture, "Document loading tracks transitive includes")
{
  write("root.fcl",
        "begin: 1\r\n#include \"middle.fcl\"\r\nfirst_leaf: @local::leaf\n"
        "#include \"./leaf.fcl\"\nend: 2");
  write("middle.fcl", "middle: 1\r#include \"leaf.fcl\"\n");
  write("leaf.fcl", "\r\n  leaf: 3");
  lookup_policy policy;
  auto table = fhicl4::parse_document("root.fcl", policy);
  CHECK(table.get<int>("first_leaf") == 3);
  CHECK(table.get<int>("leaf") == 3);
  CHECK(table.find("leaf").src_info == "./leaf.fcl:2");
  CHECK(table.find("middle").src_info == "middle.fcl:1");
  CHECK(table.find("end").src_info == "root.fcl:5");

  write("leaf.fcl", "#include \"./root.fcl\"");
  CHECK_THROWS_MATCHES(fhicl4::parse_document("root.fcl", policy),
                       fhicl4::exception,
                       diagnostic(error::parse_error,
                                  {"Recursive #include",
                                   "./root.fcl",
                                   "line 1 of file \"leaf.fcl\"",
                                   "line 2 of file \"middle.fcl\"",
                                   "line 2 of file \"root.fcl\""}));
  write("leaf.fcl", "#include \"absent.fcl\"");
  lookup_policy search{lookup_mode::all, ".:"};
  CHECK_THROWS_MATCHES(fhicl4::parse_document("root.fcl", search),
                       fhicl4::exception,
                       diagnostic(error::cant_find,
                                  {"absent.fcl",
                                   "line 1 of file \"./leaf.fcl\"",
                                   "line 2 of file \"./middle.fcl\"",
                                   "line 2 of file \"./root.fcl\""}));
}

TEST_CASE_METHOD(lookup_fixture,
                 "Document parsing loads includes from strings and streams")
{
  write("leaf.fcl", "leaf: 3");
  std::string const doc = "#include \"leaf.fcl\" \t\r\n"
                          "  #include \"absent.fcl\"\r"
                          "value: @local::leaf\n"
                          "text: 'first\n  #include \"absent.fcl\"'";
  lookup_policy policy;
  std::istringstream input{doc};
  for (auto const& table :
       {fhicl4::parse_document(doc), fhicl4::parse_document(input, policy)}) {
    CHECK(table.find("value").to_string() == "3");
    CHECK(table.find("leaf").src_info == "leaf.fcl:1");
    CHECK(table.find("value").src_info == "-:3");
    CHECK(table.find("text").to_string() ==
          R"("first\n  #include \"absent.fcl\"")");
  }

  write("leaf.fcl", "leaf: 3\r#include \"\"");
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document(doc),
    fhicl4::exception,
    diagnostic(error::parse_error,
               {"Malformed #include directive",
                "#include \"\"\n   at line 2 of file leaf.fcl",
                "included from line 1 of file \"-\""}));
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("#include \"leaf.fcl\" # note"),
    fhicl4::exception,
    diagnostic(error::parse_error, {"Malformed #include directive"}));
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document(R"(#include "leaf.fcl" # "note")"),
    fhicl4::exception,
    diagnostic(error::cant_find, {R"(leaf.fcl" # "note)"}));
}

TEST_CASE_METHOD(lookup_fixture,
                 "Public parser diagnostics highlight original source lines")
{
  std::string const root_prefix = "a: 1\r\n#include \"middle.fcl\"\r\n\r";
  write("root.fcl", root_prefix + "  parent 2");
  write("middle.fcl", "middle: 1\r#include \"leaf.fcl\"\n");
  write("leaf.fcl", "leaf: 3\r\n\r\t  broken 4");
  lookup_policy policy;
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("root.fcl", policy),
    fhicl4::exception,
    diagnostic(error::parse_error,
               {"leaf.fcl:3: syntax error",
                "near line 3, character 4)\n"
                "  included from line 2 of file \"middle.fcl\"\n"
                "  included from line 2 of file \"root.fcl\"\n"
                "  \n  \t  broken 4\n     ^"}));

  write("leaf.fcl", "leaf: 3\r\n\r");
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("root.fcl", policy),
    fhicl4::exception,
    diagnostic(error::parse_error,
               {"root.fcl:4: syntax error",
                "near line 4, character 3)\n  \n    parent 2\n    ^"}) &&
      Catch::Matchers::Predicate<fhicl4::exception>(
        [](fhicl4::exception const& e) {
          return !std::string_view{e.what()}.contains("included from");
        },
        "has no include trace"));

  write("root.fcl", root_prefix + "  parent: 2");
  write("leaf.fcl", "leaf: 3\r\n\r\t  fixed: 4");
  auto table = fhicl4::parse_document("root.fcl", policy);
  CHECK(table.get<int>("fixed") == 4);
  CHECK(table.get<int>("parent") == 2);
  CHECK(table.find("fixed").src_info == "leaf.fcl:3");
  CHECK(table.find("middle").src_info == "middle.fcl:1");
  CHECK(table.find("parent").src_info == "root.fcl:4");

  write("root.fcl", "#include \"leaf.fcl\"");
  write("leaf.fcl", "leaf: [3,\r\n\r\n");
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("leaf.fcl", policy),
    fhicl4::exception,
    diagnostic(error::parse_error,
               {"leaf.fcl:2: syntax error", "near line 2, character 1)"}));
  CHECK_THROWS_MATCHES(
    fhicl4::parse_document("root.fcl", policy),
    fhicl4::exception,
    diagnostic(error::parse_error,
               {"leaf.fcl:2: syntax error",
                "near line 2, character 1)\n"
                "  included from line 1 of file \"root.fcl\"\n"
                "  \n  \n  ^"}));
}

namespace {
  unit_system
  make_parser_test_units()
  {
    unit_system sys;
    sys.register_base_dimension("m", "mm", {1.0, -3});
    sys.register_base_dimension("s", "ns", {1.0, -9});
    sys.register_preferred_unit("mm", {1.0, -3}, dimension_vec::base("m"));
    sys.register_preferred_unit("ns", {1.0, -9}, dimension_vec::base("s"));

    sys.register_unit("m", {1.0, 0}, dimension_vec::base("m"));
    sys.register_unit("cm", {1.0, -2}, dimension_vec::base("m"));
    sys.register_unit("mm", {1.0, -3}, dimension_vec::base("m"));
    sys.register_unit("km", {1.0, 3}, dimension_vec::base("m"));
    sys.register_unit("in", {2.54, -2}, dimension_vec::base("m"));
    sys.register_unit("s", {1.0, 0}, dimension_vec::base("s"));
    sys.register_unit("ns", {1.0, -9}, dimension_vec::base("s"));
    sys.register_unit("h", {3.6, 3}, dimension_vec::base("s"));

    dimension_vec const xs_dim = dimension_vec::base("kind_cross_section");
    sys.register_base_dimension("kind_cross_section", "nb", {1.0, -37});
    sys.register_preferred_unit("nb", {1.0, -37}, xs_dim);
    sys.register_unit("nb", {1.0, -37}, xs_dim);
    sys.register_unit("fb", {1.0, -43}, xs_dim);

    dimension_vec const energy_dim{{{"g", 1}, {"m", 2}, {"s", -2}}};
    sys.register_base_dimension("g", "g", {1.0, 0});
    sys.register_preferred_unit("MeV", {1.602176634, -10}, energy_dim);
    sys.register_unit("keV", {1.602176634, -13}, energy_dim);
    sys.register_unit("MeV", {1.602176634, -10}, energy_dim);

    dimension_vec const voltage_dim{{{"g", 1}, {"m", 2}, {"s", -3}, {"A", -1}}};
    sys.register_base_dimension("A", "A", {1.0, 0});
    sys.register_preferred_unit("V", {1.0, 3}, voltage_dim);
    sys.register_unit("V", {1.0, 3}, voltage_dim);
    return sys;
  }
}

TEST_CASE_METHOD(
  lookup_fixture,
  "unit_system overloads parse quantities and preserve comma-free "
  "tables, qualified keys, and binding modifiers")
{
  auto const units = make_parser_test_units();

  std::string const doc = R"(
    x: 5 mm
    compact: 5mm
    pitch: 5.4 mm
    pitch_compact: 5.4mm
    comma_free: { a: 5 s: 2 m: 3 in: 4 }
    t: { s: [ { entry: 1 mm } ] }
    t.s[0].entry: 8.12 cm
    s @protect_ignore: 7 ns
    s: 9 ns
    m @protect_error: 2 s
    in @protect_ignore: 1 in
  )";

  auto const tbl = fhicl4::parse_document(doc, units);
  CHECK(tbl.find("x").is_a(QUANTITY));
  CHECK(tbl.find("x").to_string() == "5 mm");
  CHECK(tbl.find("compact").to_string() == "5 mm");
  CHECK(tbl.find("pitch").to_string() == "5.4 mm");
  CHECK(tbl.find("pitch_compact").to_string() == "5.4 mm");

  std::istringstream iss{doc};
  lookup_policy policy;
  auto const stream_tbl = fhicl4::parse_document(iss, policy, units);
  CHECK(ParameterSet::make(stream_tbl) == ParameterSet::make(doc, units));

  write("units_cfg.fcl", doc);
  auto const file_tbl = fhicl4::parse_document("units_cfg.fcl", policy, units);
  auto const file_ps = ParameterSet::make("units_cfg.fcl", policy, units);
  CHECK(ParameterSet::make(file_tbl) == file_ps);

  CHECK(file_ps.get<int>("comma_free.a") == 5);
  CHECK(file_ps.get<int>("comma_free.s") == 2);
  CHECK(file_ps.get<int>("comma_free.m") == 3);
  CHECK(file_ps.get<int>("comma_free.in") == 4);
  CHECK(file_tbl.find("t.s[0].entry").to_string() == "81.2 mm");
  CHECK(file_tbl.find("s").to_string() == "7 ns");
  CHECK(file_tbl.find("m").to_string() == "2000000000 ns");
  CHECK(file_tbl.find("in").to_string() == "25.4 mm");

  // Unitless overloads default to empty unit_system and reject unit suffixes.
  CHECK_THROWS_MATCHES(fhicl4::parse_document("x: 5 mm"),
                       fhicl4::exception,
                       diagnostic(error::parse_error, {"unknown unit", "mm"}));
  CHECK_THROWS_MATCHES(ParameterSet::make("x: 5 mm"),
                       fhicl4::exception,
                       diagnostic(error::parse_error, {"unknown unit", "mm"}));
}

TEST_CASE("Compound derived units, arithmetic precedence, complex scalars, and "
          "@local:: subexpressions evaluate and canonicalize accurately")
{
  auto const units = make_parser_test_units();

  // Equivalent expressions canonicalize to identical ParameterSet and ID.
  auto const ps_expr1 = ParameterSet::make("x: 5 * mm + 3 *in", units);
  auto const ps_expr2 = ParameterSet::make("x: 3 in + 5mm", units);
  auto const ps_expr3 = ParameterSet::make("x: 8.12 cm", units);
  CHECK(ps_expr1.to_string() == "x:81.2 mm");
  CHECK(ps_expr1 == ps_expr2);
  CHECK(ps_expr1 == ps_expr3);
  CHECK(ps_expr1.id() == ps_expr2.id());
  CHECK(ps_expr1.id() == ps_expr3.id());

  std::string const doc = R"(
    BEGIN_PROLOG
      pad_w @protect_error: 5 mm
      pad_h @protect_ignore: 2 mm
      re @protect_error: 3
      im: 5
    END_PROLOG

    drift_speed: 5 mm/s
    accel: 9.81 m/s^2
    lumi: 100 fb^-1
    density: 2.1e22 cm^-3
    highway: 10 km / 2 h
    exact_speed: 7.2 km / 2 h
    grouped: (5 + 3) * (4 mm - 1.5 mm) / 2
    squared: (5 mm)^2
    neg_qty: -5.4e-1 cm
    pos_qty: +2.5E+1 ns
    pos_inf: +infinity
    neg_inf: -infinity
    double_neg_inf: --infinity
    sum_inf: 10 + infinity
    events: 6.5 nb * 100 fb^-1
    cmplx: (1 + 2 * 3, @local::im - @local::re)
    cmplx_inf: (-infinity, +0.5 * 4)
    pad_area: @local::pad_w * @local::pad_h
  )";

  auto const tbl = fhicl4::parse_document(doc, units);
  CHECK(tbl.find("drift_speed").to_string() == "5e-09 mm/ns");
  CHECK(tbl.find("accel").to_string() == "9.81e-15 mm/ns^2");
  CHECK(tbl.find("lumi").to_string() == "100000000 1/nb");
  CHECK(tbl.find("density").to_string() == "2.1e+19 1/mm^3");

  // 10 km / 2 h evaluates as (10 km) / (2 h), with speed dimension mm/ns.
  auto const highway_qv = quantity_value(tbl.find("highway"));
  CHECK(highway_qv.dim ==
        (dimension_vec::base("m") / dimension_vec::base("s")));
  auto const two_hours_in_five_km_ps =
    ParameterSet::make("highway: (10 km) / (2 h)", units);
  CHECK(
    tbl.find("highway").to_string() ==
    two_hours_in_five_km_ps.to_string().substr(std::string{"highway:"}.size()));
  CHECK(tbl.find("exact_speed").to_string() == "1e-06 mm/ns");

  CHECK(tbl.find("grouped").to_string() == "10 mm");
  CHECK(tbl.find("squared").to_string() == "25 mm^2");
  CHECK(tbl.find("neg_qty").to_string() == "-5.4 mm");
  CHECK(tbl.find("pos_qty").to_string() == "25 ns");
  CHECK(tbl.find("pos_inf").to_string() == "+infinity");
  CHECK(tbl.find("neg_inf").to_string() == "-infinity");
  CHECK(tbl.find("double_neg_inf").to_string() == "+infinity");
  CHECK(tbl.find("sum_inf").to_string() == "+infinity");

  // Cancelling dimensions yield a unitless NUMBER, not a QUANTITY.
  CHECK(tbl.find("events").is_a(NUMBER));
  CHECK(tbl.find("events").to_string() == "6.5e8");

  CHECK(tbl.find("cmplx").is_a(COMPLEX));
  CHECK(tbl.find("cmplx").to_string() == "(7,2)");
  CHECK(tbl.find("cmplx_inf").to_string() == "(-infinity,2)");

  // @local:: inside expressions does not propagate binding protection (ADR
  // 0003).
  CHECK(tbl.find("pad_area").to_string() == "10 mm^2");
  CHECK(tbl.find("pad_area").protection == Protection::NONE);

  auto const overridden =
    fhicl4::parse_document(doc + "\npad_area: 20 mm^2\n", units);
  CHECK(overridden.find("pad_area").to_string() == "20 mm^2");
}

TEST_CASE("Invalid units, incompatible dimensions, zero errors, and ambiguous "
          "unquoted tokens fail eagerly with source line info including in "
          "unused prologs")
{
  auto const units = make_parser_test_units();

  struct BadCase {
    char const* expr;
    char const* detail_substr;
  };
  constexpr BadCase cases[]{
    {"7 qs", "unknown unit 'qs'"},
    {"7qs", "unknown unit 'qs'"},
    {"5 mm + 7 ns", "incompatible dimensions"},
    {"5 mm - 7 ns", "incompatible dimensions"},
    {"5 mm + 3", "incompatible dimensions"},
    {"10 mm^2 + 6.5 nb", "incompatible dimensions"},
    {"5 mm / 0", "division by zero"},
    {"5 mm / (2 s - 2 s)", "division by zero"},
    {"0^-1", "zero raised to negative power"},
    {"(1 mm, 2 mm)", "complex literal components must be unitless"},
    {"(1, 2 ns)", "complex literal components must be unitless"},
    {"0x10eV", "hexadecimal"},
    {"0b101mm", "binary"},
    {"3D", "unknown unit 'D'"},
    {"2026-12-25", "2026-12-25"},
    {"part-name", "syntax error"},
  };

  for (auto const& [expr, substr] : cases) {
    // 1. Document body on line 2.
    std::string const body_doc = std::string{"ok: 5 mm\nbad: "} + expr + "\n";
    CAPTURE(expr, body_doc);
    CHECK_THROWS_MATCHES(
      fhicl4::parse_document(body_doc, units),
      fhicl4::exception,
      diagnostic(error::parse_error, {"-:2:", substr, "near line 2"}));

    // 2. Unused prolog binding on line 3.
    std::string const prolog_doc =
      std::string{"BEGIN_PROLOG\n  ok: 1\n  unused_bad: "} + expr +
      "\nEND_PROLOG\nresult: 5 mm\n";
    CAPTURE(prolog_doc);
    CHECK_THROWS_MATCHES(
      fhicl4::parse_document(prolog_doc, units),
      fhicl4::exception,
      diagnostic(error::parse_error, {"-:3:", substr, "near line 3"}));
  }

  // Quoted legacy strings remain valid strings.
  auto const quoted = ParameterSet::make(
    R"(shape: "3D" date: "2026-12-25" hex_label: "0x10eV")", units);
  CHECK(quoted.get<std::string>("shape") == "3D");
  CHECK(quoted.get<std::string>("date") == "2026-12-25");
  CHECK(quoted.get<std::string>("hex_label") == "0x10eV");
}
