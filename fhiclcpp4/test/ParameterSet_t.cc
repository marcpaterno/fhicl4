
#include "fhiclcpp4/ParameterSet.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

using namespace fhicl4;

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
  std::string s;
  CHECK(pset.get_if_present("e", s));
  CHECK(s == "rain");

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
  unsigned u{};
  CHECK(pset.get_if_present("n", u, hex));
  CHECK(pset.get<unsigned>("n", hex) == u);
  CHECK(pset.get<unsigned>("n", hex) == (((1u) * 16u + 2u) * 16u + 3u));
  CHECK_THROWS_AS(pset.get_if_present("e", u, hex), std::string);
}
