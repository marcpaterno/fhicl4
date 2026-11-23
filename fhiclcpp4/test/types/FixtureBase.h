#ifndef fhiclcpp4_test_types_FixtureBase_h
#define fhiclcpp4_test_types_FixtureBase_h

// ======================================================================
//
// Test struct for BOOST fixture tests
//
// ======================================================================

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/Table.h"

namespace fhiclcpp4_types {

  template <typename Config>
  struct FixtureBase {

    FixtureBase(std::string const& filename)
      : pset{get_pset(filename)}
      , config{pset.get<fhicl4::ParameterSet>("pset"), {}}
    {}

    fhicl4::ParameterSet pset;
    fhicl4::Table<Config> config;

  private:
    fhicl4::ParameterSet
    get_pset(std::string const& filename)
    {
      using namespace fhicl4;
      putenv(const_cast<char*>("FHICL_FILE_PATH=./test:."));
      fhicl4::lookup_policy policy{fhicl4::lookup_policy::mode::all};
      std::string cfg_in(filename);
      return ParameterSet::make(cfg_in, policy);
    }
  };
}

#endif /* fhiclcpp4_test_types_FixtureBase_h */

// Local variables:
// mode: c++
// End:
