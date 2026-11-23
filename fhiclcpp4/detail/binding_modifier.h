#ifndef fhiclcpp4_detail_binding_modifier_h
#define fhiclcpp4_detail_binding_modifier_h

namespace fhicl4::detail {
  enum class binding_modifier : unsigned char {
    NONE,
    PROTECT_IGNORE,
    PROTECT_ERROR,
#if 0 /* Preparation for issue #7231. */
      INITIAL,
      REPLACE,
      REPLACE_COMPAT,
      ADD_OR_REPLACE_COMPAT
#endif
  };
}

#endif /* fhiclcpp4_detail_binding_modifier_h */

// Local Variables:
// mode: c++
// End:
