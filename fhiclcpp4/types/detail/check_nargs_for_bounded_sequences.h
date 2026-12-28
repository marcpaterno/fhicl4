#ifndef FHICLCPP4_TYPES_DETAIL_CHECK_NARGS_FOR_BOUNDED_SEQUENCES_H
#define FHICLCPP4_TYPES_DETAIL_CHECK_NARGS_FOR_BOUNDED_SEQUENCES_H

#include <cstddef>
#include <string>

namespace fhicl4::detail {
  void check_nargs_for_bounded_sequences(std::string const& key,
                                         std::size_t expected,
                                         std::size_t provided);
}

#endif // FHICLCPP4_TYPES_DETAIL_CHECK_NARGS_FOR_BOUNDED_SEQUENCES_H

// Local variables:
// mode: c++
// End:
