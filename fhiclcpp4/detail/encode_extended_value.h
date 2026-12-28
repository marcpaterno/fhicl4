#ifndef FHICLCPP4_DETAIL_ENCODE_EXTENDED_VALUE_H
#define FHICLCPP4_DETAIL_ENCODE_EXTENDED_VALUE_H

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

#endif // FHICLCPP4_DETAIL_ENCODE_EXTENDED_VALUE_H

// Local Variables:
// mode: c++
// End:
