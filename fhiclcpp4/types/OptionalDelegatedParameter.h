#ifndef fhiclcpp4_types_OptionalDelegatedParameter_h
#define fhiclcpp4_types_OptionalDelegatedParameter_h

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/types/Comment.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/DelegateBase.h"
#include "fhiclcpp4/types/detail/ParameterArgumentTypes.h"
#include "fhiclcpp4/types/detail/TableMemberRegistry.h"
#include "fhiclcpp4/types/detail/strip_containing_names.h"

#include <functional>
#include <optional>

namespace fhicl4 {

  //========================================================
  class OptionalDelegatedParameter final
    : public detail::DelegateBase,
      private detail::RegisterIfTableMember {
  public:
    explicit OptionalDelegatedParameter(Name&& name);
    explicit OptionalDelegatedParameter(Name&& name, Comment&& comment);
    explicit OptionalDelegatedParameter(Name&& name,
                                        Comment&& comment,
                                        std::function<bool()> maybeUse);
    bool
    hasValue() const
    {
      return pset_ &&
             pset_->has_key(detail::strip_first_containing_name(key()));
    }

    template <typename T>
    std::optional<T>
    get_if_present() const
    {
      if (not pset_) {
        return std::nullopt;
      }

      auto const trimmed_key = detail::strip_first_containing_name(key());
      return pset_->get_if_present<T>(trimmed_key);
    }

    // Obsolete interface
    template <typename T>
    bool
    get_if_present(T& t) const
    {
      if (auto result = get_if_present<T>()) {
        t = *result;
        return true;
      }
      return false;
    }

    // Expert
    struct fhicl_optional_tag {};

  private:
    OptionalDelegatedParameter(detail::ConstructionScope&&,
                               Name&& name,
                               Comment&& comment);
    OptionalDelegatedParameter(detail::ConstructionScope&&,
                               Name&& name,
                               Comment&& comment,
                               std::function<bool()>& maybeUse);

    void
    do_set_value(fhicl4::ParameterSet const& pset) override
    {
      pset_ = std::make_optional(pset);
    };

    std::optional<ParameterSet> pset_{std::nullopt};
  };
}

#endif /* fhiclcpp4_types_OptionalDelegatedParameter_h */

// Local variables:
// mode: c++
// End:
