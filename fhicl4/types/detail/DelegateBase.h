#ifndef FHICL4_TYPES_DETAIL_DELEGATEBASE_H
#define FHICL4_TYPES_DETAIL_DELEGATEBASE_H

#include "fhicl4/types/ConfigPredicate.h"
#include "fhicl4/types/detail/ParameterBase.h"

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

#endif // FHICL4_TYPES_DETAIL_DELEGATEBASE_H

// Local variables:
// mode: c++
// End:
