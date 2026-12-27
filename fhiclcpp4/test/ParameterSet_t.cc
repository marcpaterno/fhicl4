
#include "fhiclcpp4/ParameterSet.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include <cstddef>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

using namespace fhicl4;

// Expected digests were obtained with xxHash 0.8.3 xxh128sum.
TEST_CASE("Empty ParameterSet has the XXH3-128 known-answer ID")
{
  ParameterSet const empty;
  REQUIRE(empty.to_string().empty());
  CHECK(empty.id().to_string() == "99aa06d3014798d86001c324468d497f");
}

namespace {
  struct Bytes {
    std::string value;
  };

  std::ostream&
  operator<<(std::ostream& out, Bytes const& bytes)
  {
    return out.write(bytes.value.data(), bytes.value.size());
  }
}

TEST_CASE("ParameterSet IDs hash every canonical byte")
{
  auto const one = ParameterSet::make("x:1");
  auto const equal = ParameterSet::make("x: 1");
  auto const two = ParameterSet::make("x:2");
  CHECK(one.to_string() == "x:1");
  CHECK(one.id().to_string() == "47d44321650a6adeba99197815235cce");
  CHECK(equal.id() == one.id());
  CHECK(two.id().to_string() == "6055db393875bd7ea452324493af3fc4");
  CHECK(two.id() != one.id());

  ParameterSet first, second;
  first.put("x", Bytes{std::string{"a\0b", 3}});
  second.put("x", Bytes{std::string{"a\0c", 3}});
  REQUIRE(first.to_string() == std::string{"x:a\0b", 5});
  REQUIRE(second.to_string() == std::string{"x:a\0c", 5});
  CHECK(first.id().to_string() == "c3dfa086b7265b2fc8c8959511819d1d");
  CHECK(second.id().to_string() == "6f35e0fd435c103df365a23aa1068016");
  CHECK(first.id() != second.id());
}

TEST_CASE("ParameterSet @nil is distinct from a 9-NUL-byte payload")
{
  ParameterSet nine_nuls;
  nine_nuls.put("x", Bytes{std::string(9, '\0')});
  CHECK(nine_nuls.to_string() == "x:" + std::string(9, '\0'));
  CHECK_THROWS_AS(nine_nuls.get<std::nullptr_t>("x"), fhicl4::exception);

  ParameterSet explicit_nil;
  explicit_nil.put("x");
  auto const parsed_nil = ParameterSet::make("x: @nil");
  CHECK(explicit_nil.to_string() == "x:@nil");
  CHECK(explicit_nil.to_indented_string() == "x: @nil\n");
  CHECK(explicit_nil.id().to_string() == "b55dd7c03e0f35dbc722534384c97f6d");
  CHECK(explicit_nil.id() == parsed_nil.id());
  CHECK(explicit_nil.get<std::nullptr_t>("x") == nullptr);
  CHECK(explicit_nil.is_key_to_atom("x"));
  CHECK_THROWS_AS(explicit_nil.get<std::string>("x"), fhicl4::exception);
  CHECK(explicit_nil.id() != nine_nuls.id());
}

TEST_CASE("String-encoded sequences preserve @nil elements")
{
  auto const pset = ParameterSet::make(
    R"(flat: "[@nil]" nested: "[[@nil]]" quoted: "['@nil']")");
  auto const mismatch = Catch::Matchers::Predicate<fhicl4::exception>(
    [](auto const& e) { return e.categoryCode() == type_mismatch; });

  CHECK(pset.get<std::vector<std::nullptr_t>>("flat") ==
        std::vector<std::nullptr_t>{nullptr});
  CHECK_THROWS_MATCHES(
    pset.get<std::vector<std::string>>("flat"), fhicl4::exception, mismatch);

  CHECK(pset.get<std::vector<std::vector<std::nullptr_t>>>("nested") ==
        std::vector<std::vector<std::nullptr_t>>{{nullptr}});
  CHECK_THROWS_MATCHES(
    pset.get<std::vector<std::vector<std::string>>>("nested"),
    fhicl4::exception,
    mismatch);

  CHECK(pset.get<std::vector<std::string>>("quoted") ==
        std::vector<std::string>{"@nil"});
}

TEST_CASE("ParameterSetID parses ASCII hex and preserves value semantics")
{
  auto const text = std::string{"0123456789abcdef0123456789abcdef"};
  ParameterSetID id{text};
  CHECK(ParameterSetID::max_str_size() == 32);
  CHECK(id.is_valid());
  CHECK(ParameterSetID{"0123456789ABCDEF0123456789ABCDEF"} == id);
  CHECK(ParameterSetID{"0123456789ABCDEF0123456789ABCDEF"}.to_string() == text);
  CHECK(ParameterSetID{id.to_string()} == id);
  std::ostringstream stream;
  stream << id;
  CHECK(stream.str() == text);

  for (auto const& invalid : {std::string(31, '0'),
                              std::string(33, '0'),
                              std::string(40, '0'),
                              std::string(31, '0') + "g",
                              std::string(30, '0') + " 1",
                              std::string(30, '0') + "+1",
                              std::string(31, '0') + "\xff"}) {
    CAPTURE(invalid);
    CHECK_THROWS_AS(ParameterSetID{invalid}, fhicl4::exception);
  }

  ParameterSetID empty;
  ParameterSetID const zero{std::string(32, '0')};
  CHECK_FALSE(empty.is_valid());
  CHECK_FALSE(ParameterSetID{std::string{}}.is_valid());
  CHECK(empty.to_string() == std::string(32, '0'));
  std::ostringstream invalid_stream;
  invalid_stream << empty;
  CHECK(invalid_stream.str() == std::string(32, '0'));
  CHECK(empty == zero);
  CHECK(id != empty);
  CHECK(empty < id);
  CHECK(id > empty);
  CHECK(empty <= zero);
  CHECK(zero >= empty);
  empty.swap(id);
  CHECK(empty.is_valid());
  CHECK_FALSE(id.is_valid());
  empty.invalidate();
  CHECK_FALSE(empty.is_valid());
  CHECK(empty == zero);
}

struct SampleConfigFixture {
  SampleConfigFixture();

  ParameterSet pset;
};

SampleConfigFixture::SampleConfigFixture()
{
  fhicl4::lookup_policy policy{fhicl4::lookup_policy::mode::all};
  std::string cfg_in("Sample.cfg");
  pset = ParameterSet::make(cfg_in, policy);
}


TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/Local")
{
  fhicl4::ParameterSet j;
  j.put("y", -1);
  auto const orig = pset.get<fhicl4::ParameterSet>("j");
  CHECK(j == orig);
  CHECK(orig.get<int>("y") == -1);
  CHECK(pset.get<std::vector<int>>("m")[0] == -1);
  for (auto n : pset.get_names())
    CHECK("x" != n);
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/DeepInjection")
{
  fhicl4::ParameterSet l;
  l.put("zz", -2);
  fhicl4::ParameterSet k;
  k.put("l", l);
  auto const orig = pset.get<fhicl4::ParameterSet>("k");
  CHECK(k == orig);
  CHECK(orig.get<fhicl4::ParameterSet>("l").get<int>("zz") == -2);
  CHECK(orig.get<int>("l.zz") == -2);
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/DoubleStringMismatchDefaulted")
{
  auto const s = pset.get_if_present<std::string>("e");
  REQUIRE(s.has_value());
  CHECK(*s == "rain");

  REQUIRE_THROWS_MATCHES(
    pset.get<double>("e", 2.0),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == type_mismatch; }));
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/DoubleStringMismatchNoDefault")
{
  REQUIRE_THROWS_MATCHES(
    pset.get<double>("e"),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == type_mismatch; }));
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/StringSuccess")
{
  CHECK("rain" == pset.get<std::string>("e"));
}

TEST_CASE("Conversion errors identify the key and requested C++ type")
{
  ParameterSet pset;
  pset.put("server", "localhost");
  REQUIRE_THROWS_MATCHES(
    pset.get<std::vector<int>>("server"),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& error) {
      std::string_view const message{error.what()};
      return error.categoryCode() == type_mismatch &&
             message.contains("server") && message.contains("vector") &&
             message.contains("int");
    }));
}

TEST_CASE("Typed conversion requires a complete value")
{
  auto const pset = ParameterSet::make(
    "number: '42 extra' boolean: 'true false' sequence: '[1] [2]' "
    "with_trivia: '42 # note\n // another note\n ' "
    "hash_at_eof: '42 # note' slash_at_eof: '42 // note'");
  auto const mismatch = Catch::Matchers::Predicate<fhicl4::exception>(
    [](auto const& e) { return e.categoryCode() == type_mismatch; });
  CHECK_THROWS_MATCHES(pset.get<int>("number"), fhicl4::exception, mismatch);
  CHECK_THROWS_MATCHES(pset.get<bool>("boolean"), fhicl4::exception, mismatch);
  CHECK_THROWS_MATCHES(
    pset.get<std::vector<int>>("sequence"), fhicl4::exception, mismatch);
  CHECK_THROWS_MATCHES(
    pset.get<int>("hash_at_eof"), fhicl4::exception, mismatch);
  CHECK_THROWS_MATCHES(
    pset.get<int>("slash_at_eof"), fhicl4::exception, mismatch);
  CHECK(pset.get<int>("with_trivia") == 42);
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/NotFound")
{
  REQUIRE_THROWS_MATCHES(
    pset.get<double>("zz"),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>(
      [](auto const& e) { return e.categoryCode() == cant_find; }));
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/DeepVector")
{
  using vv_t = std::vector<std::vector<uint32_t>>;
  vv_t vv;
  CHECK_NOTHROW(vv = pset.get<vv_t>("vv"));
  CHECK(vv.front().back() == 3u);
  CHECK(vv.back().front() == 2u);
  CHECK(vv.back().back() == 4u);
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/is_key_to")
{
  // p1: {
  //    p2: {
  //       i: 37
  //       js: [3,2,67]
  //       t:{}
  //    }
  // }

  int const i{37};
  std::vector<int> const js{3, 2, 67};
  fhicl4::ParameterSet const t{};
  fhicl4::ParameterSet p;
  p.put("i", i);
  p.put("js", js);
  p.put("t", t);
  fhicl4::ParameterSet ps;
  ps.put("p", p);

  CHECK(ps.is_key_to_atom("p.i"));
  CHECK(ps.is_key_to_sequence("p.js"));
  CHECK(ps.is_key_to_atom("p.js[2]"));
  CHECK(ps.is_key_to_table("p.t"));
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/put")
{
  std::string const sval = "friendly";
  std::string const sval2 = "unfriendly";
  CHECK_NOTHROW(pset.put("putTest", sval));
  CHECK(pset.get<std::string>("putTest") == sval);
  CHECK_THROWS_MATCHES(
    pset.put("putTest", sval2),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& e) {
      return e.categoryCode() == fhicl4::error::cant_insert;
    }));
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/put_or_replace")
{
  std::string const sval = "friendly";
  std::string const sval2 = "superfriendly";
  CHECK_NOTHROW(pset.put_or_replace("putOrReplaceTest", sval));
  CHECK(pset.get<std::string>("putOrReplaceTest") == sval);
  CHECK_NOTHROW(pset.put_or_replace("putOrReplaceTest", sval2));
  CHECK(pset.get<std::string>("putOrReplaceTest") == sval2);
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/put_or_replace_compatible_nil")
{
  std::string const sval = "friendly";
  std::vector<int> vval{1, 2, 3, 5, 7, 11, 13};
  fhicl4::ParameterSet psval;
  psval.put("junk", 3);
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", sval));
  CHECK(pset.get<std::string>("putOrReplaceCompatibleTest") == sval);
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", vval.front()));
  CHECK(pset.get<int>("putOrReplaceCompatibleTest") == vval.front());
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", vval));
  CHECK(pset.get<decltype(vval)>("putOrReplaceCompatibleTest") == vval);
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", psval));
  CHECK(pset.get<decltype(psval)>("putOrReplaceCompatibleTest") == psval);
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/put_or_replace_compatible_atom")
{
  std::string const sval = "friendly";
  std::string const sval2 = "superfriendly";
  std::vector<int> vval{1, 2, 3, 5, 7, 11, 13};
  fhicl4::ParameterSet psval;
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", sval));
  CHECK(pset.get<std::string>("putOrReplaceCompatibleTest") == sval);
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", sval2));
  CHECK(pset.get<std::string>("putOrReplaceCompatibleTest") == sval2);
  CHECK_THROWS_MATCHES(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", vval),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& e) {
      return e.categoryCode() == fhicl4::error::cant_insert;
    }));
  CHECK_THROWS_MATCHES(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", psval),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& e) {
      return e.categoryCode() == fhicl4::error::cant_insert;
    }));
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", vval.front()));
  CHECK(pset.get<int>("putOrReplaceCompatibleTest") == vval.front());
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/put_or_replace_compatible_sequence")
{
  std::string const sval = "friendly";
  std::vector<int> vval{1, 2, 3, 5, 7, 11, 13};
  std::vector<int> vval2{4, 6, 8, 9, 10, 12, 14};
  fhicl4::ParameterSet psval;
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", vval));
  CHECK(pset.get<decltype(vval)>("putOrReplaceCompatibleTest") == vval);
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", vval2));
  CHECK(pset.get<decltype(vval)>("putOrReplaceCompatibleTest") == vval2);
  CHECK_THROWS_MATCHES(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", sval),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& e) {
      return e.categoryCode() == fhicl4::error::cant_insert;
    }));
  CHECK_THROWS_MATCHES(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", psval),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& e) {
      return e.categoryCode() == fhicl4::error::cant_insert;
    }));
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/put_or_replace_compatible_table")
{
  std::string const sval = "friendly";
  std::vector<int> vval{1, 2, 3, 5, 7, 11, 13};
  fhicl4::ParameterSet psval, psval2;
  psval.put("junk", 3);
  psval.put("ethel", 3);
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", psval));
  CHECK(pset.get<decltype(psval)>("putOrReplaceCompatibleTest") == psval);
  CHECK_NOTHROW(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", psval2));
  CHECK(pset.get<decltype(psval)>("putOrReplaceCompatibleTest") == psval2);
  CHECK_THROWS_MATCHES(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", sval),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& e) {
      return e.categoryCode() == fhicl4::error::cant_insert;
    }));
  CHECK_THROWS_MATCHES(
    pset.put_or_replace_compatible("putOrReplaceCompatibleTest", vval),
    fhicl4::exception,
    Catch::Matchers::Predicate<fhicl4::exception>([](auto const& e) {
      return e.categoryCode() == fhicl4::error::cant_insert;
    }));
  CHECK_NOTHROW(
    pset.put_or_replace("putOrReplaceCompatibleTest")); // Nil.
}

unsigned
ctox(char c)
{
  switch (c) {
  case '0':
  case '1':
  case '2':
  case '3':
  case '4':
  case '5':
  case '6':
  case '7':
  case '8':
  case '9':
    return c - '0';
  case 'a':
  case 'b':
  case 'c':
  case 'd':
  case 'e':
  case 'f':
    return 10 + c - 'a';
  case 'A':
  case 'B':
  case 'C':
  case 'D':
  case 'E':
  case 'F':
    return 10 + c - 'A';
  default:
    throw std::string("ctox(): invalid hex character");
  }
}

unsigned
hex(std::string const& from)
{
  if (from.size() < 3 || from[0] != '0' || (from[1] != 'x' && from[1] != 'X'))
    throw std::string("hex(): invalid argument");

  unsigned result = 0u;
  for (std::string::const_iterator it = from.begin() + 2, e = from.end();
       it != e;
       ++it)
    result = 16u * result + ctox(*it);
  return result;
}

TEST_CASE_METHOD(SampleConfigFixture, "ParameterSet_t/sampleConfig/Custom")
{
  CHECK(pset.get<std::string>("n") == "0x123");
  auto const u = pset.get_if_present<unsigned>("n", hex);
  REQUIRE(u.has_value());
  CHECK(pset.get<unsigned>("n", hex) == *u);
  CHECK(pset.get<unsigned>("n", hex) == (((1u) * 16u + 2u) * 16u + 3u));
  CHECK_FALSE(pset.get_if_present<unsigned>("missing_key", hex).has_value());
  CHECK_THROWS_AS(pset.get_if_present<unsigned>("e", hex), std::string);
}
