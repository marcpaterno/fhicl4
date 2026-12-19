#ifndef fhiclcpp4_types_DelegatedParameter_h
#define fhiclcpp4_types_DelegatedParameter_h

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/Comment.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/DelegateBase.h"
#include "fhiclcpp4/types/detail/ParameterArgumentTypes.h"
#include "fhiclcpp4/types/detail/TableMemberRegistry.h"
#include "fhiclcpp4/types/detail/strip_containing_names.h"

namespace fhicl4 {

  //========================================================
  class DelegatedParameter final : public detail::DelegateBase,
                                   private detail::RegisterIfTableMember {
  public:
    explicit DelegatedParameter(Name&& name);
    explicit DelegatedParameter(Name&& name, Comment&& comment);
    template <fhicl4::maybe_use_param F>
    explicit DelegatedParameter(Name&& name, Comment&& comment, F maybeUse);

    // A DelegatedParameter object must be present.  Therefore, it is
    // safe and correct to call 'pset.get' with no default.
    template <typename T>
    auto
    get() const
    {
      auto const trimmed_key = detail::strip_first_containing_name(key());
      return pset_.get<T>(trimmed_key);
    }

  private:
    DelegatedParameter(detail::ConstructionScope&&,
                       Name&& name,
                       Comment&& comment);
    template <fhicl4::maybe_use_param F>
    DelegatedParameter(detail::ConstructionScope&&,
                       Name&& name,
                       Comment&& comment,
                       F& maybeUse);

    void
    do_set_value(fhicl4::ParameterSet const& pset) override
    {
      pset_ = pset;
    };

    fhicl4::ParameterSet pset_{};
  };
}

#endif /* fhiclcpp4_types_DelegatedParameter_h */

// Local variables:
// mode: c++
// End:
