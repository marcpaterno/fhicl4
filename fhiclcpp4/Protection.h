#ifndef fhiclcpp4_Protection_h
#define fhiclcpp4_Protection_h

#include <string>

namespace fhicl4 {
  enum class Protection : unsigned char { NONE, PROTECT_IGNORE, PROTECT_ERROR };

  std::string to_string(Protection p);
}

#endif /* fhiclcpp4_Protection_h */

// Local Variables:
// mode: c++
// End:
