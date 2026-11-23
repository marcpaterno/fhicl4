// ======================================================================
//
// make_ParameterSet - intermediate_table -> ParameterSet
//
// ======================================================================

#include "fhiclcpp4/make_ParameterSet.h"

#include "fhiclcpp4/ParameterSet.h"

using namespace fhicl4;

// ----------------------------------------------------------------------

void
fhicl4::make_ParameterSet(intermediate_table const& tbl, ParameterSet& ps)
{
  ps = ParameterSet::make(tbl);
}

// ----------------------------------------------------------------------

void
fhicl4::make_ParameterSet(extended_value const& xval, ParameterSet& ps)
{
  ps = ParameterSet::make(xval);
}

// ----------------------------------------------------------------------

void
fhicl4::make_ParameterSet(std::string const& str, ParameterSet& ps)
{
  ps = ParameterSet::make(str);
}

// ----------------------------------------------------------------------

void
fhicl4::make_ParameterSet(std::string const& filename,
                          lookup_policy& policy,
                          ParameterSet& ps)
{
  ps = ParameterSet::make(filename, policy);
}

// ======================================================================
