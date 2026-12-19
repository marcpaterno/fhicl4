#ifndef fhiclcpp4_types_TableAs_h
#define fhiclcpp4_types_TableAs_h

// ====================================================================
// The 'TableAs' class template allows the conversion of a
// fhicl4::Table<Config> type to a user-defined type.  For a given type:
//
//   fhicl4::TableAs<MyType, a::MyTypeConfig>
//
// where the 'a::MyTypeConfig' type is a template argument to
// 'fhicl4::Table<a::MyTypeConfig>', a conversion to 'MyType'
// automatically occurs if the user provides a conversion function in
// the same namespace as 'MyTypeConfig'.  Specifically:
//
//   namespace a {
//     struct MyTypeConfig {
//       fhicl4::Atom<int> myParam{fhicl4::Name("myParam")};
//       ...
//     };
//
//     MyType convert(MyTypeConfig const& config)
//     {
//       return MyType{config.myParam(), ...};
//     }
//   }
//
// Assuming these criteria are met, a 'MyType' object will be returned
// upon calling the operator() function of the fhicl4::TableAs object.
// ====================================================================

#include "fhiclcpp4/detail/demangle.h"
#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/detail/ConstructionScope.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"
#include "fhiclcpp4/types/detail/maybe_insert.h"
#include "fhiclcpp4/types/detail/type_traits_error_msgs.h"

#include <memory>
#include <string>
#include <utility>

namespace fhicl4 {

  //==================================================================
  // e.g. TableAs<T, Config> ====> T as created by convert(Config)
  //
  template <typename T, typename Config>
  class TableAs {
  public:
    using default_type = T;
    using via_type = typename OptionalTable<Config>::value_type;
    using value_type = T;

    explicit TableAs(Name&& name);
    explicit TableAs(Name&& name, Comment&& comment);
    template <fhicl4::maybe_use_param F>
    explicit TableAs(Name&& name, Comment&& comment, F maybeUse);

    // c'tors supporting default values
    explicit TableAs(Name&& name, T const& t);
    explicit TableAs(Name&& name, Comment&& comment, T const& t);
    template <fhicl4::maybe_use_param F>
    explicit TableAs(Name&& name, Comment&& comment, F maybeUse, T const& t);

    T
    operator()() const
    {
      via_type via;
      return tableObj_(via) ? convert(via) :
             tableObj_.has_default() ?
                              *t_ :
                              throw fhicl4::exception(
                                cant_find); // fix this exception category!
    }

    // Allow implicit conversion from TableAs to ParameterBase to
    // access metadata of underlying fhicl-cpp type.
    operator detail::ParameterBase const&() const noexcept { return tableObj_; }

    //=================================================================
    // expert only
    struct fhicl_type_tag {};
    struct fhicl_table_tag {};

    // The non-const conversion operator from is necessary for the
    // ParameterWalker to iterate through a sequence of TableAs
    // objects.
    operator detail::ParameterBase&() noexcept { return tableObj_; }

  private:
    TableAs(detail::ConstructionScope&&, Name&&, Comment&&, T const&);
    template <fhicl4::maybe_use_param F>
    TableAs(detail::ConstructionScope&&, Name&&, Comment&&, F&, T const&);

    OptionalTable<Config> tableObj_;
    std::shared_ptr<T>
      t_{}; // shared instead of unique to allowed Sequence<TableAs<>> objects.

    Comment conversion_comment(Comment&& comment) const;
    Comment conversion_comment(Comment&& comment, T const& t) const;
  };

  //==================================================================
  // IMPLEMENTATION

  template <typename T, typename Config>
  TableAs<T, Config>::TableAs(Name&& name)
    : TableAs{std::move(name), Comment("")}
  {}

  template <typename T, typename Config>
  TableAs<T, Config>::TableAs(Name&& name, Comment&& comment)
    : tableObj_{std::move(name), conversion_comment(std::move(comment))}
  {
    tableObj_.set_par_style(par_style::REQUIRED);
  }

  template <typename T, typename Config>
  template <fhicl4::maybe_use_param F>
  TableAs<T, Config>::TableAs(Name&& name, Comment&& comment, F maybeUse)
    : tableObj_{std::move(name),
                conversion_comment(std::move(comment)),
                maybeUse}
  {
    tableObj_.set_par_style(par_style::REQUIRED_CONDITIONAL);
  }

  // c'tors supporting default values
  template <typename T, typename Config>
  TableAs<T, Config>::TableAs(Name&& name, T const& t)
    : TableAs{std::move(name), Comment(""), t}
  {}

  template <typename T, typename Config>
  TableAs<T, Config>::TableAs(Name&& name, Comment&& comment, T const& t)
    : TableAs{detail::ConstructionScope{},
              std::move(name),
              std::move(comment),
              t}
  {}

  template <typename T, typename Config>
  TableAs<T, Config>::TableAs(detail::ConstructionScope&&,
                              Name&& name,
                              Comment&& comment,
                              T const& t)
    : tableObj_{std::move(name), conversion_comment(std::move(comment), t)}
    , t_{std::make_shared<T>(t)}
  {
    tableObj_.set_par_style(par_style::DEFAULT);
  }

  template <typename T, typename Config>
  template <fhicl4::maybe_use_param F>
  TableAs<T, Config>::TableAs(Name&& name,
                              Comment&& comment,
                              F maybeUse,
                              T const& t)
    : TableAs{detail::ConstructionScope{},
              std::move(name),
              std::move(comment),
              maybeUse,
              t}
  {}

  template <typename T, typename Config>
  template <fhicl4::maybe_use_param F>
  TableAs<T, Config>::TableAs(detail::ConstructionScope&&,
                              Name&& name,
                              Comment&& comment,
                              F& maybeUse,
                              T const& t)
    : tableObj_{std::move(name),
                conversion_comment(std::move(comment), t),
                maybeUse}
    , t_{std::make_shared<T>(t)}
  {
    tableObj_.set_par_style(par_style::DEFAULT_CONDITIONAL);
  }

  //===============================================================================

  template <typename T, typename Config>
  Comment
  TableAs<T, Config>::conversion_comment(Comment&& comment) const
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

  template <typename T, typename Config>
  Comment
  TableAs<T, Config>::conversion_comment(Comment&& comment, T const& t) const
  {
    std::string const preface{"N.B. The following table is converted to type:"};
    std::string const name{"        '" +
                           detail::demangle_symbol(typeid(T).name()) + "'"};

    std::string const user_comment{
      comment.value.empty() ? "" : "\n\n" + comment.value};

    std::ostringstream oss;
    oss << preface << '\n'
        << name << '\n'
        << detail::maybe_insert(t) << user_comment;
    return Comment{oss.str().c_str()};
  }
}

#endif /* fhiclcpp4_types_TableAs_h */

// Local variables:
// mode: c++
// End:
