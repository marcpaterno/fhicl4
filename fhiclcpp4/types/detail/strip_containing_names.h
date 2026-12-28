#ifndef FHICLCPP4_TYPES_DETAIL_STRIP_CONTAINING_NAMES_H
#define FHICLCPP4_TYPES_DETAIL_STRIP_CONTAINING_NAMES_H

#include <string>

namespace fhicl4::detail {
  std::string strip_first_containing_name(std::string const& key);
  std::string strip_all_containing_names(std::string const& key);
}

#endif // FHICLCPP4_TYPES_DETAIL_STRIP_CONTAINING_NAMES_H

// Local variables:
// mode: c++
// End:
