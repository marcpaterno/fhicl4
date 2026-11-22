#ifndef fhiclcpp_parse_bison_h
#define fhiclcpp_parse_bison_h

// ======================================================================
//
// parse_bison — Bison/Flex-based FHiCL parser (parallel to parse.h)
//
// ======================================================================

#include "cetlib/filepath_maker.h"
#include "fhiclcpp/fwd.h"

#include <istream>
#include <string>

namespace fhicl::bison {

  intermediate_table parse_document(std::string const& filename,
                                    cet::filepath_maker& maker);

  intermediate_table parse_document(std::istream& is,
                                    cet::filepath_maker& maker);

  intermediate_table parse_document(std::string const& s);

  bool parse_value_string(std::string const& s,
                          extended_value& result,
                          std::string& unparsed);

} // namespace fhicl::bison

#endif /* fhiclcpp_parse_bison_h */
