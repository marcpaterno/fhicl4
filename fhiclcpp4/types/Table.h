#ifndef fhiclcpp4_types_Table_h
#define fhiclcpp4_types_Table_h

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/Comment.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/KeysToIgnore.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/ParameterArgumentTypes.h"
#include "fhiclcpp4/types/detail/ParameterMetadata.h"
#include "fhiclcpp4/types/detail/TableBase.h"
#include "fhiclcpp4/types/detail/TableMemberRegistry.h"
#include "fhiclcpp4/types/detail/ValidateThenSet.h"
#include "fhiclcpp4/types/detail/type_traits_error_msgs.h"
#include "fhiclcpp4/types/detail/validationException.h"

#include <memory>
#include <ostream>
#include <set>
#include <string>

namespace fhicl4 {

  //========================================================
  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  class Table final : public detail::TableBase,
                      private detail::RegisterIfTableMember {
  public:
    //=====================================================
    // User-friendly
    // ... c'tors
    template <typename... TCARGS>
    explicit Table(Name&& name, TCARGS&&... tcargs);
    template <typename... TCARGS>
    explicit Table(Name&& name, Comment&& comment, TCARGS&&... tcargs);
    template <fhicl4::maybe_use_param F, typename... TCARGS>
    explicit Table(Name&& name,
                   Comment&& comment,
                   F maybeUse,
                   TCARGS&&... tcargs);

    Table(ParameterSet const& pset,
          std::set<std::string> const& keysToIgnore = {});

    // ... Accessors
    T const&
    operator()() const
    {
      return *value_;
    }

    ParameterSet const&
    get_PSet() const
    {
      return TableBase::get_pset();
    }

    //=====================================================
    // Expert-only
    using default_type = T;
    using value_type = T;

  private:
    template <typename... TCARGS>
    Table(detail::ConstructionScope&&, Name&&, Comment&&, TCARGS&&...);
    template <fhicl4::maybe_use_param F, typename... TCARGS>
    Table(detail::ConstructionScope&&, F&, Name&&, Comment&&, TCARGS&&...);
    Table(detail::ConstructionScope&&,
          ParameterSet const&,
          std::set<std::string> const&);

    std::shared_ptr<T> value_{std::make_shared<T>()};
  };

  //=====================================================
  // Implementation

  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  template <typename... TCARGS>
  Table<T, KeysToIgnore...>::Table(Name&& name, TCARGS&&... tcargs)
    : Table{std::move(name), Comment(""), std::forward<TCARGS>(tcargs)...}
  {}

  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  template <typename... TCARGS>
  Table<T, KeysToIgnore...>::Table(Name&& name,
                                   Comment&& comment,
                                   TCARGS&&... tcargs)
    : Table{detail::ConstructionScope{},
            std::move(name),
            std::move(comment),
            std::forward<TCARGS>(tcargs)...}
  {}

  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  template <typename... TCARGS>
  Table<T, KeysToIgnore...>::Table(detail::ConstructionScope&&,
                                   Name&& name,
                                   Comment&& comment,
                                   TCARGS&&... tcargs)
    : TableBase{std::move(name),
                std::move(comment),
                par_style::REQUIRED,
                detail::AlwaysUse}
    , RegisterIfTableMember{this}
    , value_{std::make_shared<T>(std::forward<TCARGS>(tcargs)...)}
  {
    finalize_members();
    maybe_implicitly_default();
  }

  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  template <fhicl4::maybe_use_param F, typename... TCARGS>
  Table<T, KeysToIgnore...>::Table(Name&& name,
                                   Comment&& comment,
                                   F maybeUse,
                                   TCARGS&&... tcargs)
    : Table{detail::ConstructionScope{},
            maybeUse,
            std::move(name),
            std::move(comment),
            std::forward<TCARGS>(tcargs)...}
  {}

  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  template <fhicl4::maybe_use_param F, typename... TCARGS>
  Table<T, KeysToIgnore...>::Table(detail::ConstructionScope&&,
                                   F& maybeUse,
                                   Name&& name,
                                   Comment&& comment,
                                   TCARGS&&... tcargs)
    : TableBase{std::move(name),
                std::move(comment),
                par_style::REQUIRED_CONDITIONAL,
                maybeUse}
    , RegisterIfTableMember{this}
    , value_{std::make_shared<T>(std::forward<TCARGS>(tcargs)...)}
  {
    finalize_members();
    maybe_implicitly_default();
  }

  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  Table<T, KeysToIgnore...>::Table(ParameterSet const& pset,
                                   std::set<std::string> const& keysToIgnore)
    : Table{detail::ConstructionScope{}, pset, keysToIgnore}
  {}

  template <table_or_atom_compatible T, keys_to_ignore_provider... KeysToIgnore>
  Table<T, KeysToIgnore...>::Table(detail::ConstructionScope&& scope,
                                   ParameterSet const& pset,
                                   std::set<std::string> const& keysToIgnore)
    : TableBase{Name("<top_level>"),
                Comment(""),
                par_style::REQUIRED,
                detail::AlwaysUse}
    , RegisterIfTableMember{this}
  {
    finalize_members();
    std::set<std::string> result{keysToIgnore};
    detail::concatenate_keys(result, KeysToIgnore{}()...);
    maybe_implicitly_default();
    scope.close_name();
    validate(pset, result);
  }

}

#endif /* fhiclcpp4_types_Table_h */

// Local variables:
// mode: c++
// End:
