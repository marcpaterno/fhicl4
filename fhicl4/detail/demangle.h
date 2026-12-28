#ifndef FHICL4_DETAIL_DEMANGLE_H
#define FHICL4_DETAIL_DEMANGLE_H

#include <string>

namespace fhicl4::detail {
  std::string demangle_symbol(char const* name);
}

#endif // FHICL4_DETAIL_DEMANGLE_H
