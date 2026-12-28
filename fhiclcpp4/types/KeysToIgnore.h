#ifndef FHICLCPP4_TYPES_KEYSTOIGNORE_H
#define FHICLCPP4_TYPES_KEYSTOIGNORE_H

#include "fhiclcpp4/type_traits.h"

#include <set>
#include <string>
#include <type_traits>

namespace fhicl4 {
  namespace detail {

    inline std::set<std::string>&
    concatenate_keys(std::set<std::string>& keys)
    {
      return keys;
    }

    template <typename H, typename... T>
    std::set<std::string>&
    concatenate_keys(std::set<std::string>& keys, H const& h, T const&... t)
    {
      keys.insert(begin(h), end(h));
      return concatenate_keys(keys, t...);
    }

  } // detail

  template <keys_to_ignore_provider... T>
  struct KeysToIgnore {
    std::set<std::string>
    operator()()
    {
      std::set<std::string> result;
      return detail::concatenate_keys(result, T{}()...);
    }
  };

}

#endif // FHICLCPP4_TYPES_KEYSTOIGNORE_H

// Local variables:
// mode: c++
// End:
