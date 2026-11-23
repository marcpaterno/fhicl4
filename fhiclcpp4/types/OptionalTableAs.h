#ifndef fhiclcpp4_types_OptionalTableAs_h
#define fhiclcpp4_types_OptionalTableAs_h

#include "fhiclcpp4/detail/demangle.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"
#include "fhiclcpp4/types/detail/type_traits_error_msgs.h"

#include <memory>
#include <string>
#include <utility>

namespace fhicl4 {

  //==================================================================
  // e.g. OptionalTableAs<T, Config> ====> T as created by convert(Config)
  //
  template <typename T, typename Config>
  class OptionalTableAs {
  public:
    explicit OptionalTableAs(Name&& name);
    explicit OptionalTableAs(Name&& name, Comment&& comment);
    template <fhicl4::maybe_use_param F>
    explicit OptionalTableAs(Name&& name, Comment&& comment, F maybeUse);

    std::optional<T>
    operator()() const
    {
      if (auto via = tableObj_()) {
        return std::make_optional(convert(*via));
      }
      return std::nullopt;
    }

    // Obsolete
    bool
    operator()(T& result) const
    {
      auto t = operator()();
      if (t) {
        result = *t;
      }
      return t.has_value();
    }

    bool
    hasValue() const
    {
      return tableObj_.hasValue();
    }

    // Allow implicit conversion from TableAs to ParameterBase to
    // access metadata of underlying fhicl-cpp type.
    operator detail::ParameterBase const&() const noexcept { return tableObj_; }

    // Expert
    struct fhicl_type_tag {};
    struct fhicl_optional_tag {};

  private:
    OptionalTable<Config> tableObj_;

    Comment
    conversion_comment(Comment&& comment) const
    {
      std::string const preface =
        "N.B. The following table is converted to type:";
      std::string const name =
        "        '" + detail::demangle_symbol(typeid(T).name()) + "'";
      std::string const user_comment =
        comment.value.empty() ? "" : "\n\n" + comment.value;

      std::ostringstream oss;
      oss << preface << '\n' << name << user_comment;

      return Comment{oss.str().c_str()};
    }
  };

  //==================================================================
  // IMPLEMENTATION

  template <typename T, typename Config>
  OptionalTableAs<T, Config>::OptionalTableAs(Name&& name)
    : OptionalTableAs{std::move(name), Comment("")}
  {}

  template <typename T, typename Config>
  OptionalTableAs<T, Config>::OptionalTableAs(Name&& name, Comment&& comment)
    : tableObj_{std::move(name), conversion_comment(std::move(comment))}
  {}

  template <typename T, typename Config>
  template <fhicl4::maybe_use_param F>
  OptionalTableAs<T, Config>::OptionalTableAs(Name&& name,
                                              Comment&& comment,
                                              F maybeUse)
    : tableObj_{std::move(name),
                conversion_comment(std::move(comment)),
                maybeUse}
  {}
}

#endif /* fhiclcpp4_types_OptionalTableAs_h */

// Local variables:
// mode: c++
// End:
