#include "fhiclcpp4/types/DelegatedParameter.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"

namespace fhicl4 {

  DelegatedParameter::DelegatedParameter(Name&& name)
    : DelegatedParameter{std::move(name), Comment("")}
  {}

  DelegatedParameter::DelegatedParameter(Name&& name, Comment&& comment)
    : DelegatedParameter{detail::ConstructionScope{},
                         std::move(name),
                         std::move(comment)}
  {}

  DelegatedParameter::DelegatedParameter(detail::ConstructionScope&&,
                                         Name&& name,
                                         Comment&& comment)
    : DelegateBase{std::move(name),
                   std::move(comment),
                   par_style::REQUIRED,
                   detail::AlwaysUse}
    , RegisterIfTableMember{this}
  {}

  template <fhicl4::maybe_use_param F>
  DelegatedParameter::DelegatedParameter(Name&& name,
                                         Comment&& comment,
                                         F maybeUse)
    : DelegatedParameter{detail::ConstructionScope{},
                         std::move(name),
                         std::move(comment),
                         maybeUse}
  {}

  template <fhicl4::maybe_use_param F>
  DelegatedParameter::DelegatedParameter(detail::ConstructionScope&&,
                                         Name&& name,
                                         Comment&& comment,
                                         F& maybeUse)
    : DelegateBase{std::move(name),
                   std::move(comment),
                   par_style::REQUIRED_CONDITIONAL,
                   maybeUse}
    , RegisterIfTableMember{this}
  {}
}
