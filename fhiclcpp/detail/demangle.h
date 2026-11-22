#ifndef fhiclcpp_detail_demangle_h
#define fhiclcpp_detail_demangle_h

#include <string>

namespace fhicl::detail {
  std::string demangle_symbol(char const* name);
}

#endif
