#ifndef FHICL4_DETAIL_ENCODE_EXTENDED_VALUE_H
#define FHICL4_DETAIL_ENCODE_EXTENDED_VALUE_H

// ======================================================================
//
// encode overload for extended_value
//
// ======================================================================

#include "fhicl4/fwd.h"
#include <any>

namespace fhicl4::detail {
  std::any encode(extended_value const& xval);
}

#endif // FHICL4_DETAIL_ENCODE_EXTENDED_VALUE_H

// Local Variables:
// mode: c++
// End:
