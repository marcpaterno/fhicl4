#ifndef fhiclcpp4_types_OptionalAtom_h
#define fhiclcpp4_types_OptionalAtom_h

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/Comment.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/detail/AtomBase.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/ParameterMetadata.h"
#include "fhiclcpp4/types/detail/TableMemberRegistry.h"
#include "fhiclcpp4/types/detail/ostream_helpers.h"
#include "fhiclcpp4/types/detail/type_traits_error_msgs.h"

#include <optional>
#include <sstream>
#include <string>

namespace fhicl4 {

  //========================================================
  template <table_or_atom_compatible T>
  class OptionalAtom final : public detail::AtomBase,
                             private detail::RegisterIfTableMember {
  public:
    //=====================================================
    // User-friendly
    // ... c'tors
    explicit OptionalAtom(Name&& name);
    explicit OptionalAtom(Name&& name, Comment&& comment);
    template <fhicl4::maybe_use_param F>
    explicit OptionalAtom(Name&& name, Comment&& comment, F maybeUse);

    // ... Accessors
    std::optional<T>
    operator()() const
    {
      return value_;
    }

    // Obsolete
    bool
    operator()(T& value) const
    {
      if (hasValue()) {
        value = *value_;
        return true;
      }
      return false;
    }

    bool
    hasValue() const
    {
      return value_.has_value();
    }

    // Expert-only
    struct fhicl_optional_tag {};
    using value_type = T;

    OptionalAtom();

  private:
    OptionalAtom(detail::ConstructionScope&&, Name&& name, Comment&& comment);
    template <fhicl4::maybe_use_param F>
    OptionalAtom(detail::ConstructionScope&&,
                 Name&& name,
                 Comment&& comment,
                 F& maybeUse);

    std::optional<T> value_{};

    std::string get_stringified_value() const override;
    void do_set_value(fhicl4::ParameterSet const&) override;
  };
}

#include "fhiclcpp4/detail/printing_helpers.h"
#include "fhiclcpp4/types/detail/strip_containing_names.h"

namespace fhicl4 {

  template <table_or_atom_compatible T>
  OptionalAtom<T>::OptionalAtom(Name&& name)
    : OptionalAtom{std::move(name), Comment("")}
  {}

  template <table_or_atom_compatible T>
  OptionalAtom<T>::OptionalAtom(Name&& name, Comment&& comment)
    : OptionalAtom{detail::ConstructionScope{},
                   std::move(name),
                   std::move(comment)}
  {}

  template <table_or_atom_compatible T>
  OptionalAtom<T>::OptionalAtom(detail::ConstructionScope&&,
                                Name&& name,
                                Comment&& comment)
    : AtomBase{std::move(name),
               std::move(comment),
               par_style::OPTIONAL,
               detail::AlwaysUse}
    , RegisterIfTableMember{this}
  {}

  template <table_or_atom_compatible T>
  template <maybe_use_param F>
  OptionalAtom<T>::OptionalAtom(Name&& name, Comment&& comment, F maybeUse)
    : OptionalAtom{detail::ConstructionScope{},
                   std::move(name),
                   std::move(comment),
                   maybeUse}
  {}

  template <table_or_atom_compatible T>
  template <fhicl4::maybe_use_param F>
  OptionalAtom<T>::OptionalAtom(detail::ConstructionScope&&,
                                Name&& name,
                                Comment&& comment,
                                F& maybeUse)
    : AtomBase{std::move(name),
               std::move(comment),
               par_style::OPTIONAL_CONDITIONAL,
               maybeUse}
    , RegisterIfTableMember{this}
  {}

  template <table_or_atom_compatible T>
  std::string
  OptionalAtom<T>::get_stringified_value() const
  {
    std::stringstream oss;
    if (value_) {
      using namespace detail::yes_defaults;
      oss << maybe_quotes<T>(*value_);
    } else {
      using namespace detail::no_defaults;
      oss << expected_types<T>();
    }
    return oss.str();
  }

  template <table_or_atom_compatible T>
  void
  OptionalAtom<T>::do_set_value(fhicl4::ParameterSet const& pset)
  {
    auto const trimmed_key = detail::strip_first_containing_name(key());
    if (auto value = pset.get_if_present<T>(trimmed_key)) {
      value_ = *value;
    }
  }
}

#endif /* fhiclcpp4_types_OptionalAtom_h */

// Local variables:
// mode: c++
// End:
