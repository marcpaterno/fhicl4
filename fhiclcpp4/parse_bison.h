#ifndef fhiclcpp4_parse_bison_h
#define fhiclcpp4_parse_bison_h

// ======================================================================
//
// parse_bison — Bison/Flex-based FHiCL parser (parallel to parse.h)
//
// ======================================================================

#include "fhiclcpp4/fwd.h"
#include "fhiclcpp4/lookup_policy.h"

#include <istream>
#include <string>

namespace fhicl4::bison {

  intermediate_table parse_document(std::string const& filename,
                                    lookup_policy& policy);

  intermediate_table parse_document(std::istream& is,
                                    lookup_policy& policy);

  intermediate_table parse_document(std::string const& s);

  bool parse_value_string(std::string const& s,
                          extended_value& result,
                          std::string& unparsed);

} // namespace fhicl4::bison

#endif /* fhiclcpp4_parse_bison_h */
