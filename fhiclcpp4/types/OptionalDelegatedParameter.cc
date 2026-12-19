#include "fhiclcpp4/types/OptionalDelegatedParameter.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"

namespace fhicl4 {

  OptionalDelegatedParameter::OptionalDelegatedParameter(Name&& name)
    : OptionalDelegatedParameter{std::move(name), Comment("")}
  {}

  OptionalDelegatedParameter::OptionalDelegatedParameter(Name&& name,
                                                         Comment&& comment)
    : OptionalDelegatedParameter{detail::ConstructionScope{},
                                 std::move(name),
                                 std::move(comment)}
  {}

  OptionalDelegatedParameter::OptionalDelegatedParameter(
    detail::ConstructionScope&&,
    Name&& name,
    Comment&& comment)
    : DelegateBase{std::move(name),
                   std::move(comment),
                   par_style::OPTIONAL,
                   detail::AlwaysUse}
    , RegisterIfTableMember{this}
  {}

  OptionalDelegatedParameter::OptionalDelegatedParameter(
    Name&& name,
    Comment&& comment,
    std::function<bool()> maybeUse)
    : OptionalDelegatedParameter{detail::ConstructionScope{},
                                 std::move(name),
                                 std::move(comment),
                                 maybeUse}
  {}

  OptionalDelegatedParameter::OptionalDelegatedParameter(
    detail::ConstructionScope&&,
    Name&& name,
    Comment&& comment,
    std::function<bool()>& maybeUse)
    : DelegateBase{std::move(name),
                   std::move(comment),
                   par_style::OPTIONAL_CONDITIONAL,
                   maybeUse}
    , RegisterIfTableMember{this}
  {}
}
