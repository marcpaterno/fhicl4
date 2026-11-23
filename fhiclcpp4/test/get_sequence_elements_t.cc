
#include "fhiclcpp4/ParameterSet.h"
#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace fhicl4;
using namespace std;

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


TEST_CASE_METHOD(SampleConfigFixture, "get_sequence_elements_t/sampleConfig/element_lookup")
{
  CHECK(pset.get<int>("g[0]") == 1);
  CHECK(pset.get<int>("h[0].h1") == 12);
  CHECK(pset.get<int>("m[0]") == -1);
  CHECK(pset.get<int>("vv[0][1]") == 2);

  CHECK(pset.get<std::string>("h[1].h2") == "h2");
}

TEST_CASE_METHOD(SampleConfigFixture, "get_sequence_elements_t/sampleConfig/element_container_lookup")
{
  auto const vec0 = pset.get<std::vector<int>>("vv[0]");
  std::vector const ref0{1, 2, 3};
  CHECK(vec0 == ref0);

  auto vec1 = pset.get<std::vector<int>>("vv[1]");
  std::vector const ref1{2, 3, 4};
  CHECK(vec1 == ref1);
}
