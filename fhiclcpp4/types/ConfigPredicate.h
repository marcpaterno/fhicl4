#ifndef FHICLCPP4_TYPES_CONFIGPREDICATE_H
#define FHICLCPP4_TYPES_CONFIGPREDICATE_H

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

#endif // FHICLCPP4_TYPES_CONFIGPREDICATE_H

// Local variables:
// mode: c++
// End:
