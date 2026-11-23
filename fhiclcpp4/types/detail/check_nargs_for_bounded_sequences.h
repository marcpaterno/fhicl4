#ifndef fhiclcpp4_types_detail_check_nargs_for_bounded_sequences_h
#define fhiclcpp4_types_detail_check_nargs_for_bounded_sequences_h

#include <cstddef>
#include <string>

namespace fhicl4::detail {
  void check_nargs_for_bounded_sequences(std::string const& key,
                                         std::size_t expected,
                                         std::size_t provided);
}

#endif /* fhiclcpp4_types_detail_check_nargs_for_bounded_sequences_h */

// Local variables:
// mode: c++
// End:
