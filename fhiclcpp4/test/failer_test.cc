#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/lookup_policy.h"

#include <catch2/catch_test_macros.hpp>

#include <string>

// The fixture must be found and then rejected by the parser. A missing or
// unreadable file reports a different category and fails this test.
TEST_CASE("failer_test/malformed_fixture_is_parse_error")
{
  std::string const in{"test_config_fail.fcl"};
  fhicl4::lookup_policy policy{fhicl4::lookup_policy::mode::all};

  try {
    fhicl4::ParameterSet::make(in, policy);
    FAIL("malformed fixture was accepted");
  }
  catch (fhicl4::exception const& e) {
    CHECK(e.categoryCode() == fhicl4::parse_error);
  }
}
