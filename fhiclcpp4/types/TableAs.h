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

#include "fhiclcpp4/type_traits.h"
#include "fhiclcpp4/types/ConfigPredicate.h"
#include "fhiclcpp4/types/OptionalTable.h"
#include "fhiclcpp4/types/detail/ConvertedParameter.h"
#include "fhiclcpp4/types/detail/ParameterBase.h"
#include "fhiclcpp4/types/detail/type_traits_error_msgs.h"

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

    explicit TableAs(Name&& name) : impl_{std::move(name)} {}
    explicit TableAs(Name&& name, Comment&& comment)
      : impl_{std::move(name), std::move(comment)}
    {}
    template <fhicl4::maybe_use_param F>
    explicit TableAs(Name&& name, Comment&& comment, F maybeUse)
      : impl_{std::move(name), std::move(comment), std::move(maybeUse)}
    {}

    // c'tors supporting default values
    explicit TableAs(Name&& name, T const& t) : impl_{std::move(name), t} {}
    explicit TableAs(Name&& name, Comment&& comment, T const& t)
      : impl_{std::move(name), std::move(comment), t}
    {}
    template <fhicl4::maybe_use_param F>
    explicit TableAs(Name&& name, Comment&& comment, F maybeUse, T const& t)
      : impl_{std::move(name), std::move(comment), std::move(maybeUse), t}
    {}

    T
    operator()() const
    {
      return impl_.value([](auto const& via) { return convert(via); });
    }

    // Allow implicit conversion from TableAs to ParameterBase to
    // access metadata of underlying fhicl-cpp type.
    operator detail::ParameterBase const&() const noexcept
    {
      return impl_.parameter_base();
    }

    //=================================================================
    // expert only
    struct fhicl_type_tag {};
    struct fhicl_table_tag {};

    // The non-const conversion operator is necessary for the
    // ParameterWalker to iterate through a sequence of TableAs
    // objects.
    operator detail::ParameterBase&() noexcept
    {
      return impl_.parameter_base();
    }

  private:
    detail::ConvertedParameter<T, OptionalTable<Config>> impl_;
  };
}

#endif /* fhiclcpp4_types_TableAs_h */

// Local variables:
// mode: c++
// End:
