#ifndef FHICL4_PROTECTION_H
#define FHICL4_PROTECTION_H

#include <string>

namespace fhicl4 {
  enum class Protection : unsigned char { NONE, PROTECT_IGNORE, PROTECT_ERROR };

  std::string to_string(Protection p);
}

#endif // FHICL4_PROTECTION_H

// Local Variables:
// mode: c++
// End:
