#ifndef FHICLCPP4_TYPES_DETAIL_PW_FWD_H
#define FHICLCPP4_TYPES_DETAIL_PW_FWD_H

namespace tt {
  //=======================================================
  // Enforce (non)const-ness
  //
  enum class const_flavor { require_non_const, require_const };

  template <typename T, const_flavor C>
  struct maybe_const {
    using type = T;
  };

  template <typename T>
  struct maybe_const<T, const_flavor::require_const> {
    using type = std::add_const_t<T>;
  };

  template <typename T, const_flavor C>
  using maybe_const_t = typename maybe_const<T, C>::type;
}

namespace fhicl4::detail {
  template <tt::const_flavor C>
  class ParameterWalkerImpl;
}

#endif // FHICLCPP4_TYPES_DETAIL_PW_FWD_H

// Local variables:
// mode: c++
// End:
