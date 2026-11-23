#ifndef fhiclcpp4_types_ConfigPredicate_h
#define fhiclcpp4_types_ConfigPredicate_h

#include <functional>

namespace fhicl4 {

  namespace detail {
    inline auto AlwaysUse = []() { return true; };
  }

  template <typename T>
  using NullaryConfigPredicate_t = bool (T::*)() const;

  template <typename T>
  auto
  use_if(T const* p, NullaryConfigPredicate_t<T> f)
  {
    return [p, f]() { return (p->*f)(); };
  }

  template <typename T>
  auto
  use_unless(T const* p, NullaryConfigPredicate_t<T> f)
  {
    return [p, f]() { return !(p->*f)(); };
  }
}

#endif /* fhiclcpp4_types_ConfigPredicate_h */

// Local variables:
// mode: c++
// End:
