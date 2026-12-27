#ifndef fhiclcpp4_types_detail_ConvertedParameter_h
#define fhiclcpp4_types_detail_ConvertedParameter_h

#include "fhiclcpp4/detail/demangle.h"
#include "fhiclcpp4/exception.h"
#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/Comment.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/Name.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"
#include "fhiclcpp4/types/detail/ParameterMetadata.h"
#include "fhiclcpp4/types/detail/maybe_insert.h"

#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <typeinfo>
#include <utility>

namespace fhicl4::detail {

  template <typename T, typename ViaParam>
  class ConvertedParameter {
  public:
    explicit ConvertedParameter(Name&& name)
      : ConvertedParameter{std::move(name), Comment("")}
    {}

    ConvertedParameter(Name&& name, Comment&& comment)
      : via_{std::move(name), conversion_comment(std::move(comment))}
    {
      via_.set_par_style(par_style::REQUIRED);
    }

    template <fhicl4::maybe_use_param F>
    ConvertedParameter(Name&& name, Comment&& comment, F maybeUse)
      : via_{std::move(name),
             conversion_comment(std::move(comment)),
             std::move(maybeUse)}
    {
      via_.set_par_style(par_style::REQUIRED_CONDITIONAL);
    }

    ConvertedParameter(Name&& name, T const& t)
      : ConvertedParameter{std::move(name), Comment(""), t}
    {}

    ConvertedParameter(Name&& name, Comment&& comment, T const& t)
      : ConvertedParameter{ConstructionScope{},
                           std::move(name),
                           std::move(comment),
                           t}
    {}

    template <fhicl4::maybe_use_param F>
    ConvertedParameter(Name&& name, Comment&& comment, F maybeUse, T const& t)
      : ConvertedParameter{ConstructionScope{},
                           std::move(name),
                           std::move(comment),
                           maybeUse,
                           t}
    {}

    template <typename Converter>
    T
    value(Converter&& conv) const
    {
      if (auto via = via_()) {
        return std::forward<Converter>(conv)(*via);
      }
      return via_.has_default() ? *default_ :
                                  throw fhicl4::exception(
                                    cant_find); // fix this exception category!
    }

    ParameterBase const&
    parameter_base() const noexcept
    {
      return via_;
    }

    ParameterBase&
    parameter_base() noexcept
    {
      return via_;
    }

  private:
    static constexpr std::string_view
    kind_noun() noexcept
    {
      if constexpr (fhicl4::is_fhicl_table<ViaParam>) {
        return "table";
      } else {
        static_assert(fhicl4::is_fhicl_sequence<ViaParam>);
        return "sequence";
      }
    }

    static Comment
    format_comment(Comment&& comment, std::string_view const default_line = {})
    {
      std::ostringstream oss;
      oss << "N.B. The following " << kind_noun() << " is converted to type:\n"
          << "        '" << demangle_symbol(typeid(T).name()) << "'"
          << default_line;
      if (!comment.value.empty()) {
        oss << "\n\n" << comment.value;
      }
      return Comment{oss.str().c_str()};
    }

    static Comment
    conversion_comment(Comment&& comment)
    {
      return format_comment(std::move(comment));
    }

    static Comment
    conversion_comment(Comment&& comment, T const& t)
    {
      return format_comment(std::move(comment), "\n" + maybe_insert(t));
    }

    ConvertedParameter(ConstructionScope&&,
                       Name&& name,
                       Comment&& comment,
                       T const& t)
      : via_{std::move(name), conversion_comment(std::move(comment), t)}
      , default_{std::make_shared<T>(t)}
    {
      via_.set_par_style(par_style::DEFAULT);
    }

    template <fhicl4::maybe_use_param F>
    ConvertedParameter(ConstructionScope&&,
                       Name&& name,
                       Comment&& comment,
                       F& maybeUse,
                       T const& t)
      : via_{std::move(name),
             conversion_comment(std::move(comment), t),
             maybeUse}
      , default_{std::make_shared<T>(t)}
    {
      via_.set_par_style(par_style::DEFAULT_CONDITIONAL);
    }

    ViaParam via_;
    std::shared_ptr<T>
      default_{}; // shared instead of unique to allow
                  // Sequence<TableAs<>>/Sequence<TupleAs<>> objects.
  };

} // namespace fhicl4::detail

#endif /* fhiclcpp4_types_detail_ConvertedParameter_h */

// Local variables:
// mode: c++
// End:
