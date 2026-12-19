#ifndef fhiclcpp4_types_OptionalSequence_h
#define fhiclcpp4_types_OptionalSequence_h

#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/ParameterArgumentTypes.h"
#include "fhiclcpp4/types/detail/ParameterMetadata.h"
#include "fhiclcpp4/types/detail/ParameterWalker.h"
#include "fhiclcpp4/types/detail/SequenceBase.h"
#include "fhiclcpp4/types/detail/TableMemberRegistry.h"
#include "fhiclcpp4/types/detail/check_nargs_for_bounded_sequences.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <string>
#include <type_traits>
#include <variant>

namespace fhicl4 {

  class ParameterSet;

  //==================================================================
  // e.g. OptionalSequence<int,4> ====> std::array<int,4>
  //
  template <sequence_compatible T, std::size_t N = -1ull>
  class OptionalSequence final : public detail::SequenceBase,
                                 private detail::RegisterIfTableMember {
  public:
    using ftype = std::array<std::shared_ptr<tt::fhicl_type<T>>, N>;
    using value_type = std::array<tt::return_type<T>, N>;

    explicit OptionalSequence(Name&& name);
    explicit OptionalSequence(Name&& name, Comment&& comment);
    template <fhicl4::maybe_use_param F>
    explicit OptionalSequence(Name&& name, Comment&& comment, F maybeUse);

    std::optional<value_type>
    operator()() const
    {
      if (!has_value_)
        return std::nullopt;

      if (auto value = std::get_if<value_type>(&value_)) {
        return std::make_optional(*value); // Do not move!
      }

      value_type result = {{tt::return_type<T>()}};
      std::ranges::transform(std::get<ftype>(value_),
                             result.begin(),
                             [](auto const& elem) { return (*elem)(); });
      return std::make_optional(std::move(result));
    }

    // Obsolete interface
    bool
    operator()(value_type& t) const
    {
      auto const result = operator()();
      if (result) {
        t = *result;
      }
      return result.has_value();
    }

    bool
    hasValue() const noexcept
    {
      return has_value_;
    }

    // Expert
    struct fhicl_optional_tag {};

  private:
    OptionalSequence(detail::ConstructionScope&&,
                     Name&& name,
                     Comment&& comment);
    template <fhicl4::maybe_use_param F>
    OptionalSequence(detail::ConstructionScope&&,
                     Name&& name,
                     Comment&& comment,
                     F& maybeUse);

    std::variant<ftype, value_type> value_;
    bool has_value_{false};

    std::size_t
    get_size() const noexcept override
    {
      if (auto value = std::get_if<value_type>(&value_)) {
        return value->size();
      }
      return std::get<ftype>(value_).size();
    }

    void
    do_prepare_elements_for_validation(std::size_t const n) override
    {
      detail::check_nargs_for_bounded_sequences(key(), get_size(), n);
    }

    void
    do_walk_elements(detail::ParameterWalker& pw) override
    {
      // We only enter here if we do not have a preset value.
      for (auto& element : std::get<ftype>(value_)) {
        pw.walk_over(*element);
      }
    }

    void
    do_walk_elements(detail::ConstParameterWalker& pw) const override
    {
      // We only enter here if we do not have a preset value.
      for (auto const& element : std::get<ftype>(value_)) {
        pw.walk_over(*element);
      }
    }

    bool do_preset_value(fhicl4::ParameterSet const&) override;
    void do_set_value(fhicl4::ParameterSet const&) override;
  };

  //==================================================================
  // e.g. OptionalSequence<int> ====> std::vector<int>
  //
  template <sequence_compatible T>
  class OptionalSequence<T, -1ull> final
    : public detail::SequenceBase,
      private detail::RegisterIfTableMember {
  public:
    using ftype = std::vector<std::shared_ptr<tt::fhicl_type<T>>>;
    using value_type = std::vector<tt::return_type<T>>;

    explicit OptionalSequence(Name&& name);
    explicit OptionalSequence(Name&& name, Comment&& comment);
    template <fhicl4::maybe_use_param F>
    explicit OptionalSequence(Name&& name, Comment&& comment, F maybeUse);

    std::optional<value_type>
    operator()() const
    {
      if (!has_value_)
        return std::nullopt;

      if (auto value = std::get_if<value_type>(&value_)) {
        return std::make_optional(std::move(*value));
      }

      value_type result;
      std::ranges::transform(std::get<ftype>(value_),
                             std::back_inserter(result),
                             [](auto const& elem) { return (*elem)(); });
      return std::make_optional(std::move(result));
    }

    // Obsolete
    bool
    operator()(value_type& t) const
    {
      if (auto result = operator()()) {
        t = *result;
        return true;
      }
      return false;
    }

    struct fhicl_optional_tag {};

    bool
    hasValue() const noexcept
    {
      return has_value_;
    }

  private:
    OptionalSequence(detail::ConstructionScope&&,
                     Name&& name,
                     Comment&& comment);
    template <fhicl4::maybe_use_param F>
    OptionalSequence(detail::ConstructionScope&&,
                     Name&& name,
                     Comment&& comment,
                     F& maybeUse);

    std::variant<ftype, value_type> value_;
    bool has_value_{false};

    void
    do_prepare_elements_for_validation(std::size_t const n) override
    {
      // We only enter here if we do not have a preset value.
      auto& value = std::get<ftype>(value_);

      if (n < value.size()) {
        value.resize(n);
      } else if (n > value.size()) {

        std::string key_fragment{key()};
        // When emplacing a new element, do not include in the key
        // argument the current name-stack stem--it will
        // automatically be prepended.
        if (!detail::ConstructionScope::empty()) {
          std::string const& current_stem =
            detail::ConstructionScope::current();
          std::size_t const pos =
            key_fragment.find(current_stem) != std::string::npos ?
              current_stem.size() + 1ul : // + 1ul to account for the '.'
              0ul;
          key_fragment.replace(0ul, pos, "");
        }

        for (auto i = value.size(); i != n; ++i) {
          value.emplace_back(
            new tt::fhicl_type<T>{Name::sequence_element(key_fragment, i)});
        }
      }
    }

    std::size_t
    get_size() const noexcept override
    {
      if (auto value = std::get_if<value_type>(&value_)) {
        return value->size();
      }
      return std::get<ftype>(value_).size();
    }

    void
    do_walk_elements(detail::ParameterWalker& pw) override
    {
      // We only enter here if we do not have a preset value.
      for (auto& element : std::get<ftype>(value_)) {
        pw.walk_over(*element);
      }
    }

    void
    do_walk_elements(detail::ConstParameterWalker& pw) const override
    {
      // We only enter here if we do not have a preset value.
      for (auto const& element : std::get<ftype>(value_)) {
        pw.walk_over(*element);
      }
    }

    bool do_preset_value(fhicl4::ParameterSet const&) override;
    void do_set_value(fhicl4::ParameterSet const&) override;
  };
}

#include "fhiclcpp4/detail/printing_helpers.h"

namespace fhicl4 {

  //==================================================================
  // e.g. OptionalSequence<int,4> ====> std::array<int,4>
  //
  template <sequence_compatible T, std::size_t N>
  OptionalSequence<T, N>::OptionalSequence(Name&& name)
    : OptionalSequence{std::move(name), Comment("")}
  {}

  template <sequence_compatible T, std::size_t N>
  OptionalSequence<T, N>::OptionalSequence(Name&& name, Comment&& comment)
    : OptionalSequence{detail::ConstructionScope{},
                       std::move(name),
                       std::move(comment)}
  {}

  template <sequence_compatible T, std::size_t N>
  OptionalSequence<T, N>::OptionalSequence(detail::ConstructionScope&&,
                                           Name&& name,
                                           Comment&& comment)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::OPTIONAL,
                   par_type::SEQ_ARRAY,
                   detail::AlwaysUse}
    , RegisterIfTableMember{this}
    , value_{ftype{nullptr}}
  {
    auto& value = std::get<ftype>(value_);
    for (std::size_t i{}; i != N; ++i) {
      value.at(i) =
        std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(i));
    }
  }

  template <sequence_compatible T, std::size_t N>
  template <maybe_use_param F>
  OptionalSequence<T, N>::OptionalSequence(Name&& name,
                                           Comment&& comment,
                                           F maybeUse)
    : OptionalSequence{detail::ConstructionScope{},
                       std::move(name),
                       std::move(comment),
                       maybeUse}
  {}

  template <sequence_compatible T, std::size_t N>
  template <fhicl4::maybe_use_param F>
  OptionalSequence<T, N>::OptionalSequence(detail::ConstructionScope&&,
                                           Name&& name,
                                           Comment&& comment,
                                           F& maybeUse)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::OPTIONAL_CONDITIONAL,
                   par_type::SEQ_ARRAY,
                   maybeUse}
    , RegisterIfTableMember{this}
    , value_{ftype{nullptr}}
  {
    auto& value = std::get<ftype>(value_);
    for (std::size_t i{}; i != N; ++i) {
      value.at(i) =
        std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(i));
    }
  }

  template <sequence_compatible T, std::size_t N>
  bool
  OptionalSequence<T, N>::do_preset_value(fhicl4::ParameterSet const& ps)
  {
    if constexpr (fhicl4::atom_ish<T>) {
      auto const trimmed_key = detail::strip_first_containing_name(key());
      value_ = ps.get<value_type>(trimmed_key);
      has_value_ = true;
      return true;
    }
    return false;
  }

  template <sequence_compatible T, std::size_t N>
  void
  OptionalSequence<T, N>::do_set_value(fhicl4::ParameterSet const&)
  {
    // We do not explicitly set the sequence values here as the
    // individual elements are set one at a time.  However, this
    // function is reached in the ValidateThenSet algorithm if the
    // optional parameter is present.  Otherwise, this override is
    // skipped.
    has_value_ = true;
  }

  //==================================================================
  // e.g. OptionalSequence<int> ====> std::vector<int>
  //

  template <sequence_compatible T>
  OptionalSequence<T, -1ull>::OptionalSequence(Name&& name)
    : OptionalSequence{std::move(name), Comment("")}
  {}

  template <sequence_compatible T>
  OptionalSequence<T, -1ull>::OptionalSequence(Name&& name, Comment&& comment)
    : OptionalSequence{detail::ConstructionScope{},
                       std::move(name),
                       std::move(comment)}
  {}

  template <sequence_compatible T>
  OptionalSequence<T, -1ull>::OptionalSequence(detail::ConstructionScope&&,
                                               Name&& name,
                                               Comment&& comment)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::OPTIONAL,
                   par_type::SEQ_VECTOR,
                   detail::AlwaysUse}
    , RegisterIfTableMember{this}
    , value_{
        ftype{std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(0ul))}}
  {}

  template <sequence_compatible T>
  template <maybe_use_param F>
  OptionalSequence<T, -1ull>::OptionalSequence(Name&& name,
                                               Comment&& comment,
                                               F maybeUse)
    : OptionalSequence{detail::ConstructionScope{},
                       std::move(name),
                       std::move(comment),
                       maybeUse}
  {}

  template <sequence_compatible T>
  template <fhicl4::maybe_use_param F>
  OptionalSequence<T, -1ull>::OptionalSequence(detail::ConstructionScope&&,
                                               Name&& name,
                                               Comment&& comment,
                                               F& maybeUse)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::OPTIONAL_CONDITIONAL,
                   par_type::SEQ_VECTOR,
                   maybeUse}
    , RegisterIfTableMember{this}
    , value_{
        ftype{std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(0ul))}}
  {}

  template <sequence_compatible T>
  bool
  OptionalSequence<T, -1ull>::do_preset_value(fhicl4::ParameterSet const& ps)
  {
    if constexpr (fhicl4::atom_ish<T>) {
      auto const trimmed_key = detail::strip_first_containing_name(key());
      value_ = ps.get<value_type>(trimmed_key);
      has_value_ = true;
      return true;
    }
    return false;
  }

  template <sequence_compatible T>
  void
  OptionalSequence<T, -1ull>::do_set_value(fhicl4::ParameterSet const&)
  {
    // We do not explicitly set the sequence values here as the
    // individual elements are set one at a time.  However, this
    // function is reached in the ValidateThenSet algorithm if the
    // optional parameter is present.  Otherwise, this override is
    // skipped.
    has_value_ = true;
  }
}

#endif /* fhiclcpp4_types_OptionalSequence_h */

// Local variables:
// mode: c++
// End:
