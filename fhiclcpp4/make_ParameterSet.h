#ifndef fhiclcpp4_make_ParameterSet_h
#define fhiclcpp4_make_ParameterSet_h

// ======================================================================
//
// make_ParameterSet - alternate representations -> ParameterSet
//
// ======================================================================

#include "fhiclcpp4/fwd.h"
#include "fhiclcpp4/lookup_policy.h"

#include <string>

// ----------------------------------------------------------------------

namespace fhicl4 {

  [[deprecated("Please use the ParameterSet::make(intermediate_table const&) "
               "function instead.")]] void
  make_ParameterSet(intermediate_table const& tbl, ParameterSet& ps);

  [[deprecated("Please use the ParameterSet::make(extended_value const&) "
               "function instead.")]] void
  make_ParameterSet(extended_value const& xval, ParameterSet& ps);

  [[deprecated("Please use the ParameterSet::make(std::string const&) "
               "function instead.")]] void
  make_ParameterSet(std::string const& str, ParameterSet& ps);

  [[deprecated("Please use the ParameterSet::make(std::string const& filename, "
               "fhicl4::lookup_policy&) function instead.")]] void
  make_ParameterSet(std::string const& filename,
                    lookup_policy& policy,
                    ParameterSet& ps);

} // fhicl

// ======================================================================

#endif /* fhiclcpp4_make_ParameterSet_h */

// Local Variables:
// mode: c++
// End:
