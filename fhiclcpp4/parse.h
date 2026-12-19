#ifndef fhiclcpp4_parse_h
#define fhiclcpp4_parse_h

// ======================================================================
//
// parse
//
// ======================================================================

#include "fhiclcpp4/fwd.h"
#include "fhiclcpp4/lookup_policy.h"

#include <istream>
#include <string>

namespace fhicl4 {

  // Parse one value, leaving the exact suffix (including trivia) in unparsed.
  // On failure, unparsed is the entire input.
  bool parse_value_string(std::string const& s,
                          extended_value& v,
                          std::string& unparsed);

  intermediate_table parse_document(std::string const& filename,
                                    lookup_policy& policy);

  intermediate_table parse_document(std::istream& is,
                                    lookup_policy& policy);

  intermediate_table parse_document(std::string const& s);

} // namespace fhicl4

// ======================================================================

#endif /* fhiclcpp4_parse_h */

// Local Variables:
// mode: c++
// End:
