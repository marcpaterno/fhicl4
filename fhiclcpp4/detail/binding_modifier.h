#ifndef FHICLCPP4_DETAIL_BINDING_MODIFIER_H
#define FHICLCPP4_DETAIL_BINDING_MODIFIER_H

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

#endif // FHICLCPP4_DETAIL_BINDING_MODIFIER_H

// Local Variables:
// mode: c++
// End:
