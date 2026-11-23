#include "fhiclcpp4/types/detail/ParameterWalkerImpl.h"

namespace fhicl4::detail {
  // Explicit instantiations to avoid code bloat
  template class ParameterWalkerImpl<tt::const_flavor::require_const>;
  template class ParameterWalkerImpl<tt::const_flavor::require_non_const>;
}
