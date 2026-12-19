#ifndef fhiclcpp4_types_Sequence_h
#define fhiclcpp4_types_Sequence_h

#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/Atom.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/ParameterArgumentTypes.h"
#include "fhiclcpp4/types/detail/ParameterMetadata.h"
#include "fhiclcpp4/types/detail/ParameterWalker.h"
#include "fhiclcpp4/types/detail/SequenceBase.h"
#include "fhiclcpp4/types/detail/check_nargs_for_bounded_sequences.h"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <string>
#include <type_traits>
#include <variant>

namespace fhicl4 {
  namespace detail {}

  namespace sequence_detail {

    // Auxiliary struct for accepting either
    //
    //  (1)                  {1, 3, 5}   or
    //  (2) std::array<int,3>{2, 4, 6}
    //
    // default values for Sequence<T,N>

    template <typename T>
    class ValueHolder {
    public:
      ValueHolder(std::initializer_list<T> list) : holder_{list} {}

      template <std::size_t N>
      ValueHolder(std::array<T, N> const& array)
        : holder_(array.cbegin(), array.cend())
      {}

      auto
      begin() const noexcept
      {
        return holder_.cbegin();
      }
      auto
      end() const noexcept
      {
        return holder_.cend();
      }
      auto
      cbegin() const noexcept
      {
        return holder_.cbegin();
      }
      auto
      cend() const noexcept
      {
        return holder_.cend();
      }

    private:
      std::vector<T> const holder_;
    };
  }

  class ParameterSet;

  //==================================================================
  // e.g. Sequence<int,4> ====> std::array<int,4>
  //
  template <sequence_compatible T, std::size_t N = -1ull>
  class Sequence final : public detail::SequenceBase,
                         private detail::RegisterIfTableMember {
  public:
    using default_type =
      sequence_detail::ValueHolder<typename tt::fhicl_type<T>::default_type>;
    using ftype = std::array<std::shared_ptr<tt::fhicl_type<T>>, N>;
    using value_type = std::array<tt::return_type<T>, N>;

    explicit Sequence(Name&& name);
    explicit Sequence(Name&& name, Comment&& comment);
    explicit Sequence(Name&& name,
                      Comment&& comment,
                      std::function<bool()> maybeUse);

    // c'tors that support defaults
    explicit Sequence(Name&& name, default_type const& defaults);
    explicit Sequence(Name&& name,
                      Comment&& comment,
                      default_type const& defaults);
    explicit Sequence(Name&& name,
                      Comment&& comment,
                      std::function<bool()> maybeUse,
                      default_type const& defaults);

    auto
    operator()() const
    {
      if (auto value = std::get_if<value_type>(&value_)) {
        return *value;
      }
      value_type result = {{tt::return_type<T>()}};
      std::ranges::transform(std::get<ftype>(value_),
                             result.begin(),
                             [](auto const& elem) { return (*elem)(); });
      return result;
    }

    auto
    operator()(std::size_t const i) const
    {
      if (auto value = std::get_if<value_type>(&value_)) {
        return value->at(i);
      }
      return (*std::get<ftype>(value_).at(i))();
    }

  private:
    Sequence(detail::ConstructionScope&&, Name&& name, Comment&& comment);
    Sequence(detail::ConstructionScope&&,
             Name&& name,
             Comment&& comment,
             std::function<bool()>& maybeUse);
    Sequence(detail::ConstructionScope&&,
             Name&& name,
             Comment&& comment,
             default_type const& defaults);
    Sequence(detail::ConstructionScope&&,
             Name&& name,
             Comment&& comment,
             std::function<bool()>& maybeUse,
             default_type const& defaults);

    std::variant<ftype, value_type> value_;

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

    bool
    do_preset_value(fhicl4::ParameterSet const& ps) override
    {
      if constexpr (fhicl4::atom_ish<T>) {
        auto const trimmed_key = detail::strip_first_containing_name(key());
        value_ = ps.get<value_type>(trimmed_key);
        return true;
      }
      return false;
    }

    void
    do_set_value(fhicl4::ParameterSet const&) override
    {}
  };

  //==================================================================
  // e.g. Sequence<int> ====> std::vector<int>
  //
  template <sequence_compatible T>
  class Sequence<T, -1ull> final : public detail::SequenceBase,
                                   private detail::RegisterIfTableMember {
  public:
    using default_type = std::vector<typename tt::fhicl_type<T>::default_type>;
    using ftype = std::vector<std::shared_ptr<tt::fhicl_type<T>>>;
    using value_type = std::vector<tt::return_type<T>>;

    explicit Sequence(Name&& name);
    explicit Sequence(Name&& name, Comment&& comment);
    explicit Sequence(Name&& name,
                      Comment&& comment,
                      std::function<bool()> maybeUse);

    // c'tors supporting default values
    explicit Sequence(Name&& name, default_type const& defaults);
    explicit Sequence(Name&& name,
                      Comment&& comment,
                      default_type const& defaults);
    explicit Sequence(Name&& name,
                      Comment&& comment,
                      std::function<bool()> maybeUse,
                      default_type const& defaults);

    auto
    operator()() const
    {
      if (auto value = std::get_if<value_type>(&value_)) {
        return *value;
      }
      value_type result;
      std::ranges::transform(std::get<ftype>(value_),
                             std::back_inserter(result),
                             [](auto const& e) { return (*e)(); });
      return result;
    }

    auto
    operator()(std::size_t const i) const
    {
      if (auto value = std::get_if<value_type>(&value_)) {
        return value->at(i);
      }
      return (*std::get<ftype>(value_).at(i))();
    }

  private:
    Sequence(detail::ConstructionScope&&, Name&& name, Comment&& comment);
    Sequence(detail::ConstructionScope&&,
             Name&& name,
             Comment&& comment,
             std::function<bool()>& maybeUse);
    Sequence(detail::ConstructionScope&&,
             Name&& name,
             Comment&& comment,
             default_type const& defaults);
    Sequence(detail::ConstructionScope&&,
             Name&& name,
             Comment&& comment,
             std::function<bool()>& maybeUse,
             default_type const& defaults);

    std::variant<ftype, value_type> value_;

    void
    do_prepare_elements_for_validation(std::size_t const n) override
    {
      // We only enter here if we do not have a preset value.
      auto& value = std::get<ftype>(value_);

      // For an unbounded sequence, we need to resize it so that any
      // nested parameters of the elements can be checked.
      if (n < value.size()) {
        value.resize(n);
      } else if (n > value.size()) {
        std::string key_fragment{key()};
        // When emplacing a new element, do not include in the key
        // argument the current name-stack stem--it will automatically
        // be prepended.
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
          value.push_back(std::make_shared<tt::fhicl_type<T>>(
            Name::sequence_element(key_fragment, i)));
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

    bool
    do_preset_value(fhicl4::ParameterSet const& ps) override
    {
      if constexpr (fhicl4::atom_ish<T>) {
        auto const trimmed_key = detail::strip_first_containing_name(key());
        value_ = ps.get<value_type>(trimmed_key);
        return true;
      }
      return false;
    }

    void
    do_set_value(fhicl4::ParameterSet const&) override
    {}
  };
}

#include "fhiclcpp4/detail/printing_helpers.h"
#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/detail/TableMemberRegistry.h"
#include "fhiclcpp4/types/detail/ostream_helpers.h"
#include "fhiclcpp4/types/detail/type_traits_error_msgs.h"

#include <iostream>
#include <string>

namespace fhicl4 {

  //==================================================================
  // e.g. Sequence<int,4> ====> std::array<int,4>
  //

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(Name&& name) : Sequence{std::move(name), Comment("")}
  {}

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(Name&& name, Comment&& comment)
    : Sequence{detail::ConstructionScope{}, std::move(name), std::move(comment)}
  {}

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(detail::ConstructionScope&&,
                           Name&& name,
                           Comment&& comment)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::REQUIRED,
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
  Sequence<T, N>::Sequence(Name&& name,
                           Comment&& comment,
                           std::function<bool()> maybeUse)
    : Sequence{detail::ConstructionScope{},
               std::move(name),
               std::move(comment),
               maybeUse}
  {}

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(detail::ConstructionScope&&,
                           Name&& name,
                           Comment&& comment,
                           std::function<bool()>& maybeUse)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::REQUIRED_CONDITIONAL,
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

  // c'tors that support defaults
  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(Name&& name, default_type const& defaults)
    : Sequence{std::move(name), Comment{""}, defaults}
  {}

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(Name&& name,
                           Comment&& comment,
                           default_type const& defaults)
    : Sequence{detail::ConstructionScope{},
               std::move(name),
               std::move(comment),
               defaults}
  {}

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(detail::ConstructionScope&&,
                           Name&& name,
                           Comment&& comment,
                           default_type const& defaults)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::DEFAULT,
                   par_type::SEQ_ARRAY,
                   detail::AlwaysUse}
    , RegisterIfTableMember{this}
    , value_{ftype{nullptr}}
  {
    std::size_t i{};
    auto& value = std::get<ftype>(value_);
    for (auto const& arg : defaults) {
      value.at(i) =
        std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(i), arg);
      ++i;
    }
  }

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(Name&& name,
                           Comment&& comment,
                           std::function<bool()> maybeUse,
                           default_type const& defaults)
    : Sequence{detail::ConstructionScope{},
               std::move(name),
               std::move(comment),
               maybeUse,
               defaults}
  {}

  template <sequence_compatible T, std::size_t N>
  Sequence<T, N>::Sequence(detail::ConstructionScope&&,
                           Name&& name,
                           Comment&& comment,
                           std::function<bool()>& maybeUse,
                           default_type const& defaults)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::DEFAULT_CONDITIONAL,
                   par_type::SEQ_ARRAY,
                   maybeUse}
    , RegisterIfTableMember{this}
    , value_{ftype{nullptr}}
  {
    std::size_t i{};
    auto& value = std::get<ftype>(value_);
    for (auto const& arg : defaults) {
      value.at(i) =
        std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(i), arg);
      ++i;
    }
  }

  //==================================================================
  // e.g. Sequence<int> ====> std::vector<int>
  //
  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(Name&& name)
    : Sequence{std::move(name), Comment{""}}
  {}

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(Name&& name, Comment&& comment)
    : Sequence{detail::ConstructionScope{}, std::move(name), std::move(comment)}
  {}

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(detail::ConstructionScope&&,
                               Name&& name,
                               Comment&& comment)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::REQUIRED,
                   par_type::SEQ_VECTOR,
                   detail::AlwaysUse}
    , RegisterIfTableMember{this}
    , value_{
        ftype{std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(0ul))}}
  {}

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(Name&& name,
                               Comment&& comment,
                               std::function<bool()> maybeUse)
    : Sequence{detail::ConstructionScope{},
               std::move(name),
               std::move(comment),
               maybeUse}
  {}

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(detail::ConstructionScope&&,
                               Name&& name,
                               Comment&& comment,
                               std::function<bool()>& maybeUse)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::REQUIRED_CONDITIONAL,
                   par_type::SEQ_VECTOR,
                   maybeUse}
    , RegisterIfTableMember{this}
    , value_{
        ftype{std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(0ul))}}
  {}

  // c'tors that support defaults
  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(Name&& name, default_type const& defaults)
    : Sequence{std::move(name), Comment{""}, defaults}
  {}

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(Name&& name,
                               Comment&& comment,
                               default_type const& defaults)
    : Sequence{detail::ConstructionScope{},
               std::move(name),
               std::move(comment),
               defaults}
  {}

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(detail::ConstructionScope&&,
                               Name&& name,
                               Comment&& comment,
                               default_type const& defaults)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::DEFAULT,
                   par_type::SEQ_VECTOR,
                   detail::AlwaysUse}
    , RegisterIfTableMember{this}
  {
    static_assert(!fhicl4::is_fhicl_table<T>, NO_DEFAULTS_FOR_TABLE);
    std::size_t i{};
    auto& value = std::get<ftype>(value_);
    for (auto const& t : defaults) {
      value.push_back(
        std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(i), t));
      ++i;
    }
  }

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(Name&& name,
                               Comment&& comment,
                               std::function<bool()> maybeUse,
                               default_type const& defaults)
    : Sequence{detail::ConstructionScope{},
               std::move(name),
               std::move(comment),
               maybeUse,
               defaults}
  {}

  template <sequence_compatible T>
  Sequence<T, -1ull>::Sequence(detail::ConstructionScope&&,
                               Name&& name,
                               Comment&& comment,
                               std::function<bool()>& maybeUse,
                               default_type const& defaults)
    : SequenceBase{std::move(name),
                   std::move(comment),
                   par_style::DEFAULT_CONDITIONAL,
                   par_type::SEQ_VECTOR,
                   maybeUse}
    , RegisterIfTableMember{this}
  {
    static_assert(!fhicl4::is_fhicl_table<T>, NO_DEFAULTS_FOR_TABLE);
    std::size_t i{};
    auto& value = std::get<ftype>(value_);
    for (auto const& t : defaults) {
      value.emplace_back(
        std::make_shared<tt::fhicl_type<T>>(Name::sequence_element(i), t));
      ++i;
    }
  }
}

#endif /* fhiclcpp4_types_Sequence_h */

// Local variables:
// mode: c++
// End:
