// ======================================================================
//
// test ParameterSet values
//
// ======================================================================

#include "fhiclcpp4/ParameterSet.h"
#include <catch2/catch_test_macros.hpp>
#include <complex>
#include <limits>
#include <string>
#include <vector>

using namespace fhicl4;
using namespace std;

using uint = unsigned int;

using dbl = double;
using ldbl = long double;

using cdbl = complex<dbl>;
using cldbl = complex<ldbl>;

using uvec = vector<uint>;


TEST_CASE("values_test/values_test/bool_values") // test atoms "true" and "false"
{
  {
    ParameterSet pset;
    pset.put<string>("b11", "true");
    CHECK(pset.is_key_to_atom("b11"));
    CHECK(!pset.is_key_to_sequence("b11"));
    CHECK(!pset.is_key_to_table("b11"));
    CHECK(pset.to_string() == "b11:\"true\"");
    CHECK(pset.get<bool>("b11"));
    pset.put<string>("b13", "\"false\"");
    CHECK(pset.to_string() == "b11:\"true\" b13:\"false\"");
    CHECK(!pset.get<bool>("b13"));
  }

  {
    ParameterSet pset;
    pset.put<bool>("b21", true);
    CHECK(pset.get<string>("b21") == "true");
    CHECK(pset.to_string() == "b21:true");
    CHECK(pset.get<bool>("b21"));
    pset.put<bool>("b24", false);
    CHECK(pset.get<string>("b24") == "false");
    CHECK(pset.to_string() == "b21:true b24:false");
    CHECK(!pset.get<bool>("b24"));
  }

  {
    ParameterSet pset;
    pset.put<string>("b31", "tru");
    CHECK(pset.to_string() == "b31:\"tru\"");
    CHECK_THROWS_AS(pset.get<bool>("b31"), fhicl4::exception);
  }
}

TEST_CASE("values_test/values_test/nil_value") // test atom "nil"
{
  using nil_t = std::nullptr_t;

  ParameterSet pset;
  CHECK(pset.is_empty());
  CHECK(pset.to_string() == "");

  pset.put("n11", nil_t{});
  CHECK(pset.get<nil_t>("n11") == nil_t{});
  CHECK(pset.to_string() == "n11:@nil");
  CHECK_THROWS_AS(pset.get<bool>("n11"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<uint>("n11"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<int>("n11"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<double>("n11"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<string>("n11"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<uvec>("n11"), fhicl4::exception);
  CHECK_THROWS_AS(pset.get<ParameterSet>("n11"), fhicl4::exception);

  pset.put<string>("n21", "nil");
  CHECK_THROWS_AS(pset.get<nil_t>("n21"), fhicl4::exception);
  CHECK(pset.to_string() == "n11:@nil n21:\"nil\"");

  pset.put<string>("n31", "NIL");
  CHECK(pset.to_string() == "n11:@nil n21:\"nil\" n31:\"NIL\"");
  CHECK_THROWS_AS(pset.get<nil_t>("n31"), fhicl4::exception);

  auto const pset2 = ParameterSet::make(pset.to_string());
  CHECK(pset.to_string() == pset2.to_string());

  auto const pset3 = ParameterSet::make("n11:@nil n21:nil n31:\"@nil\"");
  CHECK(pset3.to_string() == "n11:@nil n21:\"nil\" n31:\"@nil\"");
  CHECK_THROWS_AS(pset3.get<string>("n11"), fhicl4::exception);
  CHECK(pset3.get<string>("n21") == "nil");
  CHECK(pset3.get<string>("n31") == "@nil");
}

TEST_CASE("values_test/values_test/string_values") // test string atoms
{
  ParameterSet pset;
  CHECK(pset.is_empty());

  pset.put<string>("n11", "");
  CHECK(pset.get<string>("n11") == "");
  CHECK(pset.to_string() == "n11:\"\"");
  pset.put<string>("n13", "a");
  CHECK(pset.get<string>("n13") == "a");
  CHECK(pset.to_string() == "n11:\"\" n13:\"a\"");
  pset.put<string>("n15", "\"a\"");
  CHECK(pset.get<string>("n15") == "a");
  CHECK(pset.to_string() == "n11:\"\" n13:\"a\" n15:\"a\"");
  pset.put<string>("n17", "'a b'");
  CHECK(pset.get<string>("n17") == "a b");
  CHECK(pset.to_string() == "n11:\"\" n13:\"a\" n15:\"a\" n17:\"a b\"");
}

TEST_CASE("values_test/values_test/unsigned_values") // test unsigned integral atoms
{
  {
    ParameterSet pset;
    pset.put<uint>("u11", 0u);
    CHECK(pset.get<string>("u11") == "0");
    CHECK(pset.to_string() == "u11:0");
    CHECK(pset.get<uint>("u11") == 0u);
  }

  {
    ParameterSet pset;
    pset.put<string>("u21", "000");
    CHECK(pset.to_string() == "u21:\"000\"");
    uint u21 = pset.get<uint>("u21");
    CHECK(u21 == 0u);
    pset.put<uint>("u23", u21);
    CHECK(pset.get<string>("u23") == "0");
    CHECK(pset.to_string() == "u21:\"000\" u23:0");
  }

  {
    ParameterSet pset;
    pset.put<string>("u31", "1.2e+1");
    CHECK(pset.to_string() == "u31:\"1.2e+1\"");
    CHECK(pset.get<uint>("u31") == 12u);
  }

  {
    ParameterSet pset;
    pset.put<unsigned long>("u41", 123456ul);
    CHECK(pset.get<string>("u41") == "123456");
    CHECK(pset.to_string() == "u41:123456");
    CHECK(pset.get<unsigned long>("u41") == 123456ul);
    pset.put<unsigned long>("u44", 1234567ul);
    CHECK(pset.get<string>("u44") == "1.234567e+6");
    CHECK(pset.to_string() == "u41:123456 u44:1.234567e+6");
    CHECK(pset.get<unsigned long>("u44") == 1234567ul);
  }
}

TEST_CASE("values_test/values_test/int_values") // test signed integral atoms
{
  {
    ParameterSet pset;
    pset.put<int>("i1", 0);
    CHECK(pset.get<string>("i1") == "0");
    CHECK(pset.to_string() == "i1:0");
    CHECK(pset.get<int>("i1") == 0);
  }

  {
    ParameterSet pset;
    pset.put<string>("i21", "000");
    CHECK(pset.to_string() == "i21:\"000\"");
    int i21 = pset.get<int>("i21");
    CHECK(i21 == 0);
    pset.put<int>("i23", i21);
    CHECK(pset.get<string>("i23") == "0");
    CHECK(pset.to_string() == "i21:\"000\" i23:0");
  }

  {
    ParameterSet pset;
    pset.put<string>("i31", "-1.2e+1");
    CHECK(pset.to_string() == "i31:\"-1.2e+1\"");
    CHECK(pset.get<int>("i31") == -12);
  }

  {
    ParameterSet pset;
    pset.put<long>("i41", 123456);
    CHECK(pset.get<string>("i41") == "123456");
    CHECK(pset.to_string() == "i41:123456");
    CHECK(pset.get<long>("i41") == 123456);
    pset.put<long>("i44", 1234567);
    CHECK(pset.get<string>("i44") == "1.234567e+6");
    CHECK(pset.to_string() == "i41:123456 i44:1.234567e+6");
    CHECK(pset.get<long>("i44") == 1234567);
  }

  {
    ParameterSet pset;
    pset.put<long>("i51", -123456);
    CHECK(pset.get<string>("i51") == "-123456");
    CHECK(pset.to_string() == "i51:-123456");
    CHECK(pset.get<long>("i51") == -123456);
    pset.put<long>("i54", -1234567);
    CHECK(pset.get<string>("i54") == "-1.234567e+6");
    CHECK(pset.to_string() == "i51:-123456 i54:-1.234567e+6");
    CHECK(pset.get<long>("i54") == -1234567);
  }
}

TEST_CASE("values_test/values_test/float_values") // test floating-point atoms
{
  {
    ParameterSet pset;
    pset.put<dbl>("f11", 0.0);
    CHECK(pset.get<string>("f11") == "0");
    CHECK(pset.to_string() == "f11:0");
    CHECK(pset.get<dbl>("f11") == 0.0);
    CHECK(pset.get<int>("f11") == 0);
    CHECK(pset.get<uint>("f11") == 0u);
    pset.put<dbl>("f14", 12.0);
    CHECK(pset.get<string>("f14") == "12");
    CHECK(pset.to_string() == "f11:0 f14:12");
    CHECK(pset.get<dbl>("f14") == 12.0);
    CHECK(pset.get<int>("f14") == 12);
    CHECK(pset.get<uint>("f14") == 12u);
    pset.put<dbl>("f17", 12.3e1);
    CHECK(pset.get<string>("f17") == "123");
    CHECK(pset.to_string() == "f11:0 f14:12 f17:123");
    CHECK(pset.get<dbl>("f17") == 123.0);
    CHECK(pset.get<int>("f17") == 123);
    CHECK(pset.get<uint>("f17") == 123u);
  }

  {
    ParameterSet pset;
    pset.put<dbl>("f21", 12.3456e4);
    CHECK(pset.get<string>("f21") == "123456");
    CHECK(pset.to_string() == "f21:123456");
    CHECK(pset.get<dbl>("f21") == 123456.0);
    CHECK(pset.get<int>("f21") == 123456);
    CHECK(pset.get<uint>("f21") == 123456u);
    pset.put<dbl>("f24", 12.34567e5);
    CHECK(pset.get<string>("f24") == "1.234567e+6");
    CHECK(pset.to_string() == "f21:123456 f24:1.234567e+6");
    CHECK(pset.get<dbl>("f24") == 1234567.0);
    CHECK(pset.get<int>("f24") == 1234567L);
    CHECK(pset.get<uint>("f24") == 1234567uL);
    pset.put<dbl>("f27", 3.5);
    CHECK(pset.get<string>("f27") == "3.5");
    CHECK(pset.to_string() == "f21:123456 f24:1.234567e+6 f27:3.5");
    CHECK(pset.get<dbl>("f27") == 3.5);
    CHECK_THROWS_AS(pset.get<int>("f27"), fhicl4::exception);
    CHECK_THROWS_AS(pset.get<uint>("f27"), fhicl4::exception);
  }

  {
    ParameterSet pset;
    pset.put<dbl>("f31", -12.3456e4);
    CHECK(pset.get<string>("f31") == "-123456");
    CHECK(pset.to_string() == "f31:-123456");
    CHECK(pset.get<dbl>("f31") == -123456.0);
    pset.put<dbl>("f34", -12.34567e5);
    CHECK(pset.get<string>("f34") == "-1.234567e+6");
    CHECK(pset.to_string() == "f31:-123456 f34:-1.234567e+6");
    CHECK(pset.get<dbl>("f34") == -1234567.0);
    pset.put<dbl>("f37", -12.34567e-5);
  }

  {
    ParameterSet pset;
    pset.put<dbl>("f41", numeric_limits<dbl>::infinity());
    CHECK(pset.get<string>("f41") == "+infinity");
    CHECK(pset.to_string() == "f41:+infinity");
    CHECK(pset.get<dbl>("f41") == numeric_limits<dbl>::infinity());
    pset.put<dbl>("f44", -numeric_limits<dbl>::infinity());
    CHECK(pset.get<string>("f44") == "-infinity");
    CHECK(pset.to_string() == "f41:+infinity f44:-infinity");
    CHECK(pset.get<dbl>("f44") == -numeric_limits<dbl>::infinity());
  }
}

TEST_CASE("values_test/values_test/complex_values") // test complex atoms
{
  {
    ParameterSet pset;
    pset.put<cldbl>("f11", cldbl());
    CHECK(pset.get<string>("f11") == "(0,0)");
    CHECK(pset.to_string() == "f11:(0,0)");
    CHECK(pset.get<cldbl>("f11") == cldbl(0.0L, 0.0L));
    pset.put<cdbl>("f14", cdbl());
    CHECK(pset.get<string>("f14") == "(0,0)");
    CHECK(pset.to_string() == "f11:(0,0) f14:(0,0)");
    CHECK(pset.get<cdbl>("f14") == cdbl(0.0, 0.0));
  }

  {
    ParameterSet pset;
    pset.put<cldbl>("f21", cldbl(1, 2));
    CHECK(pset.to_string() == "f21:(1,2)");
    CHECK(pset.get<cldbl>("f21") == cldbl(1.0L, 2.0L));
    CHECK(pset.get<cdbl>("f21") == cdbl(1.0, 2.0));
    pset.put<string>("f24", "(3.25 , 4.75 )");
    CHECK(pset.get<cldbl>("f24") == cldbl(3.25L, 4.75L));
    CHECK(pset.get<cdbl>("f24") == cdbl(3.25, 4.75));
  }
}

TEST_CASE("values_test/values_test/sequence_values") // test sequences
{
  ParameterSet pset;
  uvec uv;

  pset.put<string>("f11", "[]");
  CHECK(pset.get<string>("f11") == "[]");
  CHECK(pset.to_string() == "f11:\"[]\"");
  CHECK(pset.get<uvec>("f11").empty());
  CHECK(pset.get<uvec>("f11") == uvec());
  CHECK(pset.get<uvec>("f11") == uv);
  pset.put<uvec>("f16", uv);
  // CHECK( pset.get<string>("f16", "NO") ==  "NO" );
  CHECK(pset.to_string() == "f11:\"[]\" f16:[]");
  CHECK(pset.get<uvec>("f16") == uv);

  uv.push_back(1);
  pset.put<string>("f21", "[1]");
  CHECK(pset.get<string>("f21") == "[1]");
  CHECK(pset.to_string() == "f11:\"[]\" f16:[] f21:\"[1]\"");
  CHECK(pset.get<uvec>("f21").size() == 1u);
  CHECK(pset.get<uvec>("f21") == uv);
  pset.put<uvec>("f25", uv);
  // CHECK( pset.get<string>("f25", "NO") ==  "NO" );
  CHECK(pset.to_string() == "f11:\"[]\" f16:[] f21:\"[1]\" f25:[1]");
  CHECK(pset.get<uvec>("f25").size() == 1u);
  CHECK(pset.get<uvec>("f25") == uv);

  uv.push_back(2);
  pset.put<string>("f31", "[1,2]");
  CHECK(pset.get<string>("f31") == "[1,2]");
  CHECK(pset.get<uvec>("f31").size() == 2u);
  CHECK(pset.get<uvec>("f31") == uv);
  uv.push_back(3);
  pset.put<uvec>("f34", uv);
  CHECK(pset.to_string() ==
             "f11:\"[]\" f16:[] f21:\"[1]\" f25:[1] f31:\"[1,2]\" f34:[1,2,3]");
  // CHECK( pset.get<string>("f34", "NO") ==  "NO" );
  CHECK(pset.get<uvec>("f34").size() == 3u);
  CHECK(pset.get<uvec>("f34") == uv);

  uv.push_back(4);
  pset.put<string>("f41", "[1,2,3,4]");
  CHECK(pset.get<string>("f41") == "[1,2,3,4]");
  CHECK(pset.get<uvec>("f41").size() == 4u);
  CHECK(pset.get<uvec>("f41") == uv);
  uv.push_back(5);
  pset.put<uvec>("f43", uv);
  CHECK(pset.is_key_to_sequence("f43"));
  CHECK(!pset.is_key_to_table("f43"));
  CHECK(!pset.is_key_to_atom("f43"));
  // CHECK( pset.get<string>("f43", "NO") ==  "NO" );
  CHECK(pset.get<uvec>("f43").size() == 5u);
  CHECK(pset.get<uvec>("f43") == uv);
}

TEST_CASE("values_test/values_test/table_values") // test tables
{
  ParameterSet p0;
  CHECK(p0.to_string() == "");
  CHECK_THROWS_AS(p0.get<string>("a"), fhicl4::exception);

  ParameterSet p1;
  p1.put<string>("b", "B");
  p1.put<string>("a", "A");
  CHECK(p1.get<string>("a") == "A");
  CHECK(p1.get<string>("b") == "B");
  CHECK(p1.to_string() == "a:\"A\" b:\"B\"");

  ParameterSet p2;
  p2.put<string>("y", "Y");
  p2.put<string>("z", "Z");
  p2.put<string>("x", "X");
  CHECK(p2.get<string>("x") == "X");
  CHECK(p2.get<string>("y") == "Y");
  CHECK(p2.get<string>("z") == "Z");
  CHECK(p2.to_string() == "x:\"X\" y:\"Y\" z:\"Z\"");

  ParameterSet p3;
  p3.put<ParameterSet>("p2", p2);
  p3.put<ParameterSet>("p1", p1);
  CHECK(p3.is_key_to_table("p2"));
  CHECK(!p3.is_key_to_sequence("p2"));
  CHECK(!p3.is_key_to_atom("p2"));
  CHECK(p3.get<ParameterSet>("p1").get<string>("a") == "A");
  CHECK(p3.get<ParameterSet>("p1").get<string>("b") == "B");
  CHECK(p3.get<ParameterSet>("p2").get<string>("x") == "X");
  CHECK(p3.get<ParameterSet>("p2").get<string>("y") == "Y");
  CHECK(p3.get<ParameterSet>("p2").get<string>("z") == "Z");
  CHECK(p3.to_string() ==
             "p1:{a:\"A\" b:\"B\"} p2:{x:\"X\" y:\"Y\" z:\"Z\"}");
}
