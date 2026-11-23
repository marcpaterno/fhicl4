#ifndef fhiclcpp4_types_detail_DelegateBase_h
#define fhiclcpp4_types_detail_DelegateBase_h

#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"

namespace fhicl4::detail {
  class DelegateBase : public ParameterBase {
  public:
    template <fhicl4::maybe_use_param F>
    DelegateBase(Name const& name,
                 Comment const& comment,
                 par_style const vt,
                 F maybeUse)
      : ParameterBase{name, comment, vt, par_type::DELEGATE, maybeUse}
    {}
    struct fhicl_delegate_tag {};
  };
}

#endif /* fhiclcpp4_types_detail_DelegateBase_h */

// Local variables:
// mode: c++
// End:
