#ifndef fhiclcpp4_detail_encode_extended_value_h
#define fhiclcpp4_detail_encode_extended_value_h

// ======================================================================
//
// encode overload for extended_value
//
// ======================================================================

#include "fhiclcpp4/fwd.h"
#include <any>

namespace fhicl4::detail {
  std::any encode(extended_value const& xval);
}

#endif /* fhiclcpp4_detail_encode_extended_value_h */

// Local Variables:
// mode: c++
// End:
